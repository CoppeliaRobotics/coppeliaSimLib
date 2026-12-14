// GLSL sources for the modern OpenGL back-end.
//
// Target: OpenGL 3.2 core (GLSL 1.50) and up. 3.2 is the lowest core profile
// macOS offers: requesting 3.3 there still returns a 3.2 core context, which
// does not accept "#version 330". The "#version" line is therefore prepended at
// run time (see _buildProgram() in mglCore.cpp) and the shaders avoid anything
// that needs 3.30 - the attribute locations are bound with
// QOpenGLShaderProgram::bindAttributeLocation() instead of layout qualifiers,
// and only "in"/"out", "uint"/bit operations and texture() are used, all of
// which are available in GLSL 1.50.
//
// The shaders contain no shadow mapping - only ambient/diffuse/specular
// lighting, fog, alpha test, clip planes and texture application, i.e. exactly
// the feature set the application used from the fixed-function pipeline.
//
// One single "uber" program is used for all 3D and 2D geometry. Feature
// switches are uniforms, so that the batch never has to re-compile programs
// when the legacy code toggles a render state.

#pragma once

#ifdef NEW_OPENGL

namespace mgl
{
namespace shaders
{

// ---------------------------------------------------------------------------
// Vertex shader, shared by the main program and the picking program.
// ---------------------------------------------------------------------------
static const char* vertexShaderSrc = R"GLSL(

in vec3  aPos;
in vec3  aNormal;
in vec4  aColor;
in vec2  aTexCoord;
in float aPointSize;

uniform mat4 uProjectionMatrix;
uniform mat4 uModelViewMatrix;
uniform mat3 uNormalMatrix;

out vec3 vEyePos;
out vec3 vNormal;
out vec4 vColor;
out vec2 vTexCoord;

void main()
{
    vec4 eye = uModelViewMatrix * vec4(aPos, 1.0);
    vEyePos      = eye.xyz;
    vNormal      = uNormalMatrix * aNormal;
    vColor       = aColor;
    vTexCoord    = aTexCoord;
    gl_PointSize = aPointSize;
    gl_Position  = uProjectionMatrix * eye;
}
)GLSL";

// ---------------------------------------------------------------------------
// Fragment shader of the main program.
//
// Texture modes (mirror of GL_TEXTURE_ENV_MODE):
//   0 = no texture
//   1 = GL_MODULATE
//   2 = GL_DECAL
//   3 = GL_ADD
//   4 = GL_BLEND
//   5 = bitmap-font text (alpha coverage, colour taken from the emission term)
//
// Alpha function encoding (normalised, see mglCore.cpp):
//   0=NEVER 1=LESS 2=EQUAL 3=LEQUAL 4=GREATER 5=NOTEQUAL 6=GEQUAL 7=ALWAYS
// ---------------------------------------------------------------------------
static const char* mainFragmentShaderSrc = R"GLSL(

in vec3 vEyePos;
in vec3 vNormal;
in vec4 vColor;
in vec2 vTexCoord;

// material ----------------------------------------------------------------
uniform int   uColorMaterialMode;          // 0=off, 1=A+D, 2=specular, 3=emission, 4=shininess
uniform vec4  uMaterialAmbientDiffuse;
uniform vec4  uMaterialSpecular;
uniform vec4  uMaterialEmission;
uniform float uMaterialShininess;

// lighting ----------------------------------------------------------------
uniform int   uLightingEnabled;
uniform int   uTwoSided;
uniform int   uLightCount;
uniform vec4  uLightPosition[8];       // eye space, w==0 -> directional
uniform vec4  uLightDiffuse[8];
uniform vec4  uLightSpecular[8];
uniform vec3  uLightSpotDirection[8];
uniform vec3  uLightSpotParams[8];     // x=cos(cutoff) (-2 = no cone), y=unused, z=exponent
uniform vec3  uLightAttenuation[8];    // constant, linear, quadratic
uniform vec4  uLightModelAmbient;

// fog ---------------------------------------------------------------------
uniform int   uFogEnabled;
uniform int   uFogMode;                // 0=linear, 1=exp, 2=exp2
uniform vec3  uFogColor;
uniform float uFogStart;
uniform float uFogEnd;
uniform float uFogDensity;

// texture -----------------------------------------------------------------
uniform int       uTextureMode;
uniform sampler2D uTexture;

// misc --------------------------------------------------------------------
uniform int   uAlphaTestEnabled;
uniform int   uAlphaFunc;
uniform float uAlphaRef;
uniform int   uLineStippleEnabled;
uniform int   uStipplePattern;
uniform int   uPrimitiveIsPoints;
uniform int   uPointSmooth;
uniform int   uClipPlaneCount;
uniform vec4  uClipPlanes[6];          // eye space

out vec4 fragColor;

bool alphaTestPasses(float a)
{
    if (a < uAlphaRef)  return (uAlphaFunc == 1 || uAlphaFunc == 3 || uAlphaFunc == 5 || uAlphaFunc == 7);
    if (a == uAlphaRef) return (uAlphaFunc == 2 || uAlphaFunc == 3 || uAlphaFunc == 6 || uAlphaFunc == 7);
    /* a > uAlphaRef */ return (uAlphaFunc == 4 || uAlphaFunc == 5 || uAlphaFunc == 6 || uAlphaFunc == 7);
}

void main()
{
    // ---- clip planes ----------------------------------------------------
    for (int i = 0; i < 6; i++)
    {
        if (i >= uClipPlaneCount)
            break;
        if (dot(uClipPlanes[i].xyz, vEyePos) + uClipPlanes[i].w < 0.0)
            discard;
    }

    // ---- round point sprites --------------------------------------------
    if (uPrimitiveIsPoints == 1 && uPointSmooth == 1)
    {
        vec2 pc = gl_PointCoord * 2.0 - 1.0;
        if (dot(pc, pc) > 1.0)
            discard;
    }

    // ---- line stipple ---------------------------------------------------
    // The fixed-function stipple is screen aligned; a pattern derived from the
    // fragment position reproduces it closely enough for dashed helpers.
    if (uLineStippleEnabled == 1)
    {
        int bit = int(mod(floor(gl_FragCoord.x + gl_FragCoord.y), 16.0));
        if (((uStipplePattern >> bit) & 1) == 0)
            discard;
    }

    // ---- material -------------------------------------------------------
    vec4  ambDiff   = uMaterialAmbientDiffuse;
    vec4  specCol   = uMaterialSpecular;
    vec4  emisCol   = uMaterialEmission;
    float shininess = uMaterialShininess;

    if (uColorMaterialMode == 1)      ambDiff   = vColor;
    else if (uColorMaterialMode == 2) specCol   = vColor;
    else if (uColorMaterialMode == 3) emisCol   = vColor;
    else if (uColorMaterialMode == 4) shininess = vColor.r * 128.0;

    // Bitmap-font text: coverage lives in the texture alpha, colour in the
    // emission term (this is what ogl::setTextColor() sets up).
    if (uTextureMode == 5)
    {
        if (texture(uTexture, vTexCoord).a < 0.5)
            discard;
        fragColor = emisCol;
        return;
    }

    vec4 baseColor;

    if (uLightingEnabled == 0)
    {
        baseColor = vColor;
    }
    else
    {
        vec3 N = normalize(vNormal);
        if (uTwoSided == 1 && !gl_FrontFacing)
            N = -N;
        vec3 V = normalize(-vEyePos);

        vec3 acc = emisCol.rgb + uLightModelAmbient.rgb * ambDiff.rgb;

        for (int i = 0; i < 8; i++)
        {
            if (i >= uLightCount)
                break;

            vec3  L;
            float attenuation = 1.0;

            if (uLightPosition[i].w == 0.0)
            {
                // Directional light: the eye-space position vector points from
                // the scene towards the light (OpenGL convention).
                L = normalize(uLightPosition[i].xyz);
            }
            else
            {
                vec3  toLight = uLightPosition[i].xyz - vEyePos;
                float d = length(toLight);
                L = (d > 0.0) ? (toLight / d) : vec3(0.0, 0.0, 1.0);
                attenuation = 1.0 / (uLightAttenuation[i].x +
                                     uLightAttenuation[i].y * d +
                                     uLightAttenuation[i].z * d * d);
            }

            float cosCut = uLightSpotParams[i].x;
            if (cosCut > -1.5)
            {
                float cr = dot(-L, normalize(uLightSpotDirection[i]));
                if (cr < cosCut)
                    attenuation = 0.0;
                else
                {
                    float e = uLightSpotParams[i].z;
                    if (e > 0.0)
                        attenuation *= pow(clamp(cr, 0.0, 1.0), e);
                }
            }

            float ndl = max(dot(N, L), 0.0);
            vec3  diffuse = uLightDiffuse[i].rgb * ambDiff.rgb * ndl;

            vec3 specular = vec3(0.0);
            if (ndl > 0.0 && specCol.rgb != vec3(0.0))
            {
                vec3  H = normalize(L + V);
                float s = pow(max(dot(N, H), 0.0), max(shininess, 1.0));
                specular = uLightSpecular[i].rgb * specCol.rgb * s;
            }

            acc += attenuation * (diffuse + specular);
        }

        baseColor = vec4(acc, ambDiff.a);
    }

    // ---- texture --------------------------------------------------------
    if (uTextureMode != 0)
    {
        vec4 t = texture(uTexture, vTexCoord);
        if (uTextureMode == 1)      baseColor *= t;                                   // GL_MODULATE
        else if (uTextureMode == 2) baseColor = vec4(mix(baseColor.rgb, t.rgb, t.a), baseColor.a); // GL_DECAL
        else if (uTextureMode == 3) baseColor.rgb += t.rgb;                           // GL_ADD
        else if (uTextureMode == 4) baseColor.rgb = mix(baseColor.rgb, t.rgb, t.a);    // GL_BLEND
    }

    // ---- alpha test -----------------------------------------------------
    if (uAlphaTestEnabled == 1 && !alphaTestPasses(baseColor.a))
        discard;

    // ---- fog ------------------------------------------------------------
    if (uFogEnabled == 1)
    {
        float d = abs(vEyePos.z);
        float f;
        if (uFogMode == 0)
            f = clamp((uFogEnd - d) / max(uFogEnd - uFogStart, 1e-6), 0.0, 1.0);
        else if (uFogMode == 1)
            f = exp(-max(uFogDensity, 0.0) * d);
        else
            f = exp(-pow(max(uFogDensity, 0.0) * d, 2.0));
        baseColor.rgb = mix(uFogColor, baseColor.rgb, f);
    }

    fragColor = baseColor;
}
)GLSL";

// ---------------------------------------------------------------------------
// Picking program. Writes the current pick name (the value set with
// glLoadName) into an RGBA8 target, encoded in 24 bits plus an "is written"
// flag in the alpha channel. This replaces the GL_SELECT render mode, which
// does not exist anymore in a core profile.
// ---------------------------------------------------------------------------
static const char* pickFragmentShaderSrc = R"GLSL(

uniform int uPickHasName;
// The pick name is passed as an int and converted here: Qt's shader wrapper
// only exposes the GLES2 uniform setters (glUniform1i), so a uint uniform is
// not reliably updated.
uniform int uPickName;

out vec4 fragColor;

void main()
{
    if (uPickHasName == 0)
        discard;
    uint v = uint(uPickName) & 0x00FFFFFFu;
    fragColor = vec4(float(v & 0xFFu) / 255.0,
                     float((v >> 8) & 0xFFu) / 255.0,
                     float((v >> 16) & 0xFFu) / 255.0,
                     1.0);
}
)GLSL";

} // namespace shaders
} // namespace mgl

#endif // NEW_OPENGL
