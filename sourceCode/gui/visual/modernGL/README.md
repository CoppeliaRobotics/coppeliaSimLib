# Modern OpenGL back-end for CoppeliaSim (Qt 5.15)

This folder contains a **shader based replacement of the OpenGL 1.x
fixed-function renderer** that CoppeliaSim (`coppeliaSimLib`) used since the
V-REP days.

Rationale: the whole GUI rendering (scene objects, hierarchy, browser, dialogs,
custom user interfaces, 2D overlays, text, picking) is written against
OpenGL 1.x: `glBegin`/`glEnd`, the fixed-function matrix stack,
`glMaterial*`/`glLight*`, display lists for fonts, `GL_SELECT` for picking.
None of that exists in an OpenGL **core profile**, which is the only flavour of
OpenGL that Qt 6 offers. This back-end makes the same code run on a
**GLSL 3.30 / OpenGL 3.3 core** renderer today, while keeping Qt 5.15 and
keeping the old code path intact and selectable.

---

## 1. How to switch

The **old fixed-function renderer is the default**. The modern renderer is
opt-in:

| Build system | Enable the modern renderer (opt-in) | Default build |
| --- | --- | --- |
| qmake (`coppeliaSimLib.pri`) | `qmake coppeliaSimLibPro.pro CONFIG+=NEW_OPENGL` | nothing to do - old renderer |
| CMake | `cmake -DNEW_OPENGL=ON ...` | nothing to do - old renderer |

(If a CMake build directory already exists, the cached `NEW_OPENGL` value wins:
pass `-DNEW_OPENGL=OFF` or delete the cache once.)
`NEW_OPENGL` implies `USES_QGLWIDGET=0`, because `QGLWidget` cannot provide a
core profile context. The widget asks for OpenGL 3.3 core in
`COpenglWidget::COpenglWidget()` (`sourceCode/gui/dialogs/other/qsim_openglwidget.cpp`).

Everything new is guarded by `#ifdef NEW_OPENGL`, and every rewritten function
keeps its original implementation in the `#else`/`#endif` branch, so both
renderers stay compilable and easy to compare.

---

## 2. Files

| File | Contents |
| --- | --- |
| `mglCompat.h` | Public API of the back-end + the pre-processor redirections that map the OpenGL 1.x entry points used by the application onto it. |
| `mglInternal.h` | Internal data types: `SVertex`, `SMaterial`, `SLight`, `SGlState`, `CGlMatrixStack`, `CGlBatch`, font structures, picking API. |
| `mglShaders.h` | The GLSL 3.30 sources (one "uber" program for lit/textured/unlit geometry, one program for the picking pass). |
| `mglCore.cpp` | Engine: initialisation, matrix stacks, vertex batching, uniform upload, render-state cache, mesh drawing from VBOs. |
| `mglState.cpp` | The legacy-compatible entry points (`glEnable`, `glBegin`, `glMaterialfv`, `glOrtho`, `glReadPixels`, ...). Pure CPU state, GPU work is deferred to the batch. |
| `mglText.cpp` | Bitmap fonts packed into a glyph atlas, outline font stored as vertex arrays, text drawn as quads/triangles. |
| `mglPicking.cpp` | FBO based ID picking, replaces `GL_SELECT`. Emits a selection buffer with exactly the `GL_SELECT` layout. |

---

## 3. How it works

### 3.1 Immediate mode becomes a batched, state-snapshotting command list

`glBegin(GL_QUADS)` … `glEnd()` does **not** touch the GPU.  Vertices are
accumulated in a `std::vector<SVertex>` (position, normal, colour, texture
coordinate, point size).  At `glEnd()` the primitive is assembled (quads and
polygons are triangulated) and one `SDrawCmd` is appended that carries

* the primitive mode and the vertex range,
* a **copy of the complete render state** at that moment,
* the projection and model-view matrices,
* the current pick name.

Later, `CGlBatch::flush()` uploads all vertices into one streaming VBO and
issues one `glDrawArrays` per command, with the uniforms taken from that
command's snapshot.  Consequences:

* ordering of the original draw calls is preserved exactly,
* `glPushAttrib`/`glPopAttrib`, material/light/fog changes and matrix changes
  never need a flush, they are simply captured per command,
