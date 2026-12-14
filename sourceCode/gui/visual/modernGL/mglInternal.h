// Modern OpenGL rendering back-end for CoppeliaSim (Qt 5.15)
//
// This header is INTERNAL to the modernGL module. It is never included by the
// legacy rendering code. The public, legacy-compatible API lives in
// mglCompat.h.
//
// The back-end is organised in five cooperating parts:
//
//   CGlMatrixStack  - replaces the fixed-function matrix stacks
//   SGlState        - a complete snapshot of the (small) set of render states
//                     that the application actually uses
//   CGlBatch        - accumulates vertices and flushes them into a streaming
//                     VBO, drawn with a shader program (this replaces
//                     glBegin/glEnd)
//   SGlPrograms     - the QOpenGLShaderProgram objects
//   pick*           - FBO based ID picking (replaces the GL_SELECT render mode)
//
// Everything is guarded by NEW_OPENGL so that the historical fixed-function
// code path remains available and untouched.

#pragma once

#ifdef NEW_OPENGL

#include <QtGlobal>
#include <QMatrix4x4>
#include <QVector3D>
#include <QVector4D>
#include <QOpenGLFunctions>
#include <QOpenGLContext>
#include <QOpenGLShaderProgram>
#include <QOpenGLBuffer>
#include <QOpenGLVertexArrayObject>
#include <QOpenGLFramebufferObject>

#include <vector>
#include <string>
#include <map>

// Enumerants that are not part of OpenGL 1.1 (and therefore not necessarily
// available through <GL/gl.h> on Windows).
#ifndef GL_PROGRAM_POINT_SIZE
#define GL_PROGRAM_POINT_SIZE 0x8642
#endif
#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif
#ifndef GL_CLAMP_TO_BORDER
#define GL_CLAMP_TO_BORDER 0x812D
#endif
#ifndef GL_DEPTH_COMPONENT24
#define GL_DEPTH_COMPONENT24 0x81A6
#endif
#ifndef GL_RGBA8
#define GL_RGBA8 0x8058
#endif
#ifndef GL_MIRRORED_REPEAT
#define GL_MIRRORED_REPEAT 0x8370
#endif
#ifndef GL_TEXTURE0
#define GL_TEXTURE0 0x84C0
#endif
#ifndef GL_ARRAY_BUFFER
#define GL_ARRAY_BUFFER 0x8892
#endif
#ifndef GL_ELEMENT_ARRAY_BUFFER
#define GL_ELEMENT_ARRAY_BUFFER 0x8893
#endif

// ---------------------------------------------------------------------------
// Limits
// ---------------------------------------------------------------------------
#define MGL_MAX_LIGHTS 8
#define MGL_MAX_CLIP_PLANES 6
#define MGL_MAX_VERTICES_PER_FLUSH 262144
#define MGL_MATRIX_STACK_SIZE 64
#define MGL_ATTRIB_STACK_SIZE 32
#define MGL_PICK_RENDERBUFFER_SIZE 512
#define MGL_PICK_READBACK_SIZE 256

namespace mgl
{

// ---------------------------------------------------------------------------
// Vertex layout used by the streaming batch. One float per component; the
// per-vertex point size replaces glPointSize() inside glBegin/glEnd blocks.
// ---------------------------------------------------------------------------
struct SVertex
{
    float px, py, pz;
    float nx, ny, nz;
    float cr, cg, cb, ca;
    float tu, tv;
    float ps;
};

// Attribute locations, kept in sync with the GLSL sources in mglShaders.h
enum
{
    ATTRIB_POSITION = 0,
    ATTRIB_NORMAL = 1,
    ATTRIB_COLOR = 2,
    ATTRIB_TEXCOORD = 3,
    ATTRIB_POINTSIZE = 4
};

// ---------------------------------------------------------------------------
// Fixed-function material state (glMaterial*)
// ---------------------------------------------------------------------------
struct SMaterial
{
    float ambientDiffuse[4];
    float specular[4];
    float emission[4];
    float shininess;

