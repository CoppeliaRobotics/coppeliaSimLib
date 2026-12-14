// Public, legacy-compatible front end of the modern OpenGL back-end.
//
// This header is only active when NEW_OPENGL is defined (see coppeliaSimLib.pri /
// CMakeLists.txt). It provides
//
//   * a hand written replacement of the OpenGL 1.x fixed-function entry points
//     that the application uses, implemented on top of shaders, VAOs and VBOs
//     (see mglInternal.h / mglCore.cpp),
//   * the corresponding pre-processor redirections, so that the existing
//     drawing code (ogl::drawBox(), _commonStart(), the hierarchy renderer,
//     ...) keeps compiling and running unchanged while being executed by a
//     modern, shader based renderer.
//
// Everything that cannot be emulated (GL_SELECT based picking, display lists,
// glRasterPos/glBitmap text, glTexEnvi, ...) is *not* redirected here; those
// call sites have explicit #ifdef NEW_OPENGL branches in the sources.
//
// The redirections can be disabled for a translation unit by defining
// MGL_NO_REDIRECTIONS before including this header.

#pragma once

#ifdef NEW_OPENGL

#include <QtGlobal>

// QOpenGLFunctions declares member functions that carry the very same names as
// the fixed-function API (glEnable(), glViewport(), glClear(), ...) which is
// redirected below. It therefore has to be included *before* the redirections
// are installed, otherwise its declarations would be rewritten as well.
#include <QOpenGLFunctions>

// ---------------------------------------------------------------------------
// API of the modern back-end
// ---------------------------------------------------------------------------
namespace mgl
{

// --- lifecycle -------------------------------------------------------------
void initialize();
void shutdown();
bool isInitialized();
void setLogFunction(void (*fn)(const char*));

// --- immediate mode replacement -------------------------------------------
void begin(unsigned int mode);
void end();
void vertex3i(int x, int y, int z);
void vertex3f(float x, float y, float z);
void vertex3d(double x, double y, double z);
void vertex3fv(const float* v);
void vertex2fv(const float* v);
void vertex3dv(const double* v);
void normal3f(float x, float y, float z);
void normal3fv(const float* v);
void normal3dv(const double* v);
void color3f(float r, float g, float b);
void color3d(double r, double g, double b);
void color3ub(unsigned char r, unsigned char g, unsigned char b);
void color4f(float r, float g, float b, float a);
void color4fv(const float* c);
void color4dv(const double* c);
void color4ubv(const unsigned char* c);
void texCoord2f(float u, float v);
void texCoord2d(double u, double v);
void texCoord2fv(const float* t);

// --- matrix stack ----------------------------------------------------------
void matrixMode(unsigned int mode);
void loadIdentity();
void pushMatrix();
void popMatrix();
void loadMatrixd(const double* m);
void multMatrixd(const double* m);
void multMatrixf(const float* m);
void translated(double x, double y, double z);
void translatef(float x, float y, float z);
void rotated(double angle, double x, double y, double z);
void rotatef(float angle, float x, float y, float z);
void scaled(double x, double y, double z);
void scalef(float x, float y, float z);
void ortho(double left, double right, double bottom, double top, double nearVal, double farVal);

// --- render state ----------------------------------------------------------
void enable(unsigned int cap);
void disable(unsigned int cap);
void enableClientState(unsigned int cap);
void disableClientState(unsigned int cap);
void pushAttrib(unsigned int mask);
void popAttrib();
void pushClientAttrib(unsigned int mask);
void popClientAttrib();
void viewport(int x, int y, int w, int h);
void scissor(int x, int y, int w, int h);
void polygonMode(unsigned int face, unsigned int mode);
void shadeModel(unsigned int mode);
void cullFace(unsigned int mode);
void frontFace(unsigned int mode);
void depthMask(unsigned char on);
void depthFunc(unsigned int func);
void depthRange(double nearVal, double farVal);
void blendFunc(unsigned int src, unsigned int dst);
void lineWidth(float w);
void pointSize(float s);
void lineStipple(int factor, unsigned short pattern);
void alphaFunc(unsigned int func, float ref);
void colorMaterial(unsigned int face, unsigned int mode);
void colorMask(unsigned char r, unsigned char g, unsigned char b, unsigned char a);
void polygonOffset(float factor, float units);
void hint(unsigned int target, unsigned int mode);

// --- material / lights / fog / clip planes ---------------------------------
void materialfv(unsigned int face, unsigned int pname, const float* params);
void materialf(unsigned int face, unsigned int pname, float param);
void materiali(unsigned int face, unsigned int pname, int param);
void lightfv(unsigned int light, unsigned int pname, const float* params);
void lightf(unsigned int light, unsigned int pname, float param);
void lightModeli(unsigned int pname, int param);
void lightModelfv(unsigned int pname, const float* params);
void fogf(unsigned int pname, float param);
void fogi(unsigned int pname, int param);
void fogfv(unsigned int pname, const float* params);
void clipPlane(unsigned int plane, const double* equation);

// --- textures --------------------------------------------------------------
void bindTexture(unsigned int target, unsigned int texture);
void texEnvi(unsigned int target, unsigned int pname, int param);
void texParameteri(unsigned int target, unsigned int pname, int param);
void texImage2D(unsigned int target, int level, int internalFormat, int width, int height, int border,
                unsigned int format, unsigned int type, const void* pixels);

// --- client-side vertex arrays (emulated) ----------------------------------
void vertexPointer(int size, unsigned int type, int stride, const void* pointer);
void normalPointer(unsigned int type, int stride, const void* pointer);
void colorPointer(int size, unsigned int type, int stride, const void* pointer);
void texCoordPointer(int size, unsigned int type, int stride, const void* pointer);
void drawArrays(unsigned int mode, int first, int count);

// --- selection / picking ---------------------------------------------------
void loadName(int name);
void pushName(int name);
void initNames();
int renderMode(unsigned int mode);
void selectBuffer(int size, unsigned int* buffer);

// --- queries ---------------------------------------------------------------
void getIntegerv(unsigned int pname, int* params);

// --- operations that have to observe the GPU (they flush the batch first) --
void clear(unsigned int mask);
void readPixels(int x, int y, int width, int height, unsigned int format, unsigned int type, void* pixels);
void finish();
void flushGL();

// --- misc helpers used by the new code ------------------------------------
unsigned int maxLights();
void flush();

// Draws a mesh that is already stored in GPU buffers. The arguments are raw
// OpenGL buffer names (0 = not present). Used by CGlBufferObjects.
void drawMeshBuffers(unsigned int mode, unsigned int posBufferId, unsigned int normalBufferId,
                     unsigned int texCoordBufferId, int count);

} // namespace mgl

