// Implementation of the modern OpenGL back-end.
//
// Design notes
// ------------
// The original renderer used OpenGL 1.x immediate mode (glBegin/glEnd), the
// fixed-function transformation pipeline (glPushMatrix/glMultMatrix/...), the
// fixed-function lighting model (glMaterial*/glLight*/GL_LIGHTING) and display
// lists for fonts. None of that exists in a core profile, which is what Qt 6
// requires and which is what we want to render with already in Qt 5.15.
//
// This file implements a *shader based replacement* of exactly the OpenGL 1.x
// subset that the application uses:
//
//   * glBegin/glVertex*/glNormal*/glColor*/glTexCoord* are accumulated in a CPU
//     side vertex array. Every glBegin/glEnd block becomes one draw command
//     that carries a snapshot of the full render state and of the matrices that
//     were current when the block was closed. glEnd therefore never touches the
//     GPU; all commands are uploaded as one VBO and drawn, in order, with a
//     single shader program.
//   * glPushMatrix/glPopMatrix/glMultMatrixd/glTranslate*/glRotate*/glScale*/
//     glOrtho/glLoadMatrixd operate on QMatrix4x4 based stacks.
//   * glMaterial*/glLight*/glFog*/glClipPlane/glEnable(GL_*) only update a CPU
//     side SGlState; the values are pushed as shader uniforms when needed.
//   * anything that needs to observe the GPU (glReadPixels, glClear, glFinish,
//     picking) flushes the batch first, so that ordering is preserved.
//
// The result is a renderer that issues one glDrawArrays per geometric primitive
// block instead of millions of immediate-mode calls, and that works in an
// OpenGL 3.3 core context.

#ifdef NEW_OPENGL

#define MGL_NO_REDIRECTIONS
#include <modernGL/mglCompat.h>
#include <modernGL/mglInternal.h>
#include <modernGL/mglShaders.h>

#include <QOpenGLContext>
#include <QOpenGLFunctions>
#include <QOpenGLShader>
#include <QSurfaceFormat>
#include <QByteArray>

#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <algorithm>