    SMaterial()
    {
        ambientDiffuse[0] = 0.2f;
        ambientDiffuse[1] = 0.2f;
        ambientDiffuse[2] = 0.2f;
        ambientDiffuse[3] = 1.0f;
        specular[0] = 0.0f;
        specular[1] = 0.0f;
        specular[2] = 0.0f;
        specular[3] = 1.0f;
        emission[0] = 0.0f;
        emission[1] = 0.0f;
        emission[2] = 0.0f;
        emission[3] = 1.0f;
        shininess = 0.0f;
    }
};

// ---------------------------------------------------------------------------
// Fixed-function light state (glLight*)
// ---------------------------------------------------------------------------
struct SLight
{
    bool enabled;
    float position[4];   // eye space; w == 0 -> directional light
    float spotDirection[3];
    float spotCutoffCos; // cos(cutoff), or -2 for "no cone"
    float spotExponent;
    float ambient[4];
    float diffuse[4];
    float specular[4];
    float attenuation[3]; // constant, linear, quadratic

    SLight()
    {
        enabled = false;
        position[0] = 0.0f;
        position[1] = 0.0f;
        position[2] = 1.0f;
        position[3] = 0.0f;
        spotDirection[0] = 0.0f;
        spotDirection[1] = 0.0f;
        spotDirection[2] = -1.0f;
        spotCutoffCos = -2.0f;
        spotExponent = 0.0f;
        ambient[0] = ambient[1] = ambient[2] = 0.0f;
        ambient[3] = 1.0f;
        diffuse[0] = diffuse[1] = diffuse[2] = 1.0f;
        diffuse[3] = 1.0f;
        specular[0] = specular[1] = specular[2] = 1.0f;
        specular[3] = 1.0f;
        attenuation[0] = 1.0f;
        attenuation[1] = 0.0f;
        attenuation[2] = 0.0f;
    }
};

// ---------------------------------------------------------------------------
// Complete render-state snapshot. This is what glPushAttrib/glPopAttrib
// push/pop and what the shader uniforms are derived from.
// ---------------------------------------------------------------------------
struct SGlState
{
    bool depthTest;
    bool depthMask;
    unsigned int depthFunc;
    bool blend;
    unsigned int blendSrc;
    unsigned int blendDst;
    bool cullFace;
    unsigned int cullFaceMode;
    unsigned int frontFace;
    unsigned int polygonMode;
    float lineWidth;
    float pointSize;
    bool lineStipple;
    int stippleFactor;
    unsigned short stipplePattern;
    bool lighting;
    bool twoSided;
    bool colorMaterial;
    unsigned int colorMaterialMode;
    float currentColor[4];
    bool normalize;
    bool scissorTest;
    int scissorBox[4];
    bool alphaTest;
    unsigned int alphaFunc;
    float alphaRef;
    bool fog;
    unsigned int fogMode;
    float fogColor[4];
    float fogStart;
    float fogEnd;
    float fogDensity;
    float lightModelAmbient[4];
    float depthRange[2];
    bool colorMask[4];
    bool texture2D;
    unsigned int textureName;
    unsigned int texEnvMode;
    int forcedTextureMode; // 0 = derive from texture2D/texEnvMode, 5 = bitmap text
    bool clipPlaneEnabled[MGL_MAX_CLIP_PLANES];
    float clipPlaneEquation[MGL_MAX_CLIP_PLANES][4]; // eye space
    bool polygonOffsetFill;
    bool polygonOffsetPoint;
    bool stencilTest;
    bool dither;
    bool pointSmooth;
    bool lineSmooth;
    int shadeModel;
    SMaterial material;
    SLight lights[MGL_MAX_LIGHTS];

    SGlState();
    void reset();
};

// ---------------------------------------------------------------------------
// Matrix stack (OpenGL semantics: column major, post multiplication)
// ---------------------------------------------------------------------------
class CGlMatrixStack
{
  public:
    CGlMatrixStack();