// ---------------------------------------------------------------------------
// Pre-processor redirections
// ---------------------------------------------------------------------------
#ifndef MGL_NO_REDIRECTIONS

// --- immediate mode -------------------------------------------------------
#undef glBegin
#undef glEnd
#undef glVertex3i
#undef glVertex3f
#undef glVertex3d
#undef glVertex3fv
#undef glVertex3dv
#undef glVertex2fv
#undef glNormal3f
#undef glNormal3fv
#undef glNormal3dv
#undef glColor3f
#undef glColor3d
#undef glColor3ub
#undef glColor4f
#undef glColor4fv
#undef glColor4dv
#undef glColor4ubv
#undef glTexCoord2f
#undef glTexCoord2d
#undef glTexCoord2fv

#define glBegin(m)             mgl::begin(m)
#define glEnd()                mgl::end()
#define glVertex3i(x, y, z)    mgl::vertex3i((x), (y), (z))
#define glVertex3f(x, y, z)    mgl::vertex3f((x), (y), (z))
#define glVertex3d(x, y, z)    mgl::vertex3d((x), (y), (z))
#define glVertex3fv(v)         mgl::vertex3fv(v)
#define glVertex3dv(v)         mgl::vertex3dv(v)
#define glVertex2fv(v)         mgl::vertex2fv(v)
#define glNormal3f(x, y, z)    mgl::normal3f((x), (y), (z))
#define glNormal3fv(v)         mgl::normal3fv(v)
#define glNormal3dv(v)         mgl::normal3dv(v)
#define glColor3f(r, g, b)     mgl::color3f((r), (g), (b))
#define glColor3d(r, g, b)     mgl::color3d((r), (g), (b))
#define glColor3ub(r, g, b)    mgl::color3ub((r), (g), (b))
#define glColor4f(r, g, b, a)  mgl::color4f((r), (g), (b), (a))
#define glColor4fv(c)          mgl::color4fv(c)
#define glColor4dv(c)          mgl::color4dv(c)
#define glColor4ubv(c)         mgl::color4ubv(c)
#define glTexCoord2f(u, v)     mgl::texCoord2f((u), (v))
#define glTexCoord2d(u, v)     mgl::texCoord2d((u), (v))
#define glTexCoord2fv(t)       mgl::texCoord2fv(t)