namespace mgl
{

// ---------------------------------------------------------------------------
// Module state
// ---------------------------------------------------------------------------
static bool _initialized = false;
static SGlState _theState;
static CGlMatrixStack _projectionStack;
static CGlMatrixStack _modelViewStack;
static CGlBatch _theBatch;
static SGlPrograms _thePrograms;
static unsigned int _matrixMode = 0x1700; // GL_MODELVIEW

static int _viewport[4] = {0, 0, 1, 1};

static std::vector<SGlState> _attribStack;
static SClientArrays _theClientArrays;
static std::vector<SClientArrays> _clientAttribStack;

// state that has already been pushed to the GPU
static SGlState _appliedGLState;
static bool _appliedStateValid = false;

static void _defaultLog(const char* msg)
{
    if (msg != nullptr)
        std::printf("%s\n", msg);
}

static void (*_logFn)(const char*) = &_defaultLog;

void setLogFunction(void (*fn)(const char*))
{
    _logFn = (fn != nullptr) ? fn : &_defaultLog;
}

static void _log(const std::string& msg)
{
    if (_logFn != nullptr)
        _logFn(msg.c_str());
}

SGlState& state()
{
    return _theState;
}
CGlMatrixStack& projectionStack()
{
    return _projectionStack;
}
CGlMatrixStack& modelViewStack()
{
    return _modelViewStack;
}
CGlBatch& batch()
{
    return _theBatch;
}
SGlPrograms& programs()
{
    return _thePrograms;
}
unsigned int& matrixMode()
{
    return _matrixMode;
}
std::vector<SGlState>& attribStack()
{
    return _attribStack;
}
SClientArrays& clientArrays()
{
    return _theClientArrays;
}
std::vector<SClientArrays>& clientAttribStack()
{
    return _clientAttribStack;
}

void viewport(int x, int y, int w, int h)
{
    _viewport[0] = x;
    _viewport[1] = y;
    _viewport[2] = w;
    _viewport[3] = h;
    batch().flush();
    ::glViewport(x, y, w, h);
}

const int* viewport()
{
    return _viewport;
}
void setViewportSize(int w, int h)
{
    _viewport[2] = w;
    _viewport[3] = h;
}
int viewportWidth()
{
    return _viewport[2];
}
int viewportHeight()
{
    return _viewport[3];
}

QMatrix4x4 currentModelView()
{
    return _modelViewStack.top();
}
QMatrix4x4 currentProjection()
{
    return _projectionStack.top();
}

bool projectToWindow(const double pos[3], double window[3], double& clipW)
{
    const QMatrix4x4& mv = _modelViewStack.top();
    const QMatrix4x4& pr = _projectionStack.top();
    const QVector4D eye((float)pos[0], (float)pos[1], (float)pos[2], 1.0f);
    const QVector4D eyeT = mv * eye;
    const QVector4D clip = pr * eyeT;
    clipW = clip.w();
    if (clip.w() <= 0.0f)
        return false; // behind the eye: the raster position becomes invalid
    const double ndcX = clip.x() / clip.w();
    const double ndcY = clip.y() / clip.w();
    const double ndcZ = clip.z() / clip.w();
    window[0] = _viewport[0] + (ndcX * 0.5 + 0.5) * _viewport[2];
    window[1] = _viewport[1] + (ndcY * 0.5 + 0.5) * _viewport[3];
    window[2] = ndcZ * 0.5 + 0.5;
    return true;
}

void flush()
{
    _theBatch.flush();
}
void flushIfNeeded()
{
    if (_theBatch.pendingVertexCount() != 0)
        _theBatch.flush();
}

// ---------------------------------------------------------------------------
// SGlState
// ---------------------------------------------------------------------------
SGlState::SGlState()
{
    reset();
}

void SGlState::reset()
{
    depthTest = false;
    depthMask = true;
    depthFunc = 0x0203; // GL_LEQUAL
    blend = false;
    blendSrc = 1;       // GL_ONE
    blendDst = 0;       // GL_ZERO
    cullFace = false;
    cullFaceMode = 0x0405; // GL_BACK
    frontFace = 0x0901;    // GL_CCW
    polygonMode = 0x1B02;  // GL_FILL
    lineWidth = 1.0f;
    pointSize = 1.0f;
    lineStipple = false;
    stippleFactor = 1;
    stipplePattern = 0xFFFF;
    lighting = false;
    twoSided = true;
    colorMaterial = false;
    colorMaterialMode = 0x1201; // GL_AMBIENT_AND_DIFFUSE
    currentColor[0] = currentColor[1] = currentColor[2] = currentColor[3] = 1.0f;
    normalize = false;
    scissorTest = false;
    scissorBox[0] = scissorBox[1] = 0;
    scissorBox[2] = scissorBox[3] = 1;
    alphaTest = false;
    alphaFunc = 0x0207; // GL_ALWAYS
    alphaRef = 0.0f;
    fog = false;
    fogMode = 0x2601; // GL_LINEAR
    fogColor[0] = fogColor[1] = fogColor[2] = 0.0f;
    fogColor[3] = 1.0f;
    fogStart = 0.0f;
    fogEnd = 1.0f;
    fogDensity = 1.0f;
    lightModelAmbient[0] = lightModelAmbient[1] = lightModelAmbient[2] = 0.2f;
    lightModelAmbient[3] = 1.0f;
    depthRange[0] = 0.0;
    depthRange[1] = 1.0;
    colorMask[0] = colorMask[1] = colorMask[2] = colorMask[3] = true;
    texture2D = false;
    textureName = 0;
    texEnvMode = 0x2100; // GL_MODULATE
    forcedTextureMode = 0;
    for (int i = 0; i < MGL_MAX_CLIP_PLANES; i++)
    {
        clipPlaneEnabled[i] = false;
        clipPlaneEquation[i][0] = 0.0f;
        clipPlaneEquation[i][1] = 0.0f;
        clipPlaneEquation[i][2] = 1.0f;
        clipPlaneEquation[i][3] = 0.0f;
    }
    polygonOffsetFill = false;
    polygonOffsetPoint = false;
    stencilTest = false;
    dither = true;
    pointSmooth = false;
    lineSmooth = false;
    shadeModel = 0x1D01; // GL_SMOOTH
    material = SMaterial();
    for (int i = 0; i < MGL_MAX_LIGHTS; i++)
        lights[i] = SLight();
}

// ---------------------------------------------------------------------------
// Matrix stack
// ---------------------------------------------------------------------------
CGlMatrixStack::CGlMatrixStack()
{
    _stack.reserve(MGL_MATRIX_STACK_SIZE);
    _stack.push_back(QMatrix4x4());
}

void CGlMatrixStack::push()
{
    if ((int)_stack.size() >= MGL_MATRIX_STACK_SIZE)
        return;
    const QMatrix4x4 m = _stack.back();
    _stack.push_back(m);
}

void CGlMatrixStack::pop()
{
    if (_stack.size() > 1)
        _stack.pop_back();
}

void CGlMatrixStack::loadIdentity()
{
    _stack.back().setToIdentity();
}

void CGlMatrixStack::load(const QMatrix4x4& m)
{
    _stack.back() = m;
}

void CGlMatrixStack::multiply(const QMatrix4x4& m)
{
    const QMatrix4x4 r = _stack.back() * m;
    _stack.back() = r;
}

void CGlMatrixStack::translate(double x, double y, double z)
{
    _stack.back().translate((float)x, (float)y, (float)z);
}

void CGlMatrixStack::rotate(double angleDeg, double x, double y, double z)
{
    _stack.back().rotate((float)angleDeg, (float)x, (float)y, (float)z);
}

void CGlMatrixStack::scale(double x, double y, double z)
{
    _stack.back().scale((float)x, (float)y, (float)z);
}

QMatrix4x4& CGlMatrixStack::top()
{
    return _stack.back();
}

const QMatrix4x4& CGlMatrixStack::top() const
{
    return _stack.back();
}

int CGlMatrixStack::depth() const
{
    return (int)_stack.size();
}

// ---------------------------------------------------------------------------
// Immediate mode replacement
// ---------------------------------------------------------------------------
CGlBatch::CGlBatch()
{
    _mode = 0;
    _inPrimitive = false;
    _vbo = nullptr;
    _vao = nullptr;
    _vboInitialized = false;
    _vboCapacity = 0;
    std::memset(&_cur, 0, sizeof(_cur));
    _cur.nz = 1.0f;
    _cur.cr = _cur.cg = _cur.cb = _cur.ca = 1.0f;
    _cur.ps = 1.0f;
    _primVerts.reserve(4096);
    _verts.reserve(8192);
    _cmds.reserve(1024);
}

bool CGlBatch::isInPrimitive() const
{
    return _inPrimitive;
}

int CGlBatch::pendingVertexCount() const
{
    return (int)_verts.size();
}

void CGlBatch::begin(unsigned int mode)
{
    if (_inPrimitive)
        end();
    _mode = mode;
    _inPrimitive = true;
    _primVerts.clear();
    _cur.ps = _theState.pointSize;
    _cur.cr = _theState.currentColor[0];
    _cur.cg = _theState.currentColor[1];
    _cur.cb = _theState.currentColor[2];
    _cur.ca = _theState.currentColor[3];
}

void CGlBatch::setPointSize(float s)
{
    _cur.ps = s;
}

void CGlBatch::vertex(const double* p)
{
    if (!_inPrimitive)
        return;
    _cur.px = (float)p[0];
    _cur.py = (float)p[1];
    _cur.pz = (float)p[2];
    _primVerts.push_back(_cur);
}

void CGlBatch::vertex(float x, float y, float z)
{
    if (!_inPrimitive)
        return;
    _cur.px = x;
    _cur.py = y;
    _cur.pz = z;
    _primVerts.push_back(_cur);
}

void CGlBatch::normal(const float* n)
{
    _cur.nx = n[0];
    _cur.ny = n[1];
    _cur.nz = n[2];
}

void CGlBatch::normal(float x, float y, float z)
{
    _cur.nx = x;
    _cur.ny = y;
    _cur.nz = z;
}

void CGlBatch::color(const float* c)
{
    _cur.cr = c[0];
    _cur.cg = c[1];
    _cur.cb = c[2];
    _cur.ca = c[3];
}

void CGlBatch::color(float r, float g, float b, float a)
{
    _cur.cr = r;
    _cur.cg = g;
    _cur.cb = b;
    _cur.ca = a;
}

void CGlBatch::texCoord(const float* t)
{
    _cur.tu = t[0];
    _cur.tv = t[1];
}

void CGlBatch::texCoord(float u, float v)
{
    _cur.tu = u;
    _cur.tv = v;
}

void CGlBatch::_emitTriangle(const SVertex& a, const SVertex& b, const SVertex& c)
{
    _verts.push_back(a);
    _verts.push_back(b);
    _verts.push_back(c);
}

static bool _sameDrawContext(const SDrawCmd& a, const SDrawCmd& b)
{
    if (a.mode != b.mode)
        return false;
    if (a.pickName != b.pickName)
        return false;
    if (a.projection != b.projection)
        return false;
    if (a.modelView != b.modelView)
        return false;
    if (std::memcmp(&a.state.material, &b.state.material, sizeof(SMaterial)) != 0)
        return false;
    if (std::memcmp(a.state.lights, b.state.lights, sizeof(b.state.lights)) != 0)
        return false;
    const SGlState& sa = a.state;
    const SGlState& sb = b.state;

    // Every state that ends up being applied to the GPU has to be compared,
    // otherwise two draw calls that only differ in e.g. the scissor rectangle,
    // the cull mode or the depth test would be merged into one and rendered
    // with the wrong state.
    if (sa.depthTest != sb.depthTest || sa.depthMask != sb.depthMask || sa.depthFunc != sb.depthFunc)
        return false;
    if (sa.scissorTest != sb.scissorTest)
        return false;
    for (int i = 0; i < 4; i++)
    {
        if (sa.scissorBox[i] != sb.scissorBox[i] || sa.colorMask[i] != sb.colorMask[i] ||
            sa.currentColor[i] != sb.currentColor[i])
            return false;
    }
    if (sa.cullFace != sb.cullFace || sa.cullFaceMode != sb.cullFaceMode || sa.frontFace != sb.frontFace)
        return false;
    if (sa.polygonMode != sb.polygonMode || sa.lineWidth != sb.lineWidth || sa.pointSize != sb.pointSize)
        return false;
    if (sa.polygonOffsetFill != sb.polygonOffsetFill || sa.stencilTest != sb.stencilTest)
        return false;
    if (sa.depthRange[0] != sb.depthRange[0] || sa.depthRange[1] != sb.depthRange[1])
        return false;
    if (sa.lighting != sb.lighting || sa.texture2D != sb.texture2D || sa.textureName != sb.textureName ||
        sa.texEnvMode != sb.texEnvMode || sa.forcedTextureMode != sb.forcedTextureMode || sa.fog != sb.fog ||
        sa.fogMode != sb.fogMode || sa.blend != sb.blend || sa.blendSrc != sb.blendSrc ||
        sa.blendDst != sb.blendDst || sa.colorMaterial != sb.colorMaterial ||
        sa.colorMaterialMode != sb.colorMaterialMode || sa.alphaTest != sb.alphaTest ||
        sa.alphaFunc != sb.alphaFunc || sa.alphaRef != sb.alphaRef || sa.lineStipple != sb.lineStipple ||
        sa.stippleFactor != sb.stippleFactor || sa.stipplePattern != sb.stipplePattern ||
        sa.pointSmooth != sb.pointSmooth || sa.lineSmooth != sb.lineSmooth || sa.shadeModel != sb.shadeModel ||
        sa.normalize != sb.normalize || sa.twoSided != sb.twoSided || sa.dither != sb.dither)
        return false;
    if (sa.fogStart != sb.fogStart || sa.fogEnd != sb.fogEnd || sa.fogDensity != sb.fogDensity)
        return false;
    for (int i = 0; i < MGL_MAX_CLIP_PLANES; i++)
    {
        if (sa.clipPlaneEnabled[i] != sb.clipPlaneEnabled[i])
            return false;
        if (sa.clipPlaneEnabled[i])
        {
            for (int j = 0; j < 4; j++)
            {
                if (sa.clipPlaneEquation[i][j] != sb.clipPlaneEquation[i][j])
                    return false;
            }
        }
    }
    return true;
}

void CGlBatch::_pushCommand(unsigned int mode, int first, int count)
{
    if ((_cmds.size() != 0) && (_cmds.back().first + _cmds.back().count == first))
    {
        SDrawCmd probe;
        probe.mode = mode;
        probe.first = first;
        probe.count = count;
        probe.projection = _projectionStack.top();
        probe.modelView = _modelViewStack.top();
        probe.state = _theState;
        probe.pickName = pickGetName();
        if (_sameDrawContext(_cmds.back(), probe))
        {
            _cmds.back().count += count;
            return;
        }
    }

    SDrawCmd cmd;
    cmd.mode = mode;
    cmd.first = first;
    cmd.count = count;
    cmd.projection = _projectionStack.top();
    cmd.modelView = _modelViewStack.top();
    cmd.state = _theState;
    cmd.pickName = pickGetName();
    _cmds.push_back(cmd);
}

void CGlBatch::end()
{
    if (!_inPrimitive)
        return;
    _inPrimitive = false;

    const size_t n = _primVerts.size();
    if (n == 0)
        return;

    const int first = (int)_verts.size();
    unsigned int outMode = _mode;

    switch (_mode)
    {
    case 0x0007: // GL_QUADS
        for (size_t i = 0; i + 3 < n; i += 4)
        {
            _emitTriangle(_primVerts[i + 0], _primVerts[i + 1], _primVerts[i + 2]);
            _emitTriangle(_primVerts[i + 0], _primVerts[i + 2], _primVerts[i + 3]);
        }
        outMode = 0x0004; // GL_TRIANGLES
        break;
    case 0x0008: // GL_QUAD_STRIP
        for (size_t i = 0; i + 3 < n; i += 2)
        {
            _emitTriangle(_primVerts[i + 0], _primVerts[i + 1], _primVerts[i + 3]);
            _emitTriangle(_primVerts[i + 0], _primVerts[i + 3], _primVerts[i + 2]);
        }
        outMode = 0x0004;
        break;
    case 0x0009: // GL_POLYGON (convex fan)
        for (size_t i = 1; i + 1 < n; i++)
            _emitTriangle(_primVerts[0], _primVerts[i], _primVerts[i + 1]);
        outMode = 0x0004;
        break;
    default:
        _verts.insert(_verts.end(), _primVerts.begin(), _primVerts.end());
        break;
    }

    const int count = (int)_verts.size() - first;
    if (count == 0)
        return;

    _pushCommand(outMode, first, count);

    if ((int)_verts.size() > MGL_MAX_VERTICES_PER_FLUSH)
        flush();
}

// ---------------------------------------------------------------------------
// Client-side vertex arrays
// ---------------------------------------------------------------------------
SClientArrays::SClientArrays()
{
    reset();
}

void SClientArrays::reset()
{
    vertexEnabled = false;
    vertexSize = 3;
    vertexType = GL_FLOAT;
    vertexStride = 0;
    vertexPtr = nullptr;

    normalEnabled = false;
    normalType = GL_FLOAT;
    normalStride = 0;
    normalPtr = nullptr;

    colorEnabled = false;
    colorSize = 4;
    colorType = GL_FLOAT;
    colorStride = 0;
    colorPtr = nullptr;

    texCoordEnabled = false;
    texCoordSize = 2;
    texCoordType = GL_FLOAT;
    texCoordStride = 0;
    texCoordPtr = nullptr;
}

bool SClientArrays::anyEnabled() const
{
    return vertexEnabled || normalEnabled || colorEnabled || texCoordEnabled;
}

// Number of bytes a single element of the given GL type occupies.
static int _typeSize(unsigned int t)
{
    if (t == GL_UNSIGNED_BYTE)
        return 1;
    if (t == GL_SHORT || t == GL_UNSIGNED_SHORT || t == 0x1406 /*GL_FLOAT*/)
        return (t == 0x1406) ? 4 : 2;
    return 4;
}

// Copies `count` vertices of the currently enabled client arrays into the
// batch. `first` is the first element index (as in glDrawArrays).
void CGlBatch::fillFromClientArrays(unsigned int mode, int first, int count)
{
    if (_inPrimitive)
        end();
    if (count <= 0)
        return;

    const SClientArrays& ca = clientArrays();
    const int start = (int)_verts.size();

    for (int i = 0; i < count; i++)
    {
        const size_t idx = (size_t)(first + i);
        SVertex v = _cur; // keeps the current normal/colour when no array is enabled

        if (ca.vertexEnabled && (ca.vertexPtr != nullptr))
        {
            const int elementSize = _typeSize(ca.vertexType) * ca.vertexSize;
            const int stride = (ca.vertexStride != 0) ? ca.vertexStride : elementSize;
            const char* p = (const char*)ca.vertexPtr + idx * (size_t)stride;
            if (ca.vertexType == 0x1406) // GL_FLOAT
            {
                const float* f = (const float*)p;
                v.px = f[0];
                v.py = f[1];
                v.pz = f[2];
            }
            else
            {
                const double* d = (const double*)p;
                v.px = (float)d[0];
                v.py = (float)d[1];
                v.pz = (float)d[2];
            }
        }

        if (ca.normalEnabled && (ca.normalPtr != nullptr))
        {
            const int elementSize = _typeSize(ca.normalType) * 3;
            const int stride = (ca.normalStride != 0) ? ca.normalStride : elementSize;
            const char* p = (const char*)ca.normalPtr + idx * (size_t)stride;
            const float* f = (const float*)p; // only GL_FLOAT is used by the application
            v.nx = f[0];
            v.ny = f[1];
            v.nz = f[2];
        }

        if (ca.colorEnabled && (ca.colorPtr != nullptr))
        {
            if (ca.colorType == GL_UNSIGNED_BYTE)
            {
                const int elementSize = 1 * ca.colorSize;
                const int stride = (ca.colorStride != 0) ? ca.colorStride : elementSize;
                const unsigned char* c = (const unsigned char*)ca.colorPtr + idx * (size_t)stride;
                v.cr = (float)c[0] / 255.0f;
                v.cg = (float)c[1] / 255.0f;
                v.cb = (float)c[2] / 255.0f;
                v.ca = (ca.colorSize >= 4) ? ((float)c[3] / 255.0f) : 1.0f;
            }
            else
            {
                const int elementSize = _typeSize(ca.colorType) * ca.colorSize;
                const int stride = (ca.colorStride != 0) ? ca.colorStride : elementSize;
                const float* c = (const float*)((const char*)ca.colorPtr + idx * (size_t)stride);
                v.cr = c[0];
                v.cg = c[1];
                v.cb = c[2];
                v.ca = (ca.colorSize >= 4) ? c[3] : 1.0f;
            }
        }

        if (ca.texCoordEnabled && (ca.texCoordPtr != nullptr))
        {
            const int elementSize = _typeSize(ca.texCoordType) * ca.texCoordSize;
            const int stride = (ca.texCoordStride != 0) ? ca.texCoordStride : elementSize;
            const char* p = (const char*)ca.texCoordPtr + idx * (size_t)stride;
            const float* f = (const float*)p;
            v.tu = f[0];
            v.tv = f[1];
        }

        _verts.push_back(v);
    }

    _pushCommand(mode, start, count);
}

// ---------------------------------------------------------------------------
// Uniform upload
// ---------------------------------------------------------------------------
static int _normalisedAlphaFunc(unsigned int f)
{
    switch (f)
    {
    case 0x0200: return 0; // GL_NEVER
    case 0x0201: return 1; // GL_LESS
    case 0x0202: return 2; // GL_EQUAL
    case 0x0203: return 3; // GL_LEQUAL
    case 0x0204: return 4; // GL_GREATER
    case 0x0205: return 5; // GL_NOTEQUAL
    case 0x0206: return 6; // GL_GEQUAL
    default:     return 7; // GL_ALWAYS
    }
}

static int _textureModeFromEnv(unsigned int env)
{
    switch (env)
    {
    case 0x2100: return 1; // GL_MODULATE
    case 0x2101: return 2; // GL_DECAL
    case 0x0104: return 3; // GL_ADD
    case 0x0BE2: return 4; // GL_BLEND
    default:     return 1;
    }
}

void uploadUniforms(const SGlState& s, const QMatrix4x4& projection, const QMatrix4x4& modelView,
                    unsigned int primitiveMode)
{
    QOpenGLShaderProgram* p = _thePrograms.main;
    if (p == nullptr)
        return;

    p->setUniformValue("uMaterialAmbientDiffuse",
                       QVector4D(s.material.ambientDiffuse[0], s.material.ambientDiffuse[1],
                                 s.material.ambientDiffuse[2], s.material.ambientDiffuse[3]));
    p->setUniformValue("uMaterialSpecular",
                       QVector4D(s.material.specular[0], s.material.specular[1], s.material.specular[2],
                                 s.material.specular[3]));
    p->setUniformValue("uMaterialEmission",
                       QVector4D(s.material.emission[0], s.material.emission[1], s.material.emission[2],
                                 s.material.emission[3]));
    p->setUniformValue("uMaterialShininess", s.material.shininess);

    // GL_AMBIENT_AND_DIFFUSE is 0x1602 (0x1200 is GL_AMBIENT, 0x1201 GL_DIFFUSE,
    // 0x1202 GL_SPECULAR, 0x1600 GL_EMISSION, 0x1601 GL_SHININESS).
    int cmMode = 0;
    if (s.colorMaterial)
    {
        if ((s.colorMaterialMode == 0x1602) || // GL_AMBIENT_AND_DIFFUSE
            (s.colorMaterialMode == 0x1200) || // GL_AMBIENT
            (s.colorMaterialMode == 0x1201))   // GL_DIFFUSE
            cmMode = 1;
        else if (s.colorMaterialMode == 0x1202) // GL_SPECULAR
            cmMode = 2;
        else if (s.colorMaterialMode == 0x1600) // GL_EMISSION
            cmMode = 3;
        else if (s.colorMaterialMode == 0x1601) // GL_SHININESS
            cmMode = 4;
    }
    p->setUniformValue("uColorMaterialMode", cmMode);

    p->setUniformValue("uLightingEnabled", s.lighting ? 1 : 0);
    p->setUniformValue("uTwoSided", s.twoSided ? 1 : 0);

    QVector4D lightPos[MGL_MAX_LIGHTS];
    QVector4D lightDif[MGL_MAX_LIGHTS];
    QVector4D lightSpec[MGL_MAX_LIGHTS];
    QVector3D lightSpotDir[MGL_MAX_LIGHTS];
    QVector3D lightSpotPar[MGL_MAX_LIGHTS];
    QVector3D lightAtten[MGL_MAX_LIGHTS];
    int lightCount = 0;
    for (int i = 0; i < MGL_MAX_LIGHTS; i++)
    {
        const SLight& l = s.lights[i];
        lightPos[i] = QVector4D(l.position[0], l.position[1], l.position[2], l.position[3]);
        lightDif[i] = QVector4D(l.diffuse[0], l.diffuse[1], l.diffuse[2], l.diffuse[3]);
        lightSpec[i] = QVector4D(l.specular[0], l.specular[1], l.specular[2], l.specular[3]);
        lightSpotDir[i] = QVector3D(l.spotDirection[0], l.spotDirection[1], l.spotDirection[2]);
        lightSpotPar[i] = QVector3D(l.spotCutoffCos, 0.0f, l.spotExponent);
        lightAtten[i] = QVector3D(l.attenuation[0], l.attenuation[1], l.attenuation[2]);
        if (l.enabled)
            lightCount = i + 1;
    }
    p->setUniformValue("uLightCount", lightCount);
    p->setUniformValueArray("uLightPosition", lightPos, MGL_MAX_LIGHTS);
    p->setUniformValueArray("uLightDiffuse", lightDif, MGL_MAX_LIGHTS);
    p->setUniformValueArray("uLightSpecular", lightSpec, MGL_MAX_LIGHTS);
    p->setUniformValueArray("uLightSpotDirection", lightSpotDir, MGL_MAX_LIGHTS);
    p->setUniformValueArray("uLightSpotParams", lightSpotPar, MGL_MAX_LIGHTS);
    p->setUniformValueArray("uLightAttenuation", lightAtten, MGL_MAX_LIGHTS);
    p->setUniformValue("uLightModelAmbient",
                       QVector4D(s.lightModelAmbient[0], s.lightModelAmbient[1], s.lightModelAmbient[2],
                                 s.lightModelAmbient[3]));

    p->setUniformValue("uFogEnabled", s.fog ? 1 : 0);
    int fogMode = 0;
    if (s.fogMode == 0x0800)      fogMode = 1; // GL_EXP
    else if (s.fogMode == 0x0801) fogMode = 2; // GL_EXP2
    else                          fogMode = 0; // GL_LINEAR
    p->setUniformValue("uFogMode", fogMode);
    p->setUniformValue("uFogColor", QVector3D(s.fogColor[0], s.fogColor[1], s.fogColor[2]));
    p->setUniformValue("uFogStart", s.fogStart);
    p->setUniformValue("uFogEnd", s.fogEnd);
    p->setUniformValue("uFogDensity", s.fogDensity);

    int texMode = 0;
    if (s.forcedTextureMode != 0)
        texMode = s.forcedTextureMode;
    else if (s.texture2D)
        texMode = _textureModeFromEnv(s.texEnvMode);
    p->setUniformValue("uTextureMode", texMode);
    p->setUniformValue("uTexture", 0);

    p->setUniformValue("uAlphaTestEnabled", s.alphaTest ? 1 : 0);
    p->setUniformValue("uAlphaFunc", _normalisedAlphaFunc(s.alphaFunc));
    p->setUniformValue("uAlphaRef", s.alphaRef);

    // Line stippling only affects lines (including polygons drawn in wireframe
    // mode), exactly like in the fixed-function pipeline.
    const bool isLinePrimitive =
        (primitiveMode == 0x0001) /*GL_LINES*/ || (primitiveMode == 0x0002) /*GL_LINE_LOOP*/ ||
        (primitiveMode == 0x0003) /*GL_LINE_STRIP*/ ||
        ((s.polygonMode == 0x1B01) /*GL_LINE*/ && (primitiveMode == 0x0004));
    p->setUniformValue("uLineStippleEnabled", (s.lineStipple && isLinePrimitive) ? 1 : 0);
    p->setUniformValue("uStipplePattern", (int)s.stipplePattern);

    p->setUniformValue("uPrimitiveIsPoints", (primitiveMode == 0x0000) ? 1 : 0);
    p->setUniformValue("uPointSmooth", s.pointSmooth ? 1 : 0);

    int clipCount = 0;
    QVector4D clipPlanes[MGL_MAX_CLIP_PLANES];
    for (int i = 0; i < MGL_MAX_CLIP_PLANES; i++)
    {
        clipPlanes[i] = QVector4D(s.clipPlaneEquation[i][0], s.clipPlaneEquation[i][1], s.clipPlaneEquation[i][2],
                                  s.clipPlaneEquation[i][3]);
        if (s.clipPlaneEnabled[i])
            clipCount = i + 1;
    }
    p->setUniformValue("uClipPlaneCount", clipCount);
    p->setUniformValueArray("uClipPlanes", clipPlanes, MGL_MAX_CLIP_PLANES);

    p->setUniformValue("uProjectionMatrix", projection);
    p->setUniformValue("uModelViewMatrix", modelView);
    p->setUniformValue("uNormalMatrix", modelView.normalMatrix());
}

// ---------------------------------------------------------------------------
// Render-state application
// ---------------------------------------------------------------------------
// Pushes every state of `s` to the GPU (used whenever the cached state is not
// known to be up to date, e.g. after a context switch).
static void _applyAllState(const SGlState& s, bool scissorOn)
{
    s.depthTest ? ::glEnable(GL_DEPTH_TEST) : ::glDisable(GL_DEPTH_TEST);
    ::glDepthMask(s.depthMask ? GL_TRUE : GL_FALSE);
    ::glDepthFunc(s.depthFunc);
    s.blend ? ::glEnable(GL_BLEND) : ::glDisable(GL_BLEND);
    ::glBlendFunc(s.blendSrc, s.blendDst);
    s.cullFace ? ::glEnable(GL_CULL_FACE) : ::glDisable(GL_CULL_FACE);
    ::glCullFace(s.cullFaceMode);
    ::glFrontFace(s.frontFace);
    ::glPolygonMode(GL_FRONT_AND_BACK, s.polygonMode);
    ::glLineWidth(s.lineWidth);
    scissorOn ? ::glEnable(GL_SCISSOR_TEST) : ::glDisable(GL_SCISSOR_TEST);
    ::glScissor(s.scissorBox[0], s.scissorBox[1], s.scissorBox[2], s.scissorBox[3]);
    s.stencilTest ? ::glEnable(GL_STENCIL_TEST) : ::glDisable(GL_STENCIL_TEST);
    s.polygonOffsetFill ? ::glEnable(GL_POLYGON_OFFSET_FILL) : ::glDisable(GL_POLYGON_OFFSET_FILL);
    ::glColorMask(s.colorMask[0] ? GL_TRUE : GL_FALSE, s.colorMask[1] ? GL_TRUE : GL_FALSE,
                  s.colorMask[2] ? GL_TRUE : GL_FALSE, s.colorMask[3] ? GL_TRUE : GL_FALSE);
    ::glDepthRange(s.depthRange[0], s.depthRange[1]);
}

static void _applyGLState(const SGlState& s)
{
    // The GL state is per context while SGlState is a single global snapshot:
    // after a context switch the cached "already applied" state is not valid.
    static QOpenGLContext* lastContext = nullptr;
    QOpenGLContext* ctx = QOpenGLContext::currentContext();
    if (ctx != lastContext)
    {
        lastContext = ctx;
        _appliedStateValid = false;
    }

    // The scissor rectangle is given in window coordinates. The picking pass
    // renders into a small off-screen target, where that rectangle would clip
    // everything away, so it is disabled while picking.
    const bool scissorOn = s.scissorTest && !pickIsActive();

    if (!_appliedStateValid)
    {
        _applyAllState(s, scissorOn);
        _appliedGLState = s;
        _appliedGLState.scissorTest = scissorOn;
        _appliedStateValid = true;
        return;
    }

    const SGlState& a = _appliedGLState;
    if (a.depthTest != s.depthTest)
        s.depthTest ? ::glEnable(GL_DEPTH_TEST) : ::glDisable(GL_DEPTH_TEST);
    if (a.depthMask != s.depthMask)
        ::glDepthMask(s.depthMask ? GL_TRUE : GL_FALSE);
    if (a.depthFunc != s.depthFunc)
        ::glDepthFunc(s.depthFunc);
    if (a.blend != s.blend)
        s.blend ? ::glEnable(GL_BLEND) : ::glDisable(GL_BLEND);
    if (a.blendSrc != s.blendSrc || a.blendDst != s.blendDst)
        ::glBlendFunc(s.blendSrc, s.blendDst);
    if (a.cullFace != s.cullFace)
        s.cullFace ? ::glEnable(GL_CULL_FACE) : ::glDisable(GL_CULL_FACE);
    if (a.cullFaceMode != s.cullFaceMode)
        ::glCullFace(s.cullFaceMode);
    if (a.frontFace != s.frontFace)
        ::glFrontFace(s.frontFace);
    if (a.polygonMode != s.polygonMode)
        ::glPolygonMode(GL_FRONT_AND_BACK, s.polygonMode);
    if (a.lineWidth != s.lineWidth)
        ::glLineWidth(s.lineWidth);
    if (a.scissorTest != scissorOn)
        scissorOn ? ::glEnable(GL_SCISSOR_TEST) : ::glDisable(GL_SCISSOR_TEST);
    if (scissorOn && (a.scissorBox[0] != s.scissorBox[0] || a.scissorBox[1] != s.scissorBox[1] ||
                      a.scissorBox[2] != s.scissorBox[2] || a.scissorBox[3] != s.scissorBox[3]))
        ::glScissor(s.scissorBox[0], s.scissorBox[1], s.scissorBox[2], s.scissorBox[3]);
    if (a.stencilTest != s.stencilTest)
        s.stencilTest ? ::glEnable(GL_STENCIL_TEST) : ::glDisable(GL_STENCIL_TEST);
    if (a.polygonOffsetFill != s.polygonOffsetFill)
        s.polygonOffsetFill ? ::glEnable(GL_POLYGON_OFFSET_FILL) : ::glDisable(GL_POLYGON_OFFSET_FILL);
    if (a.colorMask[0] != s.colorMask[0] || a.colorMask[1] != s.colorMask[1] || a.colorMask[2] != s.colorMask[2] ||
        a.colorMask[3] != s.colorMask[3])
        ::glColorMask(s.colorMask[0] ? GL_TRUE : GL_FALSE, s.colorMask[1] ? GL_TRUE : GL_FALSE,
                      s.colorMask[2] ? GL_TRUE : GL_FALSE, s.colorMask[3] ? GL_TRUE : GL_FALSE);
    if (a.depthRange[0] != s.depthRange[0] || a.depthRange[1] != s.depthRange[1])
        ::glDepthRange(s.depthRange[0], s.depthRange[1]);
    _appliedGLState = s;
    _appliedGLState.scissorTest = scissorOn;
}

void applyRenderStates()
{
    _appliedStateValid = false;
    _applyGLState(_theState);
}

// ---------------------------------------------------------------------------
// Batch flush
// ---------------------------------------------------------------------------
void CGlBatch::releaseGL()
{
    // Releases the streaming buffer and the VAO. This has to happen while the GL
    // context is still current. Without a context the wrappers are simply dropped:
    // destroying them later (at process exit, from the static destructors that run
    // during DllMain detach) calls into a context that no longer exists.
    if (QOpenGLContext::currentContext() != nullptr)
    {
        if (_vbo != nullptr)
        {
            if (_vboInitialized)
                _vbo->destroy();
            delete _vbo;
        }
        if (_vao != nullptr)
        {
            if (_vao->isCreated())
                _vao->destroy();
            delete _vao;
        }
    }
    _vbo = nullptr;
    _vao = nullptr;
    _vboInitialized = false;
    _vboCapacity = 0;
}

void CGlBatch::flush()
{
    if (_inPrimitive)
        end();

    if (_verts.size() == 0)
    {
        _cmds.clear();
        return;
    }

    if ((_thePrograms.main == nullptr) || !_thePrograms.initialized)
    {
        _verts.clear();
        _cmds.clear();
        return;
    }

    QOpenGLContext* ctx = QOpenGLContext::currentContext();
    if (ctx == nullptr)
    {
        _verts.clear();
        _cmds.clear();
        return;
    }
    QOpenGLFunctions* f = ctx->functions();

    // --- streaming buffer ---------------------------------------------------
    if (!_vboInitialized)
    {
        if (_vao == nullptr)
            _vao = new QOpenGLVertexArrayObject();
        if (!_vao->isCreated())
            _vao->create();
        if (_vbo == nullptr)
            _vbo = new QOpenGLBuffer(QOpenGLBuffer::VertexBuffer);
        _vbo->setUsagePattern(QOpenGLBuffer::StreamDraw);
        if (!_vbo->create())
        {
            _verts.clear();
            _cmds.clear();
            return;
        }
        _vboInitialized = true;
        _vboCapacity = 0;
    }

    _vao->bind();
    _vbo->bind();
    const int needed = (int)_verts.size();
    if (needed > _vboCapacity)
    {
        _vboCapacity = needed + needed / 2 + 4096;
        _vbo->allocate(_vboCapacity * (int)sizeof(SVertex));
    }
    void* dst = _vbo->map(QOpenGLBuffer::WriteOnly);
    if (dst == nullptr)
    {
        _vbo->release();
        _vao->release();
        _verts.clear();
        _cmds.clear();
        return;
    }
    std::memcpy(dst, _verts.data(), (size_t)needed * sizeof(SVertex));
    _vbo->unmap();

    const GLsizei stride = (GLsizei)sizeof(SVertex);
    f->glEnableVertexAttribArray(ATTRIB_POSITION);
    f->glVertexAttribPointer(ATTRIB_POSITION, 3, GL_FLOAT, GL_FALSE, stride, (const void*)0);
    f->glEnableVertexAttribArray(ATTRIB_NORMAL);
    f->glVertexAttribPointer(ATTRIB_NORMAL, 3, GL_FLOAT, GL_FALSE, stride, (const void*)(3 * sizeof(float)));
    f->glEnableVertexAttribArray(ATTRIB_COLOR);
    f->glVertexAttribPointer(ATTRIB_COLOR, 4, GL_FLOAT, GL_FALSE, stride, (const void*)(6 * sizeof(float)));
    f->glEnableVertexAttribArray(ATTRIB_TEXCOORD);
    f->glVertexAttribPointer(ATTRIB_TEXCOORD, 2, GL_FLOAT, GL_FALSE, stride, (const void*)(10 * sizeof(float)));
    f->glEnableVertexAttribArray(ATTRIB_POINTSIZE);
    f->glVertexAttribPointer(ATTRIB_POINTSIZE, 1, GL_FLOAT, GL_FALSE, stride, (const void*)(12 * sizeof(float)));
        _vao->release();

    // --- draw ---------------------------------------------------------------
    const bool picking = pickIsActive();
    QOpenGLShaderProgram* prog = picking ? _thePrograms.pick : _thePrograms.main;
    if (prog == nullptr || !prog->bind())
    {
        _verts.clear();
        _cmds.clear();
        return;
    }

    // Save the live state/matrices; drawing temporarily restores per-command
    // snapshots and must not clobber what the legacy code is working with.
    const SGlState savedState = _theState;
    const QMatrix4x4 savedProjection = _projectionStack.top();
    const QMatrix4x4 savedModelView = _modelViewStack.top();
    _appliedStateValid = false;

    _vao->bind();

    GLuint boundTexture = 0xFFFFFFFFu; // unknown: force a bind on the first command
    if (picking)
    {
        for (size_t i = 0; i < _cmds.size(); i++)
        {
            SDrawCmd& c = _cmds[i];
            // Bitmap text does not generate picking hits (glBitmap never did).
            if (c.state.forcedTextureMode == 5)
                continue;
            _applyGLState(c.state);
            prog->setUniformValue("uProjectionMatrix", c.projection);
            prog->setUniformValue("uModelViewMatrix", c.modelView);
            prog->setUniformValue("uNormalMatrix", c.modelView.normalMatrix());
            prog->setUniformValue("uPickHasName", 1);
            const unsigned int enc = (unsigned int)(c.pickName + 1) & 0x00FFFFFFu;
            prog->setUniformValue("uPickName", (int)enc);
            f->glDrawArrays((GLenum)c.mode, c.first, c.count);
        }
    }
    else
    {
        for (size_t i = 0; i < _cmds.size(); i++)
        {
            SDrawCmd& c = _cmds[i];
            _applyGLState(c.state);

            const unsigned int wanted = (c.state.texture2D || (c.state.forcedTextureMode == 5))
                                            ? c.state.textureName
                                            : 0;
            if (wanted != boundTexture)
            {
                f->glActiveTexture(GL_TEXTURE0);
                ::glBindTexture(GL_TEXTURE_2D, wanted);
                boundTexture = wanted;
            }

            uploadUniforms(c.state, c.projection, c.modelView, c.mode);
            f->glDrawArrays((GLenum)c.mode, c.first, c.count);
        }
    }

        _vao->release();
    prog->release();

    // restore
    _theState = savedState;
    _projectionStack.top() = savedProjection;
    _modelViewStack.top() = savedModelView;
    _appliedStateValid = false;

    _verts.clear();
    _cmds.clear();
}

// ---------------------------------------------------------------------------
// Meshes already stored in GPU buffer objects (CGlBufferObjects)
// ---------------------------------------------------------------------------
// Pointer on purpose: see CGlBatch::releaseGL().
static QOpenGLVertexArrayObject* _meshBufferVao = nullptr;
static bool _meshBufferVaoCreated = false;

void drawMeshBuffers(unsigned int mode, unsigned int posBufferId, unsigned int normalBufferId,
                     unsigned int texCoordBufferId, int count)
{
    if (!_initialized || (_thePrograms.main == nullptr) || (posBufferId == 0) || (count <= 0))
        return;

    // Pending immediate-mode geometry must be drawn first to keep the order of
    // the legacy draw calls.
    _theBatch.flush();

    QOpenGLContext* ctx = QOpenGLContext::currentContext();
    if (ctx == nullptr)
        return;
    QOpenGLFunctions* f = ctx->functions();

    if (_meshBufferVao == nullptr)
        _meshBufferVao = new QOpenGLVertexArrayObject();
    if (!_meshBufferVaoCreated)
    {
        _meshBufferVao->create();
        _meshBufferVaoCreated = true;
    }


    // During a picking pass the geometry has to go through the picking program,
    // which writes the current pick name instead of a shaded colour.
    const bool picking = pickIsActive();
    QOpenGLShaderProgram* prog = picking ? _thePrograms.pick : _thePrograms.main;
    if ((prog == nullptr) || !prog->bind())
        return;

    _meshBufferVao->bind();

    f->glBindBuffer(GL_ARRAY_BUFFER, posBufferId);
    f->glEnableVertexAttribArray(ATTRIB_POSITION);
    f->glVertexAttribPointer(ATTRIB_POSITION, 3, GL_FLOAT, GL_FALSE, 0, (const void*)0);

    if (normalBufferId != 0)
    {
        f->glBindBuffer(GL_ARRAY_BUFFER, normalBufferId);
        f->glEnableVertexAttribArray(ATTRIB_NORMAL);
        f->glVertexAttribPointer(ATTRIB_NORMAL, 3, GL_FLOAT, GL_FALSE, 0, (const void*)0);
    }
    else
    {
        f->glDisableVertexAttribArray(ATTRIB_NORMAL);
        f->glVertexAttrib3f(ATTRIB_NORMAL, 0.0f, 0.0f, 1.0f);
    }

    if (texCoordBufferId != 0)
    {
        f->glBindBuffer(GL_ARRAY_BUFFER, texCoordBufferId);
        f->glEnableVertexAttribArray(ATTRIB_TEXCOORD);
        f->glVertexAttribPointer(ATTRIB_TEXCOORD, 2, GL_FLOAT, GL_FALSE, 0, (const void*)0);
    }
    else
    {
        f->glDisableVertexAttribArray(ATTRIB_TEXCOORD);
        f->glVertexAttrib2f(ATTRIB_TEXCOORD, 0.0f, 0.0f);
    }

    f->glDisableVertexAttribArray(ATTRIB_COLOR);
    f->glVertexAttrib4f(ATTRIB_COLOR, _theState.currentColor[0], _theState.currentColor[1],
                        _theState.currentColor[2], _theState.currentColor[3]);
    f->glDisableVertexAttribArray(ATTRIB_POINTSIZE);
    f->glVertexAttrib1f(ATTRIB_POINTSIZE, 1.0f);

    _applyGLState(_theState);
    if (picking)
    {
        prog->setUniformValue("uProjectionMatrix", _projectionStack.top());
        prog->setUniformValue("uModelViewMatrix", _modelViewStack.top());
        prog->setUniformValue("uNormalMatrix", _modelViewStack.top().normalMatrix());
        prog->setUniformValue("uPickHasName", 1);
        const unsigned int enc = (unsigned int)(pickGetName() + 1) & 0x00FFFFFFu;
        prog->setUniformValue("uPickName", (int)enc);
        _appliedStateValid = false;
    }
    else
    {
        uploadUniforms(_theState, _projectionStack.top(), _modelViewStack.top(), mode);
        if (_theState.texture2D && (_theState.textureName != 0))
        {
            f->glActiveTexture(GL_TEXTURE0);
            ::glBindTexture(GL_TEXTURE_2D, _theState.textureName);
        }
    }
    f->glDrawArrays((GLenum)mode, 0, count);

    _meshBufferVao->release();
    prog->release();
}

// ---------------------------------------------------------------------------
// Initialisation
// ---------------------------------------------------------------------------
// The shaders are written for OpenGL 3.3 (GLSL 3.30), but macOS only ever hands
// out a 3.2 core profile (GLSL 1.50) when 3.3 is requested, and 3.30 does not
// compile there. The version line is therefore prepended here and the attribute
// locations are bound explicitly, which makes the same sources work with both
// GLSL 1.50 and 3.30. If 3.30 fails the program is rebuilt with 1.50.
static QByteArray _shaderSource(const char* version, const char* src)
{
    QByteArray out;
    out.reserve((int)std::strlen(src) + 24);
    out += "#version ";
    out += version;
    out += " core\n";
    out += src;
    return out;
}

static QOpenGLShaderProgram* _buildProgram(const char* vs, const char* fs, const char* dbgName)
{
    // MGL_FORCE_GLSL150 lets the macOS code path (GLSL 1.50, OpenGL 3.2 core) be
    // exercised on any platform.
    static const bool force150 = (std::getenv("MGL_FORCE_GLSL150") != nullptr);
    const char* versions[2] = {force150 ? "150" : "330", force150 ? "330" : "150"};
    for (int attempt = 0; attempt < 2; attempt++)
    {
        QOpenGLShaderProgram* p = new QOpenGLShaderProgram();
        const QByteArray vsrc = _shaderSource(versions[attempt], vs);
        const QByteArray fsrc = _shaderSource(versions[attempt], fs);

        if (!p->addShaderFromSourceCode(QOpenGLShader::Vertex, vsrc))
        {
            _log(std::string("mgl: vertex shader error (") + dbgName + ", GLSL " + versions[attempt] + "): " +
                 p->log().toStdString());
            delete p;
            continue;
        }
        if (!p->addShaderFromSourceCode(QOpenGLShader::Fragment, fsrc))
        {
            _log(std::string("mgl: fragment shader error (") + dbgName + ", GLSL " + versions[attempt] + "): " +
                 p->log().toStdString());
            delete p;
            continue;
        }
        // The shaders declare plain "in" attributes; their locations are fixed here
        // (the vertex layout in SVertex and the ATTRIB_* constants depend on it).
        p->bindAttributeLocation("aPos", ATTRIB_POSITION);
        p->bindAttributeLocation("aNormal", ATTRIB_NORMAL);
        p->bindAttributeLocation("aColor", ATTRIB_COLOR);
        p->bindAttributeLocation("aTexCoord", ATTRIB_TEXCOORD);
        p->bindAttributeLocation("aPointSize", ATTRIB_POINTSIZE);
        if (!p->link())
        {
            _log(std::string("mgl: link error (") + dbgName + ", GLSL " + versions[attempt] + "): " +
                 p->log().toStdString());
            delete p;
            continue;
        }
        return p;
    }
    return nullptr;
}

void initialize()
{
    if (_initialized)
        return;
    if (QOpenGLContext::currentContext() == nullptr)
    {
        _log("mgl: initialize() called without a current OpenGL context");
        return;
    }

    _thePrograms.main = _buildProgram(shaders::vertexShaderSrc, shaders::mainFragmentShaderSrc, "main");
    _thePrograms.pick = _buildProgram(shaders::vertexShaderSrc, shaders::pickFragmentShaderSrc, "pick");
    _thePrograms.initialized = (_thePrograms.main != nullptr) && (_thePrograms.pick != nullptr);
    if (!_thePrograms.initialized)
    {
        _log("mgl: could not build the shader programs");
        return;
    }

    {
        const QSurfaceFormat fmt = QOpenGLContext::currentContext()->format();
        // 3.2 core is enough: the shaders fall back to GLSL 1.50 there (this is
        // what macOS gives when 3.3 is requested).
        const bool versionOk = (fmt.majorVersion() > 3) || ((fmt.majorVersion() == 3) && (fmt.minorVersion() >= 2));
        if ((fmt.profile() != QSurfaceFormat::CoreProfile) || !versionOk)
        {
            char buf[256];
            std::snprintf(buf, sizeof(buf),
                          "mgl: warning: got an OpenGL %d.%d %s context, the modern renderer expects 3.2 core or later",
                          fmt.majorVersion(), fmt.minorVersion(),
                          (fmt.profile() == QSurfaceFormat::CoreProfile) ? "core" : "compatibility");
            _log(buf);
        }
    }

    _theState.reset();
    _theState.lighting = true; // the application keeps lighting enabled by default
    _theClientArrays.reset();
    _clientAttribStack.clear();
    _clientAttribStack.reserve(32);
    _attribStack.clear();
    _attribStack.reserve(32);
    _appliedStateValid = false;

    _projectionStack.loadIdentity();
    _modelViewStack.loadIdentity();

    // Points get their size from the vertex shader (per-vertex gl_PointSize).
    ::glEnable(GL_PROGRAM_POINT_SIZE);

    // Default byte alignment for glReadPixels()/glTexImage2D()
    ::glPixelStorei(GL_PACK_ALIGNMENT, 1);

    _initialized = true;
}

void shutdown()
{
    // Releasing GL objects requires a current context. Without one, only the
    // C++ side is dropped: calling into the driver through a destroyed context
    // is what makes the application crash when it exits.
    const bool hasContext = (QOpenGLContext::currentContext() != nullptr);
    if (!hasContext)
    {
        // Nothing can be released safely without a context: only drop the
        // C++ side. Everything GL related is held through pointers, so no
        // destructor will run at process exit (DllMain detach).
        _theBatch.releaseGL(); // drops the wrappers without touching the driver
        _thePrograms.main = nullptr;
        _thePrograms.pick = nullptr;
        _thePrograms.initialized = false;
        _meshBufferVao = nullptr;
        pickDropResources();
        _initialized = false;
        return;
    }
    if (hasContext)
        _theBatch.flush();
    _theBatch.releaseGL();
    if (_thePrograms.main != nullptr)
    {
        delete _thePrograms.main;
        _thePrograms.main = nullptr;
    }
    if (_thePrograms.pick != nullptr)
    {
        delete _thePrograms.pick;
        _thePrograms.pick = nullptr;
    }
    _thePrograms.initialized = false;
    if (_meshBufferVao != nullptr)
    {
        if (_meshBufferVaoCreated)
            _meshBufferVao->destroy();
        delete _meshBufferVao;
        _meshBufferVao = nullptr;
    }
    _meshBufferVaoCreated = false;
    pickReleaseResources();
    _initialized = false;
}

bool isInitialized()
{
    return _initialized;
}

} // namespace mgl
#endif // NEW_OPENGL

