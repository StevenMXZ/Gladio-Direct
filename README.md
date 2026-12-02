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

Each window has three presentation slots. Each slot keeps a render AHB and an
export AHB, imported into each EGL context as textures/FBOs. A GPU blit inverts Y
into the export image because X pixmaps use a top-left origin. Rendering and GL
readback retain OpenGL's bottom-left origin. Depth-24 windows use RGBX storage;
depth-32 windows use RGBA. Depth/stencil storage remains local to the context.

The producer finishes its GPU work before Present. The next use of an export
image waits for **Present IdleNotify**, not just CompleteNotify. Resize retires
old images until the server releases them. Single-buffer/front rendering
presents on `glFlush`/`glFinish` and preserves contents across slot rotation.
Swap intervals 0 and 1 are supported; higher intervals are rejected because the
existing server does not schedule the requested target MSC.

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
textures, software S3TC decoding, framebuffer/renderbuffer objects, desktop
shader translation, ARB programs and typed GLES forwards/compatibility aliases.
Pixel readback supports pack layout and PBOs; converted BGRA/RGB/legacy byte
formats preserve row alignment, skips and buffer offsets.

Shader compilation returns the driver's actual result/log. Source replacement,
relinking, explicit source lengths and deleted-but-attached/current objects are
handled locally. Compact shader bodies are normalized before injection.
Generated fixed-pipeline shader failures are reported without exiting the
process. `GLADIO_SHADER_DEBUG=1` prints failed translated source.

The runtime requires **GLES 3.2** because the upstream translator emits GLSL ES
3.20. GLX accepts requested desktop versions through 3.3; these are translation
compatibility interfaces, not OpenGL conformance claims. The extension list is
an explicit catalogue rather than the host GLES extension string.

Upstream compatibility limitations remain. In particular, display lists,
evaluators, selection/feedback, texgen and client attribute stacks are not
implemented. Required OpenGL 1.0/1.1 symbols exist so Wine can load the library;
unsupported commands report `GL_INVALID_OPERATION` and return zero where
needed. `direct_stubs.c` enumerates these cases. GLX pixmaps are not advertised;
`glXCopyContext` and `glXUseXFont` are unsupported. Compressed texture readback is recompressed DXT1/DXT5, rather than the original
block stream; DXT3 readback is unsupported. General 3D texture readback,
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

The six CTests cover private dispatch failure/retry, actual translated shaders,
fixed/generic drawing, texture/S3TC/FBO/PBO operations, pixel pack layout,
sharing/deferred deletion and GLX/DRI3/Present lifecycle. The GLX test exercises
real Mesa EGLImages, the presentation Y flip, resize, single buffering,
independent draw/read pbuffers and server consumer-release events. Its socket
AHB handles use the server's existing **host stub**: this verifies protocol and
image preparation, not Android handle import or physical display output.

All six pass locally with ASan/UBSan and leak detection. Seven JVM installer/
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

### Runtime performance controls

The Android default framebuffer uses one exported RGBA AHB when the host supports GL_MESA_framebuffer_flip_y. Otherwise a lazily allocated render image and GPU Y-flip blit remain necessary. Set GLADIO_DIRECT_RGBA=0 to force the fallback. Host X11 tests retain their two-image fixture. The producer completion wait remains mandatory until the Xserver transport supports acquire fences end to end. GLX defaults to experimental desktop 3.3; GLADIO_LEGACY_VERSION=1 restores the former default 2.1. This is not a conformance claim. Native BCn upload, persistent program binaries, full legacy display lists, and unimplemented modern extension families remain follow-up work.

Native BC1/DXT1, BC2/DXT3 and BC3/DXT5 uploads are selected independently from the host GLES compressed-format list. Missing formats use the existing parallel decoder. `GLADIO_EMULATE_BCN=1` forces the software path for comparison. Native uploads keep a compressed block shadow for desktop readback (GPU-side for PBO uploads); decompression occurs only if the application requests uncompressed readback. BC4–BC7 remain native-only where already supported; this change does not add their software emulation.

The game log reports each BC1–BC3 upload path (Native or Emulated) once per format and context when texture data is first uploaded, and each presentation mode once per context. A driver may use both paths for the same format. These messages do not imply that all textures or all frames use that path.

Fixed-function vertex arrays use a private GLES VAO when compatible: original indices and VBOs are preserved, client arrays are streamed without expanding each indexed vertex. `GLADIO_LEGACY_ARRAYS=1` forces the old path. `GLADIO_SWAP_INTERVAL=0` overrides the application's swap interval for diagnostic uncapped presentation; GPU completion and pixmap idle synchronization remain enabled. Unset it to honor the application's request.
