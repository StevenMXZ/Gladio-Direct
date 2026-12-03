# Gladio Direct for Ludashi

This port packages Gladio's desktop OpenGL translation in one Wine-facing
`libGL.so.1`. GL calls run in the application's process through private EGL/GLES
dispatch. It needs neither a command ring-buffer connection nor a separate
`gladiorenderer.so`. The app exposes **Gladio** in the existing OpenGL selector
for containers and shortcuts, with persisted identifier `gladio`.

The window path is:

```
Wine → libGL.so.1 (GLX + Gladio → system GLES 3.2)
     → AHardwareBuffer / EGLImage → DRI3 pixmap → Present → existing Xserver
```

The server's GLX implementation is unchanged. The library supplies client GLX
contexts, FBConfigs, window drawables and pbuffers. It uses Ludashi's existing
AHB DRI3 importer, matching the handle-socket transfer used by
[StevenMXZ/Freedreno](https://github.com/StevenMXZ/Freedreno), branch `26.3.0`,
commit `dfa64afc6b37bb14f0c828a065fe8c1c3bcf3d70`.

## Presentation and lifetime

Each window has one private render AHB and up to three lazily allocated export
AHBs. One depth/stencil attachment per context serves the window's private
framebuffer. Export images only carry color. At full allocation this uses four
color buffers and one depth buffer per window with one context, down from six
color and three depth buffers. The GPU blit inverts Y for X11 while keeping GL
readback in the game's coordinate system. The exported AHB uses RGBX for depth
24 and RGBA for depth 32.

With EGL fence sync and X Sync 3.1 available, Gladio sends Present with an
unsignalled X wait fence. A worker waits for the EGL fence and then triggers the
X fence so the compositor can consume the frame. The render thread can start
the next frame immediately when a slot is available. The queue is limited to
three slots. `GLADIO_SYNC_PRESENT=1` forces the synchronous `glFinish` fallback,
which also applies when fence sync is unavailable.

`IdleNotify` controls reuse of each export slot under Ludashi's existing DRI3
contract. On X++ that event acknowledges release to the client protocol. The
compositor can still hold a sampling reference. DisplayX uses a separate Vulkan
WSI route with a native fence FD on the frame and compositor completion.
Freedreno 26.3 sends DRI3 Present with an empty wait fence and uses IdleNotify
for reuse. Zink's Vulkan WSI path depends on the app's renderer and DisplayX
settings.

The default swap interval is 0. Interval 1 waits for Present completion.
Window resize follows Present ConfigureNotify, with an explicit geometry query
after `glXWaitX`. Steady-state swaps avoid synchronous geometry queries and EGL
rebinding. Front rendering and copies to the window's default framebuffer
present on `glFlush` or `glFinish`, including Wine's offscreen blit path.

The AHB handle is queued into a socketpair before the DRI3 request transfers the
receiving socket FD. The sender remains open through the server's ready-byte
handshake; a subsequent X11 barrier waits for its asynchronous import. This is
Ludashi's AHB protocol, not generic DRM dma-buf DRI3. No GL commands travel over
this socket.

Contexts have TLS thread ownership, reject concurrent binding on another
thread and defer destruction while current. Draw/read drawables can differ.
Shared buffers, textures, shaders and programs retain metadata until their last
binding/reference is released. Each window owns its X11 connection so a failed
window does not poison the other windows' presentation queues.

## OpenGL frontend and compatibility

The frontend implements Gladio's immediate/fixed pipeline, client arrays and
VBOs, VAOs, indexed/instanced drawing, generic float/integer attributes,
textures, native and software S3TC, framebuffer/renderbuffer objects, desktop
shader translation, ARB programs and typed GLES forwards/compatibility aliases.
Pixel readback supports pack layout and PBOs; converted BGRA/RGB/legacy byte
formats preserve row alignment, skips and buffer offsets.

Shader compilation returns the driver's actual result/log. Source replacement,
relinking, explicit source lengths and deleted-but-attached/current objects are
handled locally. Compact shader bodies are normalized before injection.
The translator preserves `gl_VertexID` and `gl_InstanceID`. Linking reuses an
already compiled modern stage when its source needs no program-specific
changes. Legacy draws can feed the fixed pipeline directly from VBOs and EBOs.
Driver-supported BCn uploads retain compact blocks for desktop readback, and
software BCn decoding writes RGBA directly with up to four workers.
`GLADIO_EMULATE_BCN=1` selects the software path for testing.
Generated fixed-pipeline shader failures are reported without exiting the
process. `GLADIO_SHADER_DEBUG=1` prints failed translated source.

The runtime requires **GLES 3.2** because the upstream translator emits GLSL ES
3.20. GLX reports desktop OpenGL 3.3 by default for legacy context creation and
honors requested versions through 3.3. `GLADIO_LEGACY_VERSION=1` selects 2.1 for
legacy context creation. The list exposes implemented desktop extensions and
adds host-dependent formats when GLES advertises support. Full desktop OpenGL
3.3 conformance remains outside the tested contract.

The catalogue contains 62 base desktop names and up to nine optional names.
The GLES 3.2 paths cover indexed blending, sample shading, instanced arrays,
boolean occlusion queries and internal-format sample count queries. Immutable
buffer storage, 64-bit timer queries, depth clamp and texture border clamp are
advertised when the host supports the corresponding GLES capability. The timer
path uses `GL_EXT_disjoint_timer_query` and the storage path uses
`GL_EXT_buffer_storage`. This does not change the presentation path.

The Bruno reference code lists 92 names. The catalogue here shares 67 of those
names at maximum host support. Remaining entries include
`GL_EXT_direct_state_access`, full `GL_ARB_internalformat_query2`, ARB assembly
programs, compute and tessellation, mutable multisample textures, point sprite
and legacy pixel format variants. `GL_ARB_occlusion_query` requires a sample
count and is separate from the supported boolean query extension. The S3TC
extension already provides DXT1, DXT3 and DXT5 uploads, even though the separate
DXT3/DXT5 names in the reference catalogue are absent here.

Upstream compatibility limitations remain. In particular, display lists,
evaluators, selection/feedback, texgen and client attribute stacks are not
implemented. Required OpenGL 1.0/1.1 symbols exist so Wine can load the library;
unsupported commands report `GL_INVALID_OPERATION` and return zero where
needed. `direct_stubs.c` enumerates these cases. GLX pixmaps are not advertised;
`glXCopyContext` and `glXUseXFont` are unsupported. Software compressed
texture readback recompresses DXT1/DXT5. DXT3 readback uses the original blocks
when backed by native compressed storage. General 3D texture readback,
full legacy pixel-transfer semantics and complete desktop query/error semantics
also remain outside this port's coverage. Android GPU and game compatibility
must be established on devices; no particular game's black screen is diagnosed
by the host tests.

## Build and validation

Requires CMake 3.22.1+, C11, pthreads and Khronos EGL/GLES headers. Host rendering
checks additionally use Mesa. The Xserver integration check needs C++20,
Python 3 and the Xlib runtime; it builds the repository's unchanged host server.

```sh
# Debian/Ubuntu dependencies:
sudo apt-get install libegl-dev libgles-dev libegl-mesa0 libgl1-mesa-dri libx11-6
cmake -S native/gladio -B build/gladio -DCMAKE_BUILD_TYPE=Debug \
  -DGLADIO_GPU_TESTS=ON -DGLADIO_X11_TESTS=ON \
  -DCMAKE_C_FLAGS='-fsanitize=address,undefined -fno-omit-frame-pointer' \
  -DCMAKE_EXE_LINKER_FLAGS='-fsanitize=address,undefined'
cmake --build build/gladio -j
UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/gladio --output-on-failure
python3 native/gladio/tools/check_exports.py build/gladio/libGL.so.1
bash .github/scripts/test-gladio-java.sh
```

The nine CTests cover private dispatch failure/retry, actual translated shaders,
fixed/generic drawing, texture/S3TC/FBO/PBO operations, pixel pack layout,
sharing/deferred deletion, desktop capability negotiation and GLX/DRI3/Present lifecycle. The GLX test exercises
real Mesa EGLImages, the presentation Y flip, resize, single buffering,
independent draw/read pbuffers, Wine-style blit and flush, and the asynchronous
X Sync and synchronous presentation paths. Its socket
AHB handles use the server's existing **host stub**: this verifies protocol and
image preparation, not Android handle import or physical display output.

All nine pass locally with ASan/UBSan and leak detection. Seven JVM installer/
selection tests pass. NDK 29 cross-compiles the embedded ARM64 library with
SONAME `libGL.so.1`; the export check verifies all 377 required GL/GLX symbols.
CI repeats host tests, JVM tests and the ARM64 cross-build. There is no connected
Android device here; APK/UI execution, vendor AHB import and games still need
on-device testing.

For standalone Khronos trees, set `GD_GLES_INCLUDE` to OpenGL-Registry's `api`
directory, and `GD_EGL_INCLUDE` / `GD_KHR_INCLUDE` to EGL-Registry's `api`.
`GLADIO_GPU_TESTS=OFF` keeps only the dispatch unit test. Standalone test targets
are excluded when the project is embedded in the app build.

## App packaging

The Android build produces `libgladio.so` inside the APK with SONAME
`libGL.so.1`. `GladioDriverInstaller` validates the ARM64 ELF and installs it as
`opengl-bundled-v1/gladio-<SHA256>/libGL.so.1`, plus a relative `libGL.so` symlink.
A changed APK library selects a new directory; existing processes retain their
old library. Missing Gladio binaries fail explicitly. Default initialization
preserves the Gladio selection, and launch config avoids Mesa/Zink loader
settings for this driver.

The launcher supplies `GLADIO_X11_SOCKET` with the existing server socket path
unless the user overrides it. Outside the app it defaults to
`$TMPDIR/.X11-unix/X<DISPLAY>` (or `/tmp` when TMPDIR is absent). Only local Unix
X11 displays are supported. `GLADIO_EGL_LIBRARY` / `GLADIO_GLES_LIBRARY` select
explicit host libraries; Android defaults to `/system/lib64/libEGL.so` and
`/system/lib64/libGLESv2.so`. Driver symbols never resolve via `RTLD_DEFAULT` or
escape as untranslated GLES functions from `glXGetProcAddress`.

Set `GLADIO_PROFILE=1` to log producer FPS and average CPU swap, export-slot
reuse wait and image preparation times every two seconds. These metrics describe
the producing application and exclude physical display latency. The Gladio
window publishes runtime engine/GPU properties consumed by X++'s existing HUD.
Profiling also enables bounded native error messages on hosts with `GL_KHR_debug`.
These preserve the application's GL errors and do not poll after each draw;
see [Cruelty Squad startup diagnostics](docs/cruelty-squad-startup.md).
The translator supplies ES precision for integer volume and cube samplers and
casts textureLod's LOD argument for desktop GLSL compatibility. A typed numeric
pass adds ES casts to modern GLSL arithmetic, comparisons, assignments and
returns while retaining integer mask, shift and index expressions. Desktop
conservative-depth declarations are dropped while ordinary gl_FragDepth writes
remain enabled. Recompiling
an unchanged translated shader reuses the previous driver compile result.
The HUD follows a tagged window that actually presents, replacing a tagged
initialization/probe window with no frames or a source idle for at least one
second; active sources and their children retain the same counter.

Producer profiling now includes `GladioCost`, `GladioFallback`,
`GladioFrameGap`, `GladioMissingProc` and observed driver errors. These separate
submission, upload, shader compilation and explicit `glFinish` costs from swap
CPU time. The default uses a single payload-bearing `glBufferData` per streamed block.
`GLADIO_LEGACY_STREAM=1` enables the experimental append/SubData path for comparison;
`0` explicitly selects the default payload-orphan path.
See [game performance rework](docs/game-performance-rework.md) for the reviewed
rollback, synthetic benchmarks, test coverage and outstanding device validation.

## Sources and generated code

The renderer and Winlator helpers originate from
[brunodev85/winlator-app](https://github.com/brunodev85/winlator-app),
commit `f8a211ce7fd776de9a2642b45d166016876eaa86`. The desktop API signatures and
aliases come from [brunodev85/gladio](https://github.com/brunodev85/gladio),
commit `3861b0a6ed290adce2658d01d07db3532d4641e2`, recorded in
`tools/upstream_api.json`. The LGPL-2.1 license is preserved in
`LICENSE.upstream`, with embedded third-party notices retained in the sources.

JNI/server threads, command serialization and shared command/readback buffers
are excluded. Local changes also fix stale readback caching, light attenuation
bounds, compressed block rounding/unsigned shifts, unaligned material hashing,
shader/material leaks and matrix-stack cleanup.

After changing API call sites, regenerate the typed files in this order:

```sh
python3 native/gladio/tools/generate_aliases.py /path/to/OpenGL-Registry/xml/gl.xml
python3 native/gladio/tools/generate_forward.py /path/to/OpenGL-Registry/xml/gl.xml
python3 native/gladio/tools/generate_dispatch.py
```

The dispatch loader publishes no partial table on failure. Every GLES symbol
needed by the core/frontend must resolve before context creation. Unsupported
commands are explicit ABI stubs, not dynamically forwarded host entry points.