// --- matrices -------------------------------------------------------------
#undef glMatrixMode
#undef glLoadIdentity
#undef glPushMatrix
#undef glPopMatrix
#undef glLoadMatrixd
#undef glMultMatrixd
#undef glMultMatrixf
#undef glTranslated
#undef glTranslatef
#undef glRotated
#undef glRotatef
#undef glScaled
#undef glScalef
#undef glOrtho

#define glMatrixMode(m)                 mgl::matrixMode(m)
#define glLoadIdentity()                mgl::loadIdentity()
#define glPushMatrix()                  mgl::pushMatrix()
#define glPopMatrix()                   mgl::popMatrix()
#define glLoadMatrixd(m)                mgl::loadMatrixd(m)
#define glMultMatrixd(m)                mgl::multMatrixd(m)
#define glMultMatrixf(m)                mgl::multMatrixf(m)
#define glTranslated(x, y, z)           mgl::translated((x), (y), (z))
#define glTranslatef(x, y, z)           mgl::translatef((x), (y), (z))
#define glRotated(a, x, y, z)           mgl::rotated((a), (x), (y), (z))
#define glRotatef(a, x, y, z)           mgl::rotatef((a), (x), (y), (z))
#define glScaled(x, y, z)               mgl::scaled((x), (y), (z))
#define glScalef(x, y, z)               mgl::scalef((x), (y), (z))
#define glOrtho(l, r, b, t, n, f)       mgl::ortho((l), (r), (b), (t), (n), (f))

// --- render state ---------------------------------------------------------
#undef glEnable
#undef glDisable
#undef glEnableClientState
#undef glDisableClientState
#undef glPushAttrib
#undef glPopAttrib
#undef glPushClientAttrib
#undef glPopClientAttrib
#undef glViewport
#undef glScissor
#undef glPolygonMode
#undef glShadeModel
#undef glCullFace
#undef glFrontFace
#undef glDepthMask
#undef glDepthFunc
#undef glDepthRange
#undef glBlendFunc
#undef glLineWidth
#undef glPointSize
#undef glLineStipple
#undef glAlphaFunc
#undef glColorMaterial
#undef glColorMask
#undef glPolygonOffset
#undef glHint

#define glEnable(c)                     mgl::enable(c)
#define glDisable(c)                    mgl::disable(c)
#define glEnableClientState(c)          mgl::enableClientState(c)
#define glDisableClientState(c)         mgl::disableClientState(c)
// Client-side vertex arrays do not exist in a core profile: the pointers are
// recorded and the data is copied into the streaming vertex buffer when
// glDrawArrays() is issued (see fillFromClientArrays()).
#undef glVertexPointer
#undef glNormalPointer
#undef glColorPointer
#undef glTexCoordPointer
#undef glDrawArrays
#define glVertexPointer(s, t, st, p)    mgl::vertexPointer((s), (t), (st), (p))
#define glNormalPointer(t, st, p)       mgl::normalPointer((t), (st), (p))
#define glColorPointer(s, t, st, p)     mgl::colorPointer((s), (t), (st), (p))
#define glTexCoordPointer(s, t, st, p)  mgl::texCoordPointer((s), (t), (st), (p))
#define glDrawArrays(m, f, c)           mgl::drawArrays((m), (f), (c))
#define glPushAttrib(m)                 mgl::pushAttrib(m)
#define glPopAttrib()                   mgl::popAttrib()
#define glPushClientAttrib(m)           mgl::pushClientAttrib(m)
#define glPopClientAttrib()             mgl::popClientAttrib()
#define glViewport(x, y, w, h)          mgl::viewport((x), (y), (w), (h))
#define glScissor(x, y, w, h)           mgl::scissor((x), (y), (w), (h))
#define glPolygonMode(f, m)             mgl::polygonMode((f), (m))
#define glShadeModel(m)                 mgl::shadeModel(m)
#define glCullFace(m)                   mgl::cullFace(m)
#define glFrontFace(m)                  mgl::frontFace(m)
#define glDepthMask(b)                  mgl::depthMask(b)
#define glDepthFunc(f)                  mgl::depthFunc(f)
#define glDepthRange(n, f)              mgl::depthRange((n), (f))
#define glBlendFunc(s, d)               mgl::blendFunc((s), (d))
#define glLineWidth(w)                  mgl::lineWidth(w)
#define glPointSize(s)                  mgl::pointSize(s)
#define glLineStipple(f, p)             mgl::lineStipple((f), (p))
#define glAlphaFunc(f, r)               mgl::alphaFunc((f), (r))
#define glColorMaterial(f, m)           mgl::colorMaterial((f), (m))
#define glColorMask(r, g, b, a)         mgl::colorMask((r), (g), (b), (a))
#define glPolygonOffset(f, u)           mgl::polygonOffset((f), (u))
#define glHint(t, m)                    mgl::hint((t), (m))