    void push();
    void pop();
    void loadIdentity();
    void load(const QMatrix4x4& m);
    void multiply(const QMatrix4x4& m);
    void translate(double x, double y, double z);
    void rotate(double angleDeg, double x, double y, double z);
    void scale(double x, double y, double z);

    QMatrix4x4& top();
    const QMatrix4x4& top() const;
    int depth() const;

  private:
    std::vector<QMatrix4x4> _stack;
};

// ---------------------------------------------------------------------------
// Client-side vertex arrays.
//
// A core profile has no client-side arrays, but parts of the application (the
// marker renderer in particular) still use the
// glVertexPointer()/glNormalPointer()/glColorPointer() + glDrawArrays() idiom.
// The state of those arrays is kept here, and the data is copied into the
// streaming vertex buffer when glDrawArrays() is issued.
// ---------------------------------------------------------------------------
struct SClientArrays
{
    bool vertexEnabled;
    int vertexSize;
    unsigned int vertexType;
    int vertexStride;
    const void* vertexPtr;

    bool normalEnabled;
    unsigned int normalType;
    int normalStride;
    const void* normalPtr;

    bool colorEnabled;
    int colorSize;
    unsigned int colorType;
    int colorStride;
    const void* colorPtr;

    bool texCoordEnabled;
    int texCoordSize;
    unsigned int texCoordType;
    int texCoordStride;
    const void* texCoordPtr;

    SClientArrays();
    void reset();
    bool anyEnabled() const;
};

// ---------------------------------------------------------------------------
// One draw command inside a batch flush: a contiguous range of vertices plus a
// complete snapshot of the state that was current when the block was closed.
// ---------------------------------------------------------------------------
struct SDrawCmd
{
    unsigned int mode;
    int first;
    int count;
    QMatrix4x4 projection;
    QMatrix4x4 modelView;
    SGlState state;
    int pickName;
};

// ---------------------------------------------------------------------------
// The vertex batch (replacement for glBegin/glEnd immediate mode)
// ---------------------------------------------------------------------------
class CGlBatch
{
  public:
    CGlBatch();

    void begin(unsigned int mode);
    void end();
    void flush();
    void releaseGL();

    void vertex(const double* p);
    void vertex(float x, float y, float z);
    void normal(const float* n);
    void normal(float x, float y, float z);
    void color(const float* c);
    void color(float r, float g, float b, float a);
    void texCoord(const float* t);
    void texCoord(float u, float v);
    void setPointSize(float s);
    void fillFromClientArrays(unsigned int mode, int first, int count);

    bool isInPrimitive() const;
    int pendingVertexCount() const;

  private:
    void _emitTriangle(const SVertex& a, const SVertex& b, const SVertex& c);
    void _pushCommand(unsigned int mode, int first, int count);

    unsigned int _mode;
    bool _inPrimitive;
    std::vector<SVertex> _primVerts; // vertices of the current glBegin/glEnd block
    std::vector<SVertex> _verts;     // all vertices of the current flush
    std::vector<SDrawCmd> _cmds;
    SVertex _cur;

    // Pointers on purpose: these wrappers are destroyed at process exit (static
    // destructor / DllMain detach), when the GL context no longer exists and
    // QOpenGLVertexArrayObject::destroy() would call into it. Owning them by
    // pointer lets releaseGL() control exactly when they are released.
    QOpenGLBuffer* _vbo;
    QOpenGLVertexArrayObject* _vao;
    bool _vboInitialized;
    int _vboCapacity; // in vertices
};

// ---------------------------------------------------------------------------
// Shader programs
// ---------------------------------------------------------------------------
struct SGlPrograms
{
    QOpenGLShaderProgram* main;
    QOpenGLShaderProgram* pick;
    bool initialized;

    SGlPrograms()
    {
        main = nullptr;
        pick = nullptr;
        initialized = false;
    }
};

} // namespace mgl