* adjacent commands with identical state are merged, so a scene with a few
  thousand objects turns into a few hundred/thousand draw calls instead of
  millions of immediate-mode calls.

Anything that has to *observe* the GPU (`glClear`, `glReadPixels`, `glFinish`,
`glViewport`, FBO/context switches, picking) flushes the queue first, which is
what keeps the original call order intact in those cases too.

### 3.2 Fixed-function matrices become `QMatrix4x4` stacks

`glMatrixMode`/`glLoadIdentity`/`glPushMatrix`/`glPopMatrix`/`glLoadMatrixd`/
`glMultMatrixd`/`glTranslate*`/`glRotate*`/`glScale*`/`glOrtho` operate on two
`CGlMatrixStack` instances (`GL_MODELVIEW`, `GL_PROJECTION`).  The
model-view/projection pair is uploaded per draw command, and the normal matrix
is derived with `QMatrix4x4::normalMatrix()`.

### 3.3 Fixed-function lighting/material/fog/clip planes become uniforms

`glMaterial*`, `glLight*`, `glLightModel*`, `glFog*`, `glClipPlane` and
`glEnable(GL_LIGHTING)` only update `SGlState`, which is uploaded as uniforms.
The fragment shader implements

* ambient + diffuse + specular (Blinn-Phong) lighting, up to 8 lights,
* directional / omnidirectional / spot lights with attenuation and spot cutoff,
* two-sided lighting (`GL_LIGHT_MODEL_TWO_SIDE`),
* `GL_COLOR_MATERIAL` (ambient+diffuse, specular, emission, shininess),
* emissive materials (this is what makes text and overlays glow),
* fog: linear / exp / exp2,
* alpha test (`GL_ALPHA_TEST` + `glAlphaFunc`), which no longer exists in core,
* up to 6 user clip planes (evaluated in the fragment shader, since
  `glClipPlane` also does not exist in a core profile),
* texture environment modes `GL_MODULATE`, `GL_DECAL`, `GL_ADD`, `GL_BLEND`.

**No shadows are used** - as requested.

`glLineStipple` is emulated in the fragment shader from the fragment position
(screen-aligned dashes, which is how it looked before).  `glLineSmooth`,
`glPointSmooth` and `glHint` are mapped to the nearest modern equivalent
(round point sprites, no-op hints).

### 3.4 Fonts: display lists become a texture atlas / vertex arrays

* Bitmap fonts (`embeddedFonts.h`, 1 bit per pixel) are packed into one RGBA
  texture atlas per font (`mgl::buildBitmapFont()`).
* `ogl::drawText()`, `ogl::drawBitmapTextIntoScene()`, `ogl::drawRichText()`,
  ... draw textured quads in **window coordinates**, reproducing what
  `glRasterPos*` + `glBitmap` display lists did: the raster position is
  transformed by the current matrices, the glyphs are then laid out in pixels
  and advance by their character width.  Character widths, font height and
  interline are unchanged, so all the existing layout code keeps working.
* The outline font (Banner objects) is stored as vertex arrays and drawn as
  regular lit triangles, with the same accumulating per-character translation
  the display lists performed.

### 3.5 Picking: `GL_SELECT` becomes an FBO ID pass

`glRenderMode(GL_SELECT)`, `glSelectBuffer`, `glInitNames`, `glPushName` and
`glLoadName` are reimplemented:

* `glLoadName(n)` sets the current pick name,
* the scene is rendered into a 256×256 RGBA8 + depth FBO where the fragment
  shader writes the pick name (24 bit) plus a "written" flag in the alpha
  channel,
* the read-back is collapsed into one entry per name and converted into a
  selection buffer with **exactly the `GL_SELECT` layout**
  (`{nameCount, zmin, zmax, name}` per hit, nearest first).

Because the buffer layout is identical, `CCamera::getSingleHit()`,
`getSeveralHits()` and `handleHits()` keep working **unmodified**, including the
`glLoadName(-1)` "not pickable" convention.

The pick matrix (`ogl::pickMatrixSpecial()`) is still applied to the projection,
so the picked region maps onto the whole pick FBO.

---

## 4. What was changed outside this folder

Only files inside `coppeliaSimLib` were touched.