// --- material / lights / fog / clip planes --------------------------------
#undef glMaterialfv
#undef glMaterialf
#undef glMateriali
#undef glLightfv
#undef glLightf
#undef glLightModeli
#undef glLightModelfv
#undef glFogf
#undef glFogi
#undef glFogfv
#undef glClipPlane

#define glMaterialfv(f, p, v)           mgl::materialfv((f), (p), v)
#define glMaterialf(f, p, v)            mgl::materialf((f), (p), (v))
#define glMateriali(f, p, v)            mgl::materiali((f), (p), (v))
#define glLightfv(l, p, v)              mgl::lightfv((l), (p), v)
#define glLightf(l, p, v)               mgl::lightf((l), (p), (v))
#define glLightModeli(p, v)             mgl::lightModeli((p), (v))
#define glLightModelfv(p, v)            mgl::lightModelfv((p), v)
#define glFogf(p, v)                    mgl::fogf((p), (v))
#define glFogi(p, v)                    mgl::fogi((p), (v))
#define glFogfv(p, v)                   mgl::fogfv((p), v)
#define glClipPlane(p, v)               mgl::clipPlane((p), v)

// --- textures -------------------------------------------------------------
#undef glBindTexture
#undef glTexEnvi
#undef glTexParameteri
#undef glTexImage2D

#define glBindTexture(t, n)             mgl::bindTexture((t), (n))
#define glTexEnvi(t, p, v)              mgl::texEnvi((t), (p), (v))
#define glTexParameteri(t, p, v)        mgl::texParameteri((t), (p), (v))
#define glTexImage2D(t, l, if_, w, h, b, f, ty, px) \
                                        mgl::texImage2D((t), (l), (if_), (w), (h), (b), (f), (ty), (px))

// --- client-side vertex arrays (emulated) ----------------------------------
void vertexPointer(int size, unsigned int type, int stride, const void* pointer);
void normalPointer(unsigned int type, int stride, const void* pointer);
void colorPointer(int size, unsigned int type, int stride, const void* pointer);
void texCoordPointer(int size, unsigned int type, int stride, const void* pointer);
void drawArrays(unsigned int mode, int first, int count);

// --- selection / picking ---------------------------------------------------
#undef glLoadName
#undef glPushName
#undef glInitNames
#undef glRenderMode
#undef glSelectBuffer

#define glLoadName(n)                   mgl::loadName(n)
#define glPushName(n)                   mgl::pushName(n)
#define glInitNames()                   mgl::initNames()
#define glRenderMode(m)                 mgl::renderMode(m)
#define glSelectBuffer(s, b)            mgl::selectBuffer((s), (b))

// --- queries ---------------------------------------------------------------
#undef glGetIntegerv
#define glGetIntegerv(p, v)             mgl::getIntegerv((p), (v))

// --- GPU-observing operations: the batch is flushed first ------------------
#undef glClear
#undef glReadPixels
#undef glFinish
#undef glFlush

#define glClear(m)                      mgl::clear(m)
#define glReadPixels(x, y, w, h, f, t, p) \
                                        mgl::readPixels((x), (y), (w), (h), (f), (t), (p))
#define glFinish()                      mgl::finish()
#define glFlush()                       mgl::flushGL()

#endif // MGL_NO_REDIRECTIONS

#endif // NEW_OPENGL
