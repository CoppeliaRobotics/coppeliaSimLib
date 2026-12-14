// ID based picking, replacement for the GL_SELECT render mode.
//
// The original code picked objects by wrapping the scene pass in
// glRenderMode(GL_SELECT) and identifying objects with glLoadName(). That
// mechanism does not exist in a core profile. This implementation renders the
// same geometry into a small off-screen RGBA8 + depth target, where the
// fragment shader writes the current pick name (encoded in 24 bits) plus an
// "is written" flag in the alpha channel. The read-back is then converted into
// exactly the same selection buffer layout that GL_SELECT used to produce, so
// CCamera::getSingleHit()/getSeveralHits() keep working unmodified.
//
// Layout of one hit in the selection buffer (identical to GL_SELECT):
//     buffer[4*i + 0] = number of names in this hit (always 1)
//     buffer[4*i + 1] = minimum window space depth of the hit
//     buffer[4*i + 2] = maximum window space depth of the hit
//     buffer[4*i + 3] = the name (the value passed to glLoadName)

#ifdef NEW_OPENGL

#define MGL_NO_REDIRECTIONS
#include <modernGL/mglCompat.h>
#include <modernGL/mglInternal.h>

#include <QOpenGLContext>
#include <QOpenGLFunctions>

#include <vector>
#include <map>
#include <utility>
#include <algorithm>
#include <cstring>