| File | Change |
| --- | --- |
| `gui/visual/oGL.h` | includes `modernGL/mglCompat.h` when `NEW_OPENGL` |
| `gui/visual/oGL.cpp` | fonts/outline text use the atlas/vertex arrays; the display-list code is kept in the `#else` branches |
| `gui/rendering/rendering.cpp` | `mgl::initialize()` / `mgl::shutdown()`, log hook |
| `gui/visual/glBufferObjects.cpp` | per-mesh VBOs are drawn through a VAO (`mgl::drawMeshBuffers`) instead of client-side vertex arrays |
| `gui/dialogs/other/qsim_openglwidget.cpp` | requests an OpenGL 3.3 core context |
| `gui/sceneObjects/visionSensorObjectRelated/frameBufferObject.cpp` | flushes pending geometry before switching render targets |
| `gui/sceneObjects/visionSensorObjectRelated/offscreenGlContext.cpp` | flushes before/after context switches |
| `gui/menusAndSimilar/mainWindow.cpp` | does not include `<GL/glx.h>` when `NEW_OPENGL` is set (it would be seen by the redirections) |
| `coppeliaSimLib.pri`, `CMakeLists.txt` | new sources, `NEW_OPENGL` switch |

Everything else (all the object renderers, the hierarchy, the browser, the
dialogs, band/button drawing, edit modes, vision sensors, graphs, ...) is
**unchanged** and now runs on the shader based renderer through the
redirections in `mglCompat.h`.

`modernGL/*.cpp` are compiled as empty translation units when `NEW_OPENGL` is
not defined, so the file lists do not need to change between the two modes.

---

## 5. Known limitations / next steps

* **Stereo (`glDrawBuffer(GL_BACK_LEFT/RIGHT)`)** is left as-is; a
  `QOpenGLWidget` renders into an FBO, so stereo output needs a dedicated
  single-pass (side-by-side / interleaved) implementation.
* **`glShadeModel(GL_FLAT)`** is accepted but everything is smoothly shaded.
* **Wide lines**: an OpenGL core profile only guarantees a line width of 1.0.
  `glLineWidth()` values > 1 are accepted but may be ignored by the driver
  (the application uses them only for 1-2 pixel borders). Rendering thick lines
  through a geometry shader or as triangle strips would be the next step.
* **Line stipple** is screen-space based (a diagonal pattern for diagonal
  lines); the previous implementation was exact screen-space stippling.
* **Picking resolution** is 256×256 for the picked region
  (`MGL_PICK_READBACK_SIZE` in `mglInternal.h`). Increase it if very thin
  geometry has to be picked reliably over a large shift-selection rectangle.
* **Per-mesh VBOs** are reused, but vertices are still expanded from shared to
  individual vertices by `CGlBufferObjects` (unchanged behaviour). Drawing
  indexed triangles with `glDrawElements` would be the next performance step.
* The redirections in `mglCompat.h` are a migration tool. Once all drawing code
  has been rewritten against the explicit `mgl::` API (or the renderer is
  replaced by e.g. Qt Quick 3D / a render-graph), the macros can be dropped one
  by one.

---

## 6. Bugs found while validating against the old renderer

The back-end was built with the qmake project
(`coppeliaSimPlus/coppeliaSimLibPro.pro`) and compared screenshot by screenshot
against the library built **before** the change
(`releaseItems/.../pro/coppeliaSim.dll`), rendering the same scenes with an
identical camera/window state. Three real defects were found and fixed:

1. **Transposed matrices.** `QMatrix4x4(const float*)` expects its 16 values in
   *row-major* order, while `glLoadMatrixd()`/`glMultMatrixf()` supply
   *column-major* OpenGL order. The camera and projection matrices were
   therefore transposed, which made the whole 3D view render as garbage. The
   values are now written straight into `QMatrix4x4::data()` (column-major),
   see `_fromColumnMajor()` in `mglState.cpp`.

2. **Mirrored bitmap-font glyphs.** `glBitmap()` positions a bitmap so that its
   *origin* `(xorig,yorig)` lands on the raster position, i.e. its lower-left
   corner ends up at `(rasterX - xorig, rasterY - yorig)`. The quads used
   `+ xorig`, which shifted every glyph by `2*xorig` (most glyphs have
   `xorig = -1`) and moved glyphs such as `_` vertically, so long strings were
   squeezed and some characters appeared to be missing.

