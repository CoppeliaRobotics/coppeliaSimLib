// Legacy-compatible front end of the modern OpenGL back-end.
//
// This file implements the OpenGL 1.x entry points that the application uses,
// on top of the shader based renderer in mglCore.cpp. All of them are pure CPU
// side state operations; the GPU is only touched when the vertex batch is
// flushed (see CGlBatch::flush).
//
// The pre-processor redirections themselves live in mglCompat.h.

#ifdef NEW_OPENGL

#define MGL_NO_REDIRECTIONS
#include <modernGL/mglCompat.h>
#include <modernGL/mglInternal.h>

#include <QMatrix4x4>
#include <QVector4D>

#include <cstring>
#include <cmath>

namespace mgl
{

// ===========================================================================
// Immediate mode
// ===========================================================================
void begin(unsigned int mode)
{
    batch().begin(mode);
}

void end()
{
    batch().end();
}

void vertex3i(int x, int y, int z)
{
    batch().vertex((float)x, (float)y, (float)z);
}

void vertex3f(float x, float y, float z)
{
    batch().vertex(x, y, z);
}

void vertex3d(double x, double y, double z)
{
    batch().vertex((float)x, (float)y, (float)z);
}

void vertex3fv(const float* v)
{
    batch().vertex(v[0], v[1], v[2]);
}

void vertex2fv(const float* v)
{
    batch().vertex(v[0], v[1], 0.0f);
}

void vertex3dv(const double* v)
{
    batch().vertex(v);
}

void normal3f(float x, float y, float z)
{
    batch().normal(x, y, z);
}

void normal3fv(const float* v)
{
    batch().normal(v);
}

void normal3dv(const double* v)
{
    batch().normal((float)v[0], (float)v[1], (float)v[2]);
}

void color3f(float r, float g, float b)
{
    state().currentColor[0] = r;
    state().currentColor[1] = g;
    state().currentColor[2] = b;
    batch().color(r, g, b, state().currentColor[3]);
}

void color3d(double r, double g, double b)
{
    color3f((float)r, (float)g, (float)b);
}

void color3ub(unsigned char r, unsigned char g, unsigned char b)
{
    color3f((float)r / 255.0f, (float)g / 255.0f, (float)b / 255.0f);
}

void color4f(float r, float g, float b, float a)
{
    state().currentColor[0] = r;
    state().currentColor[1] = g;
    state().currentColor[2] = b;
    state().currentColor[3] = a;
    batch().color(r, g, b, a);
}

void color4fv(const float* c)
{
    color4f(c[0], c[1], c[2], c[3]);
}

void color4dv(const double* c)
{
    color4f((float)c[0], (float)c[1], (float)c[2], (float)c[3]);
}

void color4ubv(const unsigned char* c)
{
    color4f((float)c[0] / 255.0f, (float)c[1] / 255.0f, (float)c[2] / 255.0f, (float)c[3] / 255.0f);
}

void texCoord2f(float u, float v)
{
    batch().texCoord(u, v);
}

void texCoord2d(double u, double v)
{
    batch().texCoord((float)u, (float)v);
}

void texCoord2fv(const float* t)
{
    batch().texCoord(t);
}

// ===========================================================================
// Matrix stack
// ===========================================================================
void matrixMode(unsigned int mode)
{
    // GL_MODELVIEW, GL_PROJECTION, GL_TEXTURE - the application only uses the
    // first two; GL_TEXTURE falls back to the model-view stack.
    if ((mode == 0x1700 /*GL_MODELVIEW*/) || (mode == 0x1701 /*GL_PROJECTION*/))
        matrixMode() = mode;
}

void loadIdentity()
{
    if (matrixMode() == 0x1701)
        projectionStack().loadIdentity();
    else
        modelViewStack().loadIdentity();
}

void pushMatrix()
{
    if (matrixMode() == 0x1701)
        projectionStack().push();
    else
        modelViewStack().push();
}

void popMatrix()
{
    if (matrixMode() == 0x1701)
        projectionStack().pop();
    else
        modelViewStack().pop();
}

// Builds a QMatrix4x4 from an OpenGL style (column-major) 16 element array.
//
// QMatrix4x4(const float*) expects *row-major* input, which is the opposite of
// what glLoadMatrixd()/glMultMatrixf() receive, so the values are written
// straight into QMatrix4x4::data(), which is column-major exactly like OpenGL.
static QMatrix4x4 _fromColumnMajor(const double* m)
{
    QMatrix4x4 res;
    float* d = res.data();
    for (int i = 0; i < 16; i++)
        d[i] = (float)m[i];
    return res;
}

static QMatrix4x4 _fromColumnMajor(const float* m)
{
    QMatrix4x4 res;
    float* d = res.data();
    for (int i = 0; i < 16; i++)
        d[i] = m[i];
    return res;
}

void loadMatrixd(const double* m)
{
    const QMatrix4x4 mm = _fromColumnMajor(m);
    if (matrixMode() == 0x1701)
        projectionStack().load(mm);
    else
        modelViewStack().load(mm);
}

void multMatrixd(const double* m)
{
    const QMatrix4x4 mm = _fromColumnMajor(m);
    if (matrixMode() == 0x1701)
        projectionStack().multiply(mm);
    else
        modelViewStack().multiply(mm);
}

void multMatrixf(const float* m)
{
    const QMatrix4x4 mm = _fromColumnMajor(m);
    if (matrixMode() == 0x1701)
        projectionStack().multiply(mm);
    else
        modelViewStack().multiply(mm);
}

void translated(double x, double y, double z)
{
    if (matrixMode() == 0x1701)
        projectionStack().translate(x, y, z);
    else
        modelViewStack().translate(x, y, z);
}

void translatef(float x, float y, float z)
{
    translated(x, y, z);
}

void rotated(double angle, double x, double y, double z)
{
    if (matrixMode() == 0x1701)
        projectionStack().rotate(angle, x, y, z);
    else
        modelViewStack().rotate(angle, x, y, z);
}

void rotatef(float angle, float x, float y, float z)
{
    rotated(angle, x, y, z);
}

void scaled(double x, double y, double z)
{
    if (matrixMode() == 0x1701)
        projectionStack().scale(x, y, z);
    else
        modelViewStack().scale(x, y, z);
}

void scalef(float x, float y, float z)
{
    scaled(x, y, z);
}

void ortho(double left, double right, double bottom, double top, double nearVal, double farVal)
{
    QMatrix4x4 o;
    o.ortho((float)left, (float)right, (float)bottom, (float)top, (float)nearVal, (float)farVal);
    if (matrixMode() == 0x1701)
        projectionStack().multiply(o);
    else
        modelViewStack().multiply(o);
}

// ===========================================================================
// Render state
// ===========================================================================
void enable(unsigned int cap)
{
    switch (cap)
    {
    case GL_DEPTH_TEST:            state().depthTest = true; return;
    case GL_BLEND:                 state().blend = true; return;
    case GL_CULL_FACE:             state().cullFace = true; return;
    case GL_SCISSOR_TEST:          state().scissorTest = true; return;
    case GL_ALPHA_TEST:            state().alphaTest = true; return;
    case GL_FOG:                   state().fog = true; return;
    case GL_LIGHTING:              state().lighting = true; return;
    case GL_COLOR_MATERIAL:        state().colorMaterial = true; return;
    case GL_TEXTURE_2D:            state().texture2D = true; return;
    case GL_LINE_STIPPLE:          state().lineStipple = true; return;
    case GL_STENCIL_TEST:          state().stencilTest = true; return;
    case GL_POINT_SMOOTH:          state().pointSmooth = true; return;
    case GL_LINE_SMOOTH:           state().lineSmooth = true; return;
    case GL_DITHER:                state().dither = true; return;
    case GL_POLYGON_OFFSET_FILL:   state().polygonOffsetFill = true; return;
    case GL_POLYGON_OFFSET_POINT:  state().polygonOffsetPoint = true; return;
    case GL_NORMALIZE:             state().normalize = true; return;
    default: break;
    }
    if ((cap >= GL_LIGHT0) && (cap < GL_LIGHT0 + MGL_MAX_LIGHTS))
    {
        state().lights[cap - GL_LIGHT0].enabled = true;
        return;
    }
    if ((cap >= GL_CLIP_PLANE0) && (cap < GL_CLIP_PLANE0 + MGL_MAX_CLIP_PLANES))
    {
        state().clipPlaneEnabled[cap - GL_CLIP_PLANE0] = true;
        return;
    }
    // Anything we do not model is a plain, immediate GL capability.
    ::glEnable(cap);
}

void disable(unsigned int cap)
{
    switch (cap)
    {
    case GL_DEPTH_TEST:            state().depthTest = false; return;
    case GL_BLEND:                 state().blend = false; return;
    case GL_CULL_FACE:             state().cullFace = false; return;
    case GL_SCISSOR_TEST:          state().scissorTest = false; return;
    case GL_ALPHA_TEST:            state().alphaTest = false; return;
    case GL_FOG:                   state().fog = false; return;
    case GL_LIGHTING:              state().lighting = false; return;
    case GL_COLOR_MATERIAL:        state().colorMaterial = false; return;
    case GL_TEXTURE_2D:            state().texture2D = false; return;
    case GL_LINE_STIPPLE:          state().lineStipple = false; return;
    case GL_STENCIL_TEST:          state().stencilTest = false; return;
    case GL_POINT_SMOOTH:          state().pointSmooth = false; return;
    case GL_LINE_SMOOTH:           state().lineSmooth = false; return;
    case GL_DITHER:                state().dither = false; return;
    case GL_POLYGON_OFFSET_FILL:   state().polygonOffsetFill = false; return;
    case GL_POLYGON_OFFSET_POINT:  state().polygonOffsetPoint = false; return;
    case GL_NORMALIZE:             state().normalize = false; return;
    default: break;
    }
    if ((cap >= GL_LIGHT0) && (cap < GL_LIGHT0 + MGL_MAX_LIGHTS))
    {
        state().lights[cap - GL_LIGHT0].enabled = false;
        return;
    }
    if ((cap >= GL_CLIP_PLANE0) && (cap < GL_CLIP_PLANE0 + MGL_MAX_CLIP_PLANES))
    {
        state().clipPlaneEnabled[cap - GL_CLIP_PLANE0] = false;
        return;
    }
    ::glDisable(cap);
}

// ---------------------------------------------------------------------------
// Client-side vertex arrays (emulated: the data is copied into the streaming
// vertex buffer when glDrawArrays() is issued, see fillFromClientArrays())
// ---------------------------------------------------------------------------
void enableClientState(unsigned int cap)
{
    SClientArrays& ca = clientArrays();
    if (cap == GL_VERTEX_ARRAY)
        ca.vertexEnabled = true;
    else if (cap == GL_NORMAL_ARRAY)
        ca.normalEnabled = true;
    else if (cap == GL_COLOR_ARRAY)
        ca.colorEnabled = true;
    else if (cap == GL_TEXTURE_COORD_ARRAY)
        ca.texCoordEnabled = true;
}

void disableClientState(unsigned int cap)
{
    SClientArrays& ca = clientArrays();
    if (cap == GL_VERTEX_ARRAY)
        ca.vertexEnabled = false;
    else if (cap == GL_NORMAL_ARRAY)
        ca.normalEnabled = false;
    else if (cap == GL_COLOR_ARRAY)
        ca.colorEnabled = false;
    else if (cap == GL_TEXTURE_COORD_ARRAY)
        ca.texCoordEnabled = false;
}

void vertexPointer(int size, unsigned int type, int stride, const void* pointer)
{
    SClientArrays& ca = clientArrays();
    ca.vertexSize = size;
    ca.vertexType = type;
    ca.vertexStride = stride;
    ca.vertexPtr = pointer;
}

void normalPointer(unsigned int type, int stride, const void* pointer)
{
    SClientArrays& ca = clientArrays();
    ca.normalType = type;
    ca.normalStride = stride;
    ca.normalPtr = pointer;
}

void colorPointer(int size, unsigned int type, int stride, const void* pointer)
{
    SClientArrays& ca = clientArrays();
    ca.colorSize = size;
    ca.colorType = type;
    ca.colorStride = stride;
    ca.colorPtr = pointer;
}

void texCoordPointer(int size, unsigned int type, int stride, const void* pointer)
{
    SClientArrays& ca = clientArrays();
    ca.texCoordSize = size;
    ca.texCoordType = type;
    ca.texCoordStride = stride;
    ca.texCoordPtr = pointer;
}

void drawArrays(unsigned int mode, int first, int count)
{
    const SClientArrays& ca = clientArrays();
    if (!ca.anyEnabled())
    {
        // Nothing to emulate: hand over to the driver (which draws from the
        // currently bound buffers).
        flushIfNeeded();
        ::glDrawArrays((GLenum)mode, first, count);
        return;
    }
    batch().fillFromClientArrays(mode, first, count);
}

void pushAttrib(unsigned int)
{
    if (attribStack().size() < MGL_ATTRIB_STACK_SIZE)
        attribStack().push_back(state());
}

void popAttrib()
{
    if (attribStack().size() != 0)
    {
        state() = attribStack().back();
        attribStack().pop_back();
    }
}

void pushClientAttrib(unsigned int)
{
    if (clientAttribStack().size() < MGL_ATTRIB_STACK_SIZE)
        clientAttribStack().push_back(clientArrays());
}

void popClientAttrib()
{
    if (clientAttribStack().size() != 0)
    {
        clientArrays() = clientAttribStack().back();
        clientAttribStack().pop_back();
    }
}

void scissor(int x, int y, int w, int h)
{
    state().scissorBox[0] = x;
    state().scissorBox[1] = y;
    state().scissorBox[2] = w;
    state().scissorBox[3] = h;
}

void polygonMode(unsigned int, unsigned int mode)
{
    state().polygonMode = mode;
}

void shadeModel(unsigned int mode)
{
    // GL_FLAT is not supported by the shader based renderer: all geometry is
    // smoothly shaded, which is what the application uses everywhere except for
    // a single call that has no visible effect.
    state().shadeModel = mode;
}

void cullFace(unsigned int mode)
{
    state().cullFaceMode = mode;
}

void frontFace(unsigned int mode)
{
    state().frontFace = mode;
}

void depthMask(unsigned char on)
{
    state().depthMask = (on != 0);
}

void depthFunc(unsigned int func)
{
    state().depthFunc = func;
}

void depthRange(double nearVal, double farVal)
{
    state().depthRange[0] = (float)nearVal;
    state().depthRange[1] = (float)farVal;
}

void blendFunc(unsigned int src, unsigned int dst)
{
    state().blendSrc = src;
    state().blendDst = dst;
}

void lineWidth(float w)
{
    state().lineWidth = w;
}

void pointSize(float s)
{
    state().pointSize = s;
    batch().setPointSize(s);
}

void lineStipple(int factor, unsigned short pattern)
{
    state().stippleFactor = factor;
    state().stipplePattern = pattern;
}

void alphaFunc(unsigned int func, float ref)
{
    state().alphaFunc = func;
    state().alphaRef = ref;
}

void colorMaterial(unsigned int, unsigned int mode)
{
    state().colorMaterialMode = mode;
}

void colorMask(unsigned char r, unsigned char g, unsigned char b, unsigned char a)
{
    state().colorMask[0] = (r != 0);
    state().colorMask[1] = (g != 0);
    state().colorMask[2] = (b != 0);
    state().colorMask[3] = (a != 0);
}

void polygonOffset(float factor, float units)
{
    ::glPolygonOffset(factor, units);
}

void hint(unsigned int, unsigned int)
{
    // Hints are driver quality settings; nothing to do.
}

// ===========================================================================
// Material, lights, fog, clip planes
// ===========================================================================
void materialfv(unsigned int, unsigned int pname, const float* params)
{
    switch (pname)
    {
    case GL_AMBIENT:
    case GL_DIFFUSE:
    case GL_AMBIENT_AND_DIFFUSE:
        state().material.ambientDiffuse[0] = params[0];
        state().material.ambientDiffuse[1] = params[1];
        state().material.ambientDiffuse[2] = params[2];
        state().material.ambientDiffuse[3] = params[3];
        break;
    case GL_SPECULAR:
        state().material.specular[0] = params[0];
        state().material.specular[1] = params[1];
        state().material.specular[2] = params[2];
        state().material.specular[3] = params[3];
        break;
    case GL_EMISSION:
        state().material.emission[0] = params[0];
        state().material.emission[1] = params[1];
        state().material.emission[2] = params[2];
        state().material.emission[3] = params[3];
        break;
    default:
        break;
    }
}

void materialf(unsigned int, unsigned int pname, float param)
{
    // The application only ever uses glMaterialf()/glMateriali() with
    // GL_SHININESS; other single valued material parameters do not exist.
    if (pname == GL_SHININESS)
        state().material.shininess = param;
}

void materiali(unsigned int face, unsigned int pname, int param)
{
    if (pname == GL_SHININESS)
        state().material.shininess = (float)param;
}

void lightfv(unsigned int light, unsigned int pname, const float* params)
{
    if ((light < GL_LIGHT0) || (light >= GL_LIGHT0 + MGL_MAX_LIGHTS))
        return;
    SLight& l = state().lights[light - GL_LIGHT0];
    switch (pname)
    {
    case GL_POSITION:
    {
        const QVector4D p(params[0], params[1], params[2], params[3]);
        const QVector4D e = modelViewStack().top() * p;
        l.position[0] = e.x();
        l.position[1] = e.y();
        l.position[2] = e.z();
        l.position[3] = e.w();
        break;
    }
    case GL_SPOT_DIRECTION:
    {
        const QVector3D d(params[0], params[1], params[2]);
        const QVector3D e = modelViewStack().top().mapVector(d);
        l.spotDirection[0] = e.x();
        l.spotDirection[1] = e.y();
        l.spotDirection[2] = e.z();
        break;
    }
    case GL_AMBIENT:
        std::memcpy(l.ambient, params, 4 * sizeof(float));
        break;
    case GL_DIFFUSE:
        std::memcpy(l.diffuse, params, 4 * sizeof(float));
        break;
    case GL_SPECULAR:
        std::memcpy(l.specular, params, 4 * sizeof(float));
        break;
    default:
        break;
    }
}

void lightf(unsigned int light, unsigned int pname, float param)
{
    if ((light < GL_LIGHT0) || (light >= GL_LIGHT0 + MGL_MAX_LIGHTS))
        return;
    SLight& l = state().lights[light - GL_LIGHT0];
    switch (pname)
    {
    case GL_SPOT_EXPONENT:
        l.spotExponent = param;
        break;
    case GL_SPOT_CUTOFF:
        // 180 degrees means "omnidirectional" - no cone at all.
        l.spotCutoffCos = (param >= 179.9f) ? -2.0f : (float)std::cos(param * 3.14159265358979323846 / 180.0);
        break;
    case GL_CONSTANT_ATTENUATION:
        l.attenuation[0] = param;
        break;
    case GL_LINEAR_ATTENUATION:
        l.attenuation[1] = param;
        break;
    case GL_QUADRATIC_ATTENUATION:
        l.attenuation[2] = param;
        break;
    default:
        break;
    }
}

void lightModeli(unsigned int pname, int param)
{
    if (pname == GL_LIGHT_MODEL_TWO_SIDE)
        state().twoSided = (param != 0);
}

void lightModelfv(unsigned int pname, const float* params)
{
    if (pname == GL_LIGHT_MODEL_AMBIENT)
        std::memcpy(state().lightModelAmbient, params, 4 * sizeof(float));
}

void fogf(unsigned int pname, float param)
{
    switch (pname)
    {
    case GL_FOG_START:   state().fogStart = param; break;
    case GL_FOG_END:     state().fogEnd = param; break;
    case GL_FOG_DENSITY: state().fogDensity = param; break;
    default: break;
    }
}

void fogi(unsigned int pname, int param)
{
    if (pname == GL_FOG_MODE)
        state().fogMode = (unsigned int)param;
}

void fogfv(unsigned int pname, const float* params)
{
    if (pname == GL_FOG_COLOR)
        std::memcpy(state().fogColor, params, 4 * sizeof(float));
}

void clipPlane(unsigned int plane, const double* equation)
{
    if ((plane < GL_CLIP_PLANE0) || (plane >= GL_CLIP_PLANE0 + MGL_MAX_CLIP_PLANES))
        return;
    const int idx = (int)(plane - GL_CLIP_PLANE0);

    // The equation is given in world coordinates and OpenGL stores it in eye
    // coordinates, i.e. transformed by the inverse transpose of the current
    // model-view matrix.
    const QMatrix4x4& mv = modelViewStack().top();
    bool ok = false;
    QMatrix4x4 inv = mv.inverted(&ok);
    if (!ok)
        inv = mv;
    const QVector4D e = inv.transposed() * QVector4D((float)equation[0], (float)equation[1], (float)equation[2],
                                                     (float)equation[3]);
    state().clipPlaneEquation[idx][0] = e.x();
    state().clipPlaneEquation[idx][1] = e.y();
    state().clipPlaneEquation[idx][2] = e.z();
    state().clipPlaneEquation[idx][3] = e.w();
}

// ===========================================================================
// Textures
// ===========================================================================
void bindTexture(unsigned int target, unsigned int texture)
{
    if (target == GL_TEXTURE_2D)
        state().textureName = texture;
    // Real binding is still required for glTexImage2D()/glTexParameteri(),
    // which the legacy code calls right after glBindTexture().
    ::glBindTexture(target, texture);
}

void texEnvi(unsigned int target, unsigned int pname, int param)
{
    if ((target == GL_TEXTURE_ENV) && (pname == GL_TEXTURE_ENV_MODE))
        state().texEnvMode = (unsigned int)param;
}

void texParameteri(unsigned int target, unsigned int pname, int param)
{
    if (param == GL_CLAMP) // removed in a core profile
        param = GL_CLAMP_TO_EDGE;
    ::glTexParameteri(target, pname, param);
}

void texImage2D(unsigned int target, int level, int internalFormat, int width, int height, int border,
                unsigned int format, unsigned int type, const void* pixels)
{
    int ifmt = internalFormat;
    if (ifmt == GL_RGBA)
        ifmt = GL_RGBA8;
    else if (ifmt == GL_RGB)
        ifmt = 0x8051; // GL_RGB8
    else if (ifmt == GL_LUMINANCE)
        ifmt = 0x8229; // GL_R8
    else if (ifmt == GL_LUMINANCE_ALPHA)
        ifmt = 0x8227; // GL_RG8
    ::glTexImage2D(target, level, ifmt, width, height, border, format, type, pixels);
}

// ===========================================================================
// Selection / picking
// ===========================================================================
void loadName(int name)
{
    pickSetName(name);
}

void pushName(int name)
{
    pickPushName(name);
}

void initNames()
{
    pickInitNames();
}

int renderMode(unsigned int mode)
{

    if (mode == GL_SELECT)
    {
        pickBegin();
        return 0;
    }
    return pickEnd();
}

void selectBuffer(int size, unsigned int* buffer)
{
    pickRegisterBuffer(size, buffer);
}

// ===========================================================================
// Queries
// ===========================================================================
void getIntegerv(unsigned int pname, int* params)
{
    if (params == nullptr)
        return;
    switch (pname)
    {
    case GL_VIEWPORT:
        params[0] = viewport()[0];
        params[1] = viewport()[1];
        params[2] = viewport()[2];
        params[3] = viewport()[3];
        return;
    case GL_MAX_LIGHTS:
        params[0] = MGL_MAX_LIGHTS;
        return;
    case GL_MATRIX_MODE:
        params[0] = (int)matrixMode();
        return;
    case GL_SCISSOR_BOX:
        for (int i = 0; i < 4; i++)
            params[i] = state().scissorBox[i];
        return;
    default:
        break;
    }
    ::glGetIntegerv(pname, params);
}

// ---------------------------------------------------------------------------
// Helpers that have to observe the GPU -> they flush the pending batch first
// ---------------------------------------------------------------------------
void clear(unsigned int mask)
{
    // A glClear() is affected by the scissor test, the colour mask and the
    // depth mask. Those are only *recorded* until the next flush, so the
    // pending state has to be pushed to the GPU before clearing - otherwise a
    // clear that the application restricted to a sub-view (or to the 3D view
    // of a page with several views) would wipe the whole window, and the
    // hierarchy/other views would flash black.
    flushIfNeeded();
    applyRenderStates();
    ::glClear(mask);
}

void readPixels(int x, int y, int width, int height, unsigned int format, unsigned int type, void* pixels)
{
    flushIfNeeded();
    ::glReadPixels(x, y, width, height, format, type, pixels);
}

void finish()
{
    flushIfNeeded();
    ::glFinish();
}

void flushGL()
{
    flushIfNeeded();
    ::glFlush();
}

} // namespace mgl
#endif // NEW_OPENGL