namespace mgl
{

static bool _pickActive = false;
static unsigned int* _pickBuffer = nullptr;
static int _pickBufferSize = 0; // in unsigned ints

static std::vector<int> _nameStack;

static QOpenGLFramebufferObject* _pickFbo = nullptr;
static int _savedViewport[4] = {0, 0, 1, 1};
static float _savedClearColor[4] = {0.0f, 0.0f, 0.0f, 1.0f};
static double _savedClearDepth = 1.0;

void pickRegisterBuffer(int size, unsigned int* buffer)
{
    _pickBufferSize = size;
    _pickBuffer = buffer;
}

void pickInitNames()
{
    _nameStack.clear();
}

void pickPushName(int name)
{
    if (_nameStack.size() < 64)
        _nameStack.push_back(name);
}

void pickSetName(int name)
{
    if (_nameStack.size() == 0)
        _nameStack.push_back(name);
    else
        _nameStack.back() = name;
}

int pickGetName()
{
    if (_nameStack.size() == 0)
        return -1;
    return _nameStack.back();
}

bool pickIsActive()
{
    return _pickActive;
}

static bool _ensureFbo()
{
    if (_pickFbo != nullptr)
        return true;
    QOpenGLFramebufferObjectFormat fmt;
    fmt.setAttachment(QOpenGLFramebufferObject::Depth);
    fmt.setInternalTextureFormat(GL_RGBA8);
    fmt.setSamples(0);
    _pickFbo = new QOpenGLFramebufferObject(MGL_PICK_READBACK_SIZE, MGL_PICK_READBACK_SIZE, fmt);
    if (!_pickFbo->isValid())
    {
        delete _pickFbo;
        _pickFbo = nullptr;
        return false;
    }
    return true;
}

void pickBegin()
{

    // Everything that was drawn before belongs to another pass.
    flushIfNeeded();

    if (!_ensureFbo())
        return;

    // Remember the real viewport/clear values: the legacy code must keep seeing
    // the window sized viewport, in particular for the pick matrix computation.
    std::memcpy(_savedViewport, viewport(), 4 * sizeof(int));
    ::glGetFloatv(GL_COLOR_CLEAR_VALUE, _savedClearColor);
    ::glGetDoublev(GL_DEPTH_CLEAR_VALUE, &_savedClearDepth);

    _pickFbo->bind();
    ::glViewport(0, 0, MGL_PICK_READBACK_SIZE, MGL_PICK_READBACK_SIZE);

    // The picking pass must not be influenced by window-space state that the
    // normal rendering left behind (the scissor rectangle of the view, a
    // disabled colour mask from an overlay pass, a restricted depth range, a
    // stencil test, ...): reset everything that only makes sense for the
    // window sized target.
    _pickActive = true;
    ::glDisable(GL_SCISSOR_TEST);
    ::glDisable(GL_STENCIL_TEST);
    ::glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    ::glDepthMask(GL_TRUE);
    ::glDepthRange(0.0, 1.0);

    ::glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    ::glClearDepth(1.0);
    ::glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // The real GL state was changed above, force a full re-apply on the next
    // flush.
    applyRenderStates();

}

int pickEnd()
{
    if (!_pickActive)
        return 0;

    // Render the pick pass into the off-screen target.
    flush();

    int hitCount = 0;

    if ((_pickFbo != nullptr) && (_pickBuffer != nullptr) && (_pickBufferSize >= 4))
    {
        QOpenGLContext* ctx = QOpenGLContext::currentContext();
        QOpenGLFunctions* f = (ctx != nullptr) ? ctx->functions() : nullptr;
        if (f != nullptr)
        {
            const int n = MGL_PICK_READBACK_SIZE * MGL_PICK_READBACK_SIZE;
            std::vector<unsigned char> colors((size_t)n * 4);
            std::vector<float> depths((size_t)n);
            ::glPixelStorei(GL_PACK_ALIGNMENT, 1);
            ::glReadPixels(0, 0, MGL_PICK_READBACK_SIZE, MGL_PICK_READBACK_SIZE, GL_RGBA, GL_UNSIGNED_BYTE,
                           colors.data());
            ::glReadPixels(0, 0, MGL_PICK_READBACK_SIZE, MGL_PICK_READBACK_SIZE, GL_DEPTH_COMPONENT, GL_FLOAT,
                           depths.data());

            // Collapse the per-pixel IDs into one entry per name, keeping the
            // closest depth for each of them.
            std::map<unsigned int, float> nearest;
            for (int i = 0; i < n; i++)
            {
                if (colors[(size_t)i * 4 + 3] == 0) // nothing written here
                    continue;
                const unsigned int id = (unsigned int)colors[(size_t)i * 4 + 0] |
                                        ((unsigned int)colors[(size_t)i * 4 + 1] << 8) |
                                        ((unsigned int)colors[(size_t)i * 4 + 2] << 16);
                const float d = depths[(size_t)i];
                std::map<unsigned int, float>::iterator it = nearest.find(id);
                if (it == nearest.end())
                    nearest[id] = d;
                else if (d < it->second)
                    it->second = d;
            }


            // Sort by depth, nearest first (this is the order GL_SELECT used).
            std::vector<std::pair<float, unsigned int>> sorted;
            sorted.reserve(nearest.size());
            for (std::map<unsigned int, float>::const_iterator it = nearest.begin(); it != nearest.end(); ++it)
                sorted.push_back(std::make_pair(it->second, it->first));
            std::sort(sorted.begin(), sorted.end());

            const int maxHits = _pickBufferSize / 4;
            for (size_t i = 0; (int)i < maxHits && i < sorted.size(); i++)
            {
                const float d = sorted[i].first;
                unsigned int z = (unsigned int)(d * 4294967295.0f);
                const int name = (int)sorted[i].second - 1; // undo the +1 encoding
                _pickBuffer[4 * hitCount + 0] = 1;
                _pickBuffer[4 * hitCount + 1] = z;
                _pickBuffer[4 * hitCount + 2] = z;
                _pickBuffer[4 * hitCount + 3] = (unsigned int)name;
                hitCount++;
            }
        }
    }


    _pickFbo->release();

    // Restore what pickBegin() changed. The picking flag has to be cleared
    // first so that applyRenderStates() restores the *window* state (in
    // particular the scissor test).
    _pickActive = false;
    ::glViewport(_savedViewport[0], _savedViewport[1], _savedViewport[2], _savedViewport[3]);
    ::glClearColor(_savedClearColor[0], _savedClearColor[1], _savedClearColor[2], _savedClearColor[3]);
    ::glClearDepth(_savedClearDepth);
    applyRenderStates();

    return hitCount;
}

void pickDropResources()
{ // No GL context available: the frame buffer object must not be deleted
  // (that would call into the destroyed context), so the pointer is only dropped.
    _pickFbo = nullptr;
    _pickActive = false;
    _pickBuffer = nullptr;
    _pickBufferSize = 0;
    _nameStack.clear();
}

void pickReleaseResources()
{
    if (_pickFbo != nullptr)
    {
        delete _pickFbo;
        _pickFbo = nullptr;
    }
    _pickActive = false;
    _pickBuffer = nullptr;
    _pickBufferSize = 0;
    _nameStack.clear();
}

} // namespace mgl
#endif // NEW_OPENGL