3. **Picking was clipped away.** The 3D view enables `GL_SCISSOR_TEST` with a
   rectangle given in window coordinates before rendering the camera
   (`displayView()`), and that scissor was still active while the picking pass
   rendered into its 256×256 target — i.e. the whole pick target was outside the
   scissor rectangle, so nothing was ever picked. The scissor test is now
   ignored while a picking pass is active (`_applyGLState()` in `mglCore.cpp`),
   and `pickBegin()` additionally resets colour mask / depth mask / depth range /
   stencil state for the off-screen target.

4. **Draw commands were merged although the state differed.** The batching
   compares the state of two adjacent `glBegin`/`glEnd` blocks to merge them
   into one draw call. That comparison only covered *some* fields and ignored
   the scissor rectangle, the cull mode / front face, the depth test and mask,
   the colour mask and the depth range. Two blocks that only differed in e.g.
   the scissor box were therefore drawn with the *first* block's scissor, which
   clipped the information box at the top of the view (only "Selected objects:"
   was visible, the value and the whole status text were cut away) and made the
   scene hierarchy flicker when a scissor was left over from another draw.
   `_sameDrawContext()` now compares every field that is applied to the GPU.

5. **Client-side vertex arrays were not implemented.** `glEnableClientState()`,
   `glVertexPointer()`, `glNormalPointer()`, `glColorPointer()` and
   `glTexCoordPointer()` had been replaced by no-ops, so the marker renderer
   (`marker.cpp`, which draws all markers with client arrays + glDrawArrays)
   produced no geometry at all. The array state is now recorded and the data is
   copied into the streaming vertex buffer when `glDrawArrays()` is issued
   (`CGlBatch::fillFromClientArrays()`); `glPushClientAttrib()`/`glPopClientAttrib()`
   save and restore it.

6. **The picking pass always wrote ID 0.** The pick name was passed as a
   `uint` uniform; `QOpenGLShaderProgram` only exposes the GLES2 uniform setters
   (`glUniform1i`), so `glUniform1ui` never reached the shader and every picked
   pixel decoded to name -1 ("nothing"). The uniform is now an `int`
   (`uint(uPickName)` in the shader). Meshes drawn from VBOs also use the
   picking program now instead of the shaded one.

7. **`GL_COLOR_MATERIAL` was ignored.** The mode was tested against `0x1201`,
   which is `GL_DIFFUSE`; `GL_AMBIENT_AND_DIFFUSE` is `0x1602`. Every
   `glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE)` therefore fell
   through and the colour material stayed disabled, so all markers that take
   their colour from the current colour (`glColor4ubv`, i.e. spheres, cubes,
   cylinders, discs, squares, ...) were drawn with the black/grey material that
   happened to be current instead of their own colour. Markers that pass a
   colour *array* were unaffected, which is why only some marker types were
   black. The mapping now also accepts `GL_AMBIENT`/`GL_DIFFUSE`.

8. **`glClear()` used a stale scissor rectangle.** `glEnable(GL_SCISSOR_TEST)`
   and `glScissor()` are only *recorded* by this back-end and applied at the
   next flush, so a `glClear()` that followed them still saw the scissor of some
   earlier draw call. Every clear that the application restricts to a
   sub-rectangle - the hierarchy background (drawn whenever the hierarchy is
   refreshed, e.g. on a mouse click), the dark page background of an empty page,
   the white sub-view of a page with several views, the per-view clear in
   `displayView()`, the background/depth clear of a camera view - therefore wiped
   a larger area than intended, typically the whole window. That is what made
   the scene hierarchy flash black on a click and what broke pages with several
   views. `mgl::clear()` now applies the pending state (`applyRenderStates()`)
   before calling `glClear()`.

9. **All hand-written GL enumeration values were audited** against `gl.h` after
   bug 7; the remaining ones (primitive modes, compare functions, fog modes,
   texture env modes, matrix modes, polygon modes, face culling, texture
   formats) are correct.

