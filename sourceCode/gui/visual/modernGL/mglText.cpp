// Bitmap and outline font rendering.
//
// The original implementation built one display list per character with
// glBitmap() (bitmap fonts) respectively one display list per character with
// triangles (outline font) and drew strings with glCallLists(). Display lists
// do not exist in a core profile.
//
// Bitmap fonts: the embedded 1-bit font data is packed into a single texture
// atlas. Strings are then drawn as textured quads in *window* coordinates,
// reproducing exactly what glBitmap() used to do: the raster position is
// transformed by the current matrices, the glyphs are laid out in pixels and
// advance by their character width. Note that glBitmap() places a bitmap so
// that its *origin* (xorig,yorig) coincides with the raster position, i.e. the
// lower-left corner of the bitmap ends up at (rasterX - xorig, rasterY - yorig).
//
// Outline font: the character triangles are stored as vertex arrays and emitted
// into the regular vertex batch, with the same accumulating translation the
// original display lists performed.

#define MGL_NO_REDIRECTIONS
#include <modernGL/mglCompat.h>
#include <modernGL/mglInternal.h>

#include <QOpenGLContext>

#include <cmath>
#include <cstring>
#include <vector>

#ifdef NEW_OPENGL

namespace mgl
{

// ---------------------------------------------------------------------------
// Bitmap font
// ---------------------------------------------------------------------------
struct SGlyphSource
{
    int sizeX, sizeY;
    int originX, originY;
    int advance;
    int dataOffset;
    int bytesPerRow;
};

bool buildBitmapFont(const unsigned char* fontData, int fontHeight, SBitmapFont& font)
{
    destroyBitmapFont(font);
    if (fontData == nullptr)
        return false;

    SGlyphSource src[96];

    // --- first pass: parse the metrics -------------------------------------
    int p = 0;
    int maxW = 1;
    int maxH = 1;
    for (int letter = 32; letter < 32 + 96; letter++)
    {
        const int idx = letter - 32;
        src[idx].sizeX = fontData[p++];
        src[idx].sizeY = fontData[p++];
        src[idx].originX = (signed char)fontData[p++];
        src[idx].originY = (signed char)fontData[p++];
        src[idx].advance = fontData[p++];
        src[idx].bytesPerRow = ((src[idx].sizeX - 1) / 8) + 1;
        src[idx].dataOffset = p;
        p += src[idx].bytesPerRow * src[idx].sizeY;
        if (src[idx].sizeX > maxW)
            maxW = src[idx].sizeX;
        if (src[idx].sizeY > maxH)
            maxH = src[idx].sizeY;
    }

    // --- atlas layout -------------------------------------------------------
    const int cellW = maxW;
    const int cellH = maxH;
    const int cols = 16;
    const int rows = 6;
    const int atlasW = cols * cellW;
    const int atlasH = rows * cellH;

    std::vector<unsigned char> pixels((size_t)atlasW * atlasH * 4, 0);
    for (size_t i = 0; i < pixels.size(); i += 4)
    {
        pixels[i + 0] = 255;
        pixels[i + 1] = 255;
        pixels[i + 2] = 255;
        pixels[i + 3] = 0;
    }

    font.fontHeight = fontHeight;
    font.atlasWidth = atlasW;
    font.atlasHeight = atlasH;

    for (int letter = 32; letter < 32 + 96; letter++)
    {
        const int idx = letter - 32;
        const SGlyphSource& s = src[idx];
        const int cellX = (idx % cols) * cellW;
        const int cellY = (idx / cols) * cellH;

        SGlyph& g = font.glyphs[letter];
        g.width = s.sizeX;
        g.height = s.sizeY;
        g.originX = s.originX;
        g.originY = s.originY;
        g.advance = s.advance;

        if (s.sizeX > 0 && s.sizeY > 0)
        {
            // Copy the 1-bit rows. As in the original code every row is padded
            // to a 4 byte boundary; row 0 is the bottom row.
            for (int y = 0; y < s.sizeY; y++)
            {
                const int dstY = cellY + y;
                for (int x = 0; x < s.sizeX; x++)
                {
                    const int byteIndex = s.dataOffset + y * s.bytesPerRow + (x >> 3);
                    const unsigned char b = fontData[byteIndex];
                    const bool on = ((b >> (7 - (x & 7))) & 1) != 0;
                    if (!on)
                        continue;
                    const size_t ofs = ((size_t)dstY * atlasW + (cellX + x)) * 4;
                    pixels[ofs + 3] = 255;
                }
            }
            g.u0 = (float)cellX / (float)atlasW;
            g.v0 = (float)cellY / (float)atlasH;
            g.u1 = (float)(cellX + s.sizeX) / (float)atlasW;
            g.v1 = (float)(cellY + s.sizeY) / (float)atlasH;
        }
    }

    // --- texture ------------------------------------------------------------
    GLuint tex = 0;
    ::glGenTextures(1, &tex);
    if (tex == 0)
        return false;
    ::glBindTexture(GL_TEXTURE_2D, tex);
    ::glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    ::glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    ::glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    ::glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    ::glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    ::glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, atlasW, atlasH, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    ::glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    ::glBindTexture(GL_TEXTURE_2D, 0);

    font.texture = tex;
    font.valid = true;
    return true;
}

void destroyBitmapFont(SBitmapFont& font)
{
    if (font.texture != 0)
    {
        // At shutdown this is called without a current context: the GL object is
        // destroyed together with the context in that case.
        if (QOpenGLContext::currentContext() != nullptr)
        {
            GLuint t = font.texture;
            ::glDeleteTextures(1, &t);
        }
        font.texture = 0;
    }
    font.valid = false;
    font.fontHeight = 0;
    font.atlasWidth = 0;
    font.atlasHeight = 0;
}

// Sets up an orthographic projection that maps window pixels to the viewport.
static void _pushWindowProjection()
{
    CGlMatrixStack& ps = projectionStack();
    CGlMatrixStack& ms = modelViewStack();
    ps.push();
    ms.push();
    ps.loadIdentity();
    QMatrix4x4 o;
    o.ortho(0.0f, (float)viewportWidth(), 0.0f, (float)viewportHeight(), -1.0f, 1.0f);
    ps.multiply(o);
    ms.loadIdentity();
}

static void _popWindowProjection()
{
    modelViewStack().pop();
    projectionStack().pop();
}

void drawBitmapText(const SBitmapFont& font, const double pos[3], const char* txt)
{
    if (!font.valid || (font.texture == 0) || (txt == nullptr) || (*txt == 0))
        return;
    if ((viewportWidth() <= 0) || (viewportHeight() <= 0))
        return;

    double win[3];
    double clipW = 0.0;
    if (!projectToWindow(pos, win, clipW))
        return;

    const SGlState savedState = state();

    state().forcedTextureMode = 5;
    state().textureName = font.texture;
    state().texture2D = false;
    state().alphaTest = false;
    state().cullFace = false;

    // glBitmap() snapped the raster position to whole pixels as well.
    // projectToWindow() returns absolute window coordinates, the window
    // projection is relative to the current viewport.
    const int* vp = viewport();
    double x = std::floor(win[0] - vp[0] + 0.5);
    const double y = std::floor(win[1] - vp[1] + 0.5);
    const double z = 2.0 * win[2] - 1.0; // window depth -> clip depth

    _pushWindowProjection();

    CGlBatch& b = batch();
    b.begin(GL_QUADS);
    for (const char* c = txt; *c != 0; c++)
    {
        const SGlyph& g = font.glyphs[(unsigned char)*c];
        if ((g.width > 0) && (g.height > 0))
        {
            // glBitmap() positions a bitmap so that its *origin* coincides with
            // the raster position, i.e. its lower-left corner ends up at
            // (rasterX - xorig, rasterY - yorig).
            const double x0 = x - g.originX;
            const double y0 = y - g.originY;
            const double x1 = x0 + g.width;
            const double y1 = y0 + g.height;
            b.texCoord(g.u0, g.v0);
            b.vertex((float)x0, (float)y0, (float)z);
            b.texCoord(g.u1, g.v0);
            b.vertex((float)x1, (float)y0, (float)z);
            b.texCoord(g.u1, g.v1);
            b.vertex((float)x1, (float)y1, (float)z);
            b.texCoord(g.u0, g.v1);
            b.vertex((float)x0, (float)y1, (float)z);
        }
        x += g.advance;
    }
    b.end();

    _popWindowProjection();

    state() = savedState;
}

void drawBitmapTextBackground(const SBitmapFont& font, const double pos[3], const char* txt)
{
    if (!font.valid || (txt == nullptr) || (*txt == 0))
        return;
    if ((viewportWidth() <= 0) || (viewportHeight() <= 0))
        return;

    double win[3];
    double clipW = 0.0;
    if (!projectToWindow(pos, win, clipW))
        return;

    const float len = (float)fontWidthOfString(font, txt);
    if (len <= 0.0f)
        return;

    const SGlState savedState = state();
    // The background is opaque: use the current text colour (the emission term
    // that ogl::setTextColor() sets up) as a flat colour.
    state().lighting = false;
    state().forcedTextureMode = 0;
    state().texture2D = false;
    state().currentColor[0] = state().material.emission[0];
    state().currentColor[1] = state().material.emission[1];
    state().currentColor[2] = state().material.emission[2];
    state().currentColor[3] = 1.0f;
    state().cullFace = false;
    state().alphaTest = false;

    const int* vp = viewport();
    const double x0 = std::floor(win[0] - vp[0] + 0.5);
    const double y0 = std::floor(win[1] - vp[1] + 0.5) + font.fontHeight / 4.0;
    const double z = 2.0 * win[2] - 1.0;

    _pushWindowProjection();

    CGlBatch& b = batch();
    b.color(state().currentColor[0], state().currentColor[1], state().currentColor[2], 1.0f);
    b.begin(GL_QUADS);
    b.vertex((float)x0, (float)y0, (float)z);
    b.vertex((float)(x0 + len), (float)y0, (float)z);
    b.vertex((float)(x0 + len), (float)(y0 + font.fontHeight), (float)z);
    b.vertex((float)x0, (float)(y0 + font.fontHeight), (float)z);
    b.end();

    _popWindowProjection();

    state() = savedState;
}

int fontWidthOfString(const SBitmapFont& font, const char* txt)
{
    if (txt == nullptr)
        return 0;
    int w = 0;
    for (const char* c = txt; *c != 0; c++)
        w += font.glyphs[(unsigned char)*c].advance;
    return w;
}

// ---------------------------------------------------------------------------
// Outline font
// ---------------------------------------------------------------------------
bool buildOutlineFont(const int* fontData, const float* fontVertices, SOutlineFont& font)
{
    destroyOutlineFont(font);
    if ((fontData == nullptr) || (fontVertices == nullptr))
        return false;

    int p = 0;
    for (int letter = 32; letter < 32 + 96; letter++)
    {
        p++; // unused header entry, as in the original loader
        const int indCnt = fontData[p++];
        // Same advance the original loader computed for outlineFontSizes[]:
        // the 0.154 corresponds to the width of the "I", scaled by 0.6.
        font.glyphs[letter].advance = (float)((double)fontData[p++] / 1000.0 + 0.154 * 0.6);
        font.glyphs[letter].triangles.clear();
        font.glyphs[letter].triangles.reserve((size_t)indCnt * 6);
        for (int i = 0; i < indCnt * 3; i++)
        {
            const int index = fontData[p++];
            font.glyphs[letter].triangles.push_back(fontVertices[2 * index + 0]);
            font.glyphs[letter].triangles.push_back(fontVertices[2 * index + 1]);
        }
    }
    font.height = 1.0f;
    font.center = 0.275f;
    font.valid = true;
    return true;
}

void destroyOutlineFont(SOutlineFont& font)
{
    for (int i = 0; i < 256; i++)
    {
        font.glyphs[i].triangles.clear();
        font.glyphs[i].advance = 0.0f;
    }
    font.valid = false;
}

void drawOutlineText(const SOutlineFont& font, const char* txt)
{
    if (!font.valid || (txt == nullptr) || (*txt == 0))
        return;

    CGlBatch& b = batch();
    for (const char* c = txt; *c != 0; c++)
    {
        const SOutlineGlyph& g = font.glyphs[(unsigned char)*c];
        if (g.triangles.size() >= 6)
        {
            b.begin(GL_TRIANGLES);
            b.normal(0.0f, 0.0f, 1.0f);
            for (size_t i = 0; i + 1 < g.triangles.size(); i += 2)
                b.vertex(g.triangles[i], g.triangles[i + 1], 0.0f);
            b.end();
        }
        // The original display list performed a glTranslated() per character;
        // display lists concatenate, so the translation accumulates.
        modelViewStack().translate((double)g.advance, 0.0, 0.0);
    }
}

} // namespace mgl
#endif // NEW_OPENGL