// ---------------------------------------------------------------------------
// Module-wide accessors (single GL context, single UI thread).
// ---------------------------------------------------------------------------
namespace mgl
{

SGlState& state();
CGlMatrixStack& projectionStack();
CGlMatrixStack& modelViewStack();
CGlBatch& batch();
SGlPrograms& programs();
unsigned int& matrixMode();
std::vector<SGlState>& attribStack();
SClientArrays& clientArrays();
std::vector<SClientArrays>& clientAttribStack();

void viewport(int x, int y, int w, int h);
const int* viewport();
void setViewportSize(int w, int h);
int viewportWidth();
int viewportHeight();

void flushIfNeeded();
void applyRenderStates();
void uploadUniforms(const SGlState& s, const QMatrix4x4& projection, const QMatrix4x4& modelView,
                    unsigned int primitiveMode);

QMatrix4x4 currentModelView();
QMatrix4x4 currentProjection();

// Transforms a 3D point through the current matrices into window coordinates.
// Returns false when the point is behind the eye (invalid raster position).
bool projectToWindow(const double pos[3], double window[3], double& clipW);

// App-side logging hook (defaults to printf)
void setLogFunction(void (*fn)(const char*));

} // namespace mgl

// ---------------------------------------------------------------------------
// Fonts (mglText.cpp)
// ---------------------------------------------------------------------------
namespace mgl
{

struct SGlyph
{
    float u0, v0, u1, v1; // texture coordinates in the glyph atlas
    int width, height;    // bitmap size in pixels
    int originX, originY; // bitmap origin (baseline offset)
    int advance;          // character advance

    SGlyph()
    {
        u0 = v0 = u1 = v1 = 0.0f;
        width = height = 0;
        originX = originY = 0;
        advance = 0;
    }
};

struct SBitmapFont
{
    bool valid;
    int fontHeight;
    int atlasWidth;
    int atlasHeight;
    unsigned int texture;
    SGlyph glyphs[256];

    SBitmapFont()
    {
        valid = false;
        fontHeight = 0;
        atlasWidth = 0;
        atlasHeight = 0;
        texture = 0;
    }
};

struct SOutlineGlyph
{
    std::vector<float> triangles; // xy pairs, in font units
    float advance;

    SOutlineGlyph()
    {
        advance = 0.0f;
    }
};

struct SOutlineFont
{
    bool valid;
    float height;
    float center;
    SOutlineGlyph glyphs[256];

    SOutlineFont()
    {
        valid = false;
        height = 1.0f;
        center = 0.0f;
    }
};

bool buildBitmapFont(const unsigned char* fontData, int fontHeight, SBitmapFont& font);
bool buildOutlineFont(const int* fontData, const float* fontVertices, SOutlineFont& font);
void destroyBitmapFont(SBitmapFont& font);
void destroyOutlineFont(SOutlineFont& font);

// Draws a string. `pos` is transformed exactly like glRasterPos3d() would
// transform it, the glyphs themselves are laid out in window pixels, exactly
// like a glBitmap() based display list does.
void drawBitmapText(const SBitmapFont& font, const double pos[3], const char* txt);

// Opaque rectangle the size of the string (emulates glBitmap() with the
// all-opaque background bitmap).
void drawBitmapTextBackground(const SBitmapFont& font, const double pos[3], const char* txt);

// Draws an outline-font string as regular (lit) triangles in the current
// model-view space, emulating glCallLists() of the outline font display lists.
void drawOutlineText(const SOutlineFont& font, const char* txt);

// Width of a string in pixels, using the glyph advances of the font.
int fontWidthOfString(const SBitmapFont& font, const char* txt);

} // namespace mgl

// ---------------------------------------------------------------------------
// ID picking (mglPicking.cpp) - replaces the GL_SELECT render mode
// ---------------------------------------------------------------------------
namespace mgl
{

void pickRegisterBuffer(int size, unsigned int* buffer);
void pickBegin();
int pickEnd();
int pickGetName();
void pickSetName(int name);
void pickInitNames();
void pickPushName(int name);
bool pickIsActive();
void pickReleaseResources();
// Drops the picking target without deleting it (no GL context available).
void pickDropResources();

} // namespace mgl

#endif // NEW_OPENGL