10. **Crash on exit: GL objects were released without a current context.**
    Windows Error Reporting shows the exit crash as `STATUS_HEAP_CORRUPTION`
    (`0xC0000374`) raised from ntdll's heap validation, i.e. the heap is damaged
    somewhere earlier and the check that runs while the process terminates is
    what trips. One concrete cause was in this back-end:
    `deinitGl_ifNeeded()` - and therefore `mgl::shutdown()` - runs *after*
    `QCoreApplication::exec()` has returned, so no GL context is current any
    more. Destroying the two `QOpenGLShaderProgram`, the streaming
    `QOpenGLBuffer`/`QOpenGLVertexArrayObject`, the mesh VAO and the picking
    FBO there calls `glDeleteProgram`/`glDeleteBuffers`/`glDeleteVertexArrays`/
    `glDeleteFramebuffers` through function pointers that belong to a destroyed
    context. Now:
      * `deinitGl_ifNeeded()` makes the widget's context current (and releases
        it afterwards) before calling `mgl::shutdown()`,
      * `CGlBatch::releaseGL()` explicitly destroys the streaming buffer and the
        VAO while that context is current (so their destructors, which run at
        process exit, have nothing left to release),
      * `mgl::shutdown()` never touches the driver when no context is available:
        it only drops the pointers, which is always safe for a terminating
        process.

11. **Crash at the very end: the scene is destroyed after the UI thread is gone.**
    The shutdown order in `GuiApp::runGui()` is

        qtApp->exec();                     // returns
        pluginContainer->unloadLegacyPlugins();
        deinitGl_ifNeeded();               // GL context released
        deleteMainWindow();                // widget + GL context destroyed
        deinitializeRendering();
        delete uiThread;  uiThread = nullptr;
        ...
        setAppStage(appstage_guiCleanupDone);

    and only *then* does `App::simInit()` continue with
    `scenes->deinitialize(); delete scenes;`. So the **whole scene is destroyed
    after the GL context and the UI thread no longer exist**. Several destructors
    still called into them, which crashes right at the end of the application:

      * `CTextureObject::~CTextureObject()`,
        `CCamera::~CCamera()` and `CVisionSensor::~CVisionSensor()` (plus the
        ray-tracing texture cleanup in `CVisionSensor::lookAt()`) posted
        `DESTROY_GL_TEXTURE_UITHREADCMD` through `GuiApp::uiThread`, which is
        already `nullptr` at that point. They now check it first (the GL texture
        is simply left to the dying process).
      * `CFrameBufferObject::~CFrameBufferObject()` released its
        `QOpenGLFramebufferObject` (and `switchToNonFbo()`) without a context;
        it now skips the GL part when there is none.
      * `CGlBufferObjects::_deleteAllBuffers()` deleted its `QOpenGLBuffer`
        objects, which is why the mesh buffers are now released from
        `deinitGl_ifNeeded()` while the context is current, and why the deletion
        is additionally guarded by a context check.

12. **Crash at process exit: static GL objects destroyed in DllMain detach.**
    The last crash produced this stack (from the application's own unhandled
    exception handler):

        RtlUserThreadStart
        ExitProcess
        dllmain_crt_process_detach / dllmain_dispatch
        execute_onexit_table
        mgl::`dynamic atexit destructor for '_theBatch''
        QOpenGLVertexArrayObject::~QOpenGLVertexArrayObject
        QOpenGLVertexArrayObject::destroy          <-- crash

    `CGlBatch` held its `QOpenGLBuffer` and `QOpenGLVertexArrayObject` **by
    value**. When the DLL detaches, the CRT runs the static destructors, so the
    VAO wrapper was destroyed long after the GL context had been released -
    `destroy()` then calls `glDeleteVertexArrays()` through a context that no
    longer exists. Nulling the *pointers* in `shutdown()` was not enough,
    because these objects were not pointers.

    Fix: all GL wrappers owned by the back-end are now held through pointers
    (`CGlBatch::_vbo`, `CGlBatch::_vao`, the mesh VAO, the pick FBO, the shader
    programs). `releaseGL()` destroys and deletes them only when a context is
    current; otherwise it just drops the pointers, so **no GL object destructor
    can run after the context is gone**. `pickDropResources()` does the same for
    the picking target.

Regression test (reproduces the original crash deterministically, headless):

    coppeliaSim.exe -h -s6000 -q -ftest.ttt

Before the fix this ends with `... CoppeliaSim ended.` followed by the
`mgl::`dynamic atexit destructor for '_theBatch''` stack trace; afterwards it
ends with `CoppeliaSim ended.` / `CoppeliaSimClient ... done.` and exit code 0.


---

13. **Markers invisible after mesh rendering (old renderer): a vertex buffer was
    left bound.** `CGlBufferObjects::_bindVertexBuffer()` / `_bindNormalBuffer()`
    bind a `QGLBuffer` and then set the arrays with the *offset* form
    (`glVertexPointer(3, GL_FLOAT, 0, 0)`) - correct while a buffer is bound, but
    the buffer was **never unbound**. The marker renderer uses real client-side
    arrays (`glVertexPointer(3, GL_FLOAT, 0, _pts.data())`); with a buffer still
    bound, OpenGL interprets that pointer as a byte offset into the buffer, so
    the markers were drawn from garbage and produced no fragments
    (`CMarker::drawItems()` was called normally, no GL error was reported).
    Whether a buffer happened to be bound at that moment depended on what had
    been rendered before in the same context - which is why it showed up in
    `-h` mode (where the vision sensor's offscreen render is the first thing
    drawn) but not in GUI mode.

    `CMarker::drawItems()` now releases the buffer before it sets up its client
    arrays:

        #if !defined(NEW_OPENGL) && defined(USES_QGLWIDGET)
            QGLBuffer::release(QGLBuffer::VertexBuffer);
        #endif

    Verified by rendering the test scene in `-h` mode with the old renderer: the
    saved image now contains all markers (`testImage.png` 807 kB without them,
    864 kB with them), and by dumping the vision sensor's `_rgbBuffer` from
    inside the application.

After those fixes the rendered images match the old renderer closely: mean
per-channel difference of 0.9 % … 2 % depending on the scene, with the remaining
differences being line antialiasing/width (see limitations above) and small
text-layout offsets.

Interactive picking, marker rendering and the information box at the top of the
view were then validated by driving the real application (synthetic clicks on
scene objects, starting the simulation on `scenes/markers.ttt`); clicking an
object now selects it and the information box shows its alias, type, position
and orientation.

## 8. Switching between the two renderers

`NEW_OPENGL` is a **build configuration**, not something that can be switched by
editing the `.pri` and re-running `jom`:

1. `coppeliaSimLib.pri` is included by the `.pro` file, so a change to it only
   takes effect once **qmake** is re-run:

       cd coppeliaSimPlus
       qmake coppeliaSimLibPro.pro -spec win32-msvc CONFIG+=NEW_OPENGL   # or without it
       jom -f Makefile.Release

2. The generated `Makefile.Release` does **not** track compiler flags per object
   file, so objects compiled with a different `-DNEW_OPENGL` /
   `-DUSES_QGLWIDGET` state are reused. Always rebuild from scratch after
   switching:

       jom -f Makefile.Release clean
       jom -f Makefile.Release

If the stale `Makefile.Release` is reused the DLL becomes a **mixture** of
translation units built with different renderer settings, which produces
symptoms that cannot be reproduced (e.g. "markers are missing in `-h` mode but
present in GUI mode"). Checking is easy: a new-renderer build has `-DNEW_OPENGL`
in the `DEFINES` line of `Makefile.Release` and compiles `modernGL/*.cpp`; an
old-renderer build has neither.

## 9. What is excluded when `NEW_OPENGL` is defined

The scene drawing code (shapes, graphs, cameras, drawing objects, the view
selectors, the hierarchy, ...) is **shared**: it calls the fixed-function API and
`mglCompat.h` redirects every entry point to `mgl::`. That code is therefore not
"old code" - it is the implementation of both back-ends (about **1345 call
sites in 53 files**). Deleting it would delete the renderer. The back-end is
swapped *underneath* it.

Everything that only belongs to the old back-end is now excluded when
`NEW_OPENGL` is defined:

| Excluded | Where |
|---|---|
| the OpenGL extension loader (whole translation unit) | `oglExt.cpp` - moved into a `!NEW_OPENGL { SOURCES += ... }` block in `coppeliaSimLib.pri`; nothing outside `#ifdef USES_QGLWIDGET` references it any more |
| display-list bitmap font construction (`glGenLists`, `glNewList`, `glBitmap`, `glEndList`, `glDeleteLists`, `glCallLists`, `glListBase`) | `ogl::loadBitmapFont()`/`freeBitmapFonts()` - replaced by the glyph atlas in `mglText.cpp` |
| display-list outline font construction | `ogl::loadOutlineFont()`/`freeOutlineFont()` - replaced by `mglText.cpp` |
| the opaque background bitmap (`opacBitmap[10000]`) and its initialisation | `oGL.h`/`oGL.cpp`, now `#ifndef NEW_OPENGL` |
| `ogl::setTextPosition()` (declaration, unused) | `oGL.h`, now `#ifndef NEW_OPENGL` |
| `QGLWidget` initialisation / native FBO + renderbuffer handling / hidden-window offscreen contexts / the `QGLWidget` variant of the OpenGL widget | `rendering.cpp`, `frameBufferObject.cpp`, `offscreenGlContext.cpp`, `qsim_openglwidget.cpp` - `NEW_OPENGL` forces `USES_QGLWIDGET` off, so these branches compile out |
| quad-buffered stereo (`glDrawBuffer(GL_BACK_LEFT/GL_BACK_RIGHT)`) and stereo setup/detection | `mainWindow.cpp` - the new back-end renders into its own frame buffers; `_hasStereo` stays false and a message is logged |
| the legacy vertex-buffer drawing branch | `glBufferObjects.cpp` (`#else` of `#ifdef NEW_OPENGL`) |
| legacy GL object release paths in the destructors | `frameBufferObject.cpp`, `glBufferObjects.cpp`, `mgl*` |

After that the only real (non-redirected) OpenGL calls left in a `NEW_OPENGL`
build are `glPixelStorei()` for the pack/unpack alignment (valid in a core
profile), the calls made by the `mgl` back-end itself and Qt's own GL.

One functional gap this uncovered: the frame grab in `luaScriptFunctions.cpp`
used a raw `glReadPixels()`, which does not see geometry that the modern
renderer still has queued. It now calls `flushGlBatch()` (a no-op with the old
renderer) first.

What can be deleted once the old back-end goes away: the macro block in
`mglCompat.h`, `oglExt.*`, every `#ifdef USES_QGLWIDGET` branch and every
`#ifndef NEW_OPENGL` block listed above.

---

## 10. macOS

macOS only offers two core profiles (3.2 and 4.1), and requesting 3.3 returns a
**3.2 core** context. Two things broke there and are fixed:

1. **GLSL 3.30 does not compile in a 3.2 core context** - the shaders failed to
   compile, so no program was ever built and the whole OpenGL view stayed black
   (`mgl: could not build the shader programs` in the log). The `#version`
   line is now prepended at run time (`_buildProgram()` in `mglCore.cpp`), the
   shaders use plain `in` attributes (locations are bound with
   `QOpenGLShaderProgram::bindAttributeLocation()` instead of
   `layout(location=)`), and the builder retries with `#version 150 core` if
   `330` fails. Everything else the shaders use (`in`/`out`, `uint` and bit
   operations, `texture()`, `gl_PointCoord`, `gl_FrontFacing`) is available in
   GLSL 1.50. Set `MGL_FORCE_GLSL150=1` to exercise the macOS code path on any
   platform.
2. **The offscreen contexts got a legacy OpenGL 2.1 context.** The application's
   default `QSurfaceFormat` was a *compatibility* profile, and the vision sensor
   / emulated-headless contexts (`COffscreenGlContext`) did not override it. On
   Windows that still yields a 4.6 compatibility context, but on macOS it is
   OpenGL 2.1 - no vertex arrays, no shaders - so vision sensor images and the
   `-h` mode were black as well. Under `NEW_OPENGL` the default format
   (`guiApp.cpp`) is now a 3.3 core profile and `COffscreenGlContext` sets the
   same format explicitly on its `QOffscreenSurface`/`QOpenGLContext`.

The context creation itself is unchanged: the widget and the offscreen surfaces
ask for 3.3 core, which macOS turns into 3.2 core, and the renderer runs there
with GLSL 1.50.