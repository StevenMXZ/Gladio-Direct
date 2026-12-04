# Gladio Direct

A standalone Wine-facing `libGL.so.1`, derived from [BrunoSX/Gladio](https://github.com/brunodev85/gladio). Desktop OpenGL translation, private EGL/GLES dispatch, client GLX and RGBA AHardwareBuffer/DRI3 presentation run in the client process.

## Build

Android ARM64, Android API 28, NDK 29.0.14206865:

```sh
cmake -S . -B build/android -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake" -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-28 -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build/android -j2
python3 tools/check_exports.py build/android/libgladio.so
```

Install the resulting library as `libGL.so.1`, with `libGL.so` pointing to it. The application packages the ARM64 library in `assets/graphics_driver/gladio/libGL.so.1`; it does not compile Gladio as part of its APK build. Update that asset explicitly from a verified build/release and record the source commit and checksum.

## Validation

Install CMake, a C compiler, EGL/GLES Khronos development headers and Mesa:

```sh
cmake -S . -B build/host -DGLADIO_GPU_TESTS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build/host -j2
ctest --test-dir build/host --output-on-failure
```

The optional GLX integration tests use an external X11 server fixture; pass `-DGLADIO_X11_TESTS=ON -DGLADIO_X11_SOURCE_DIR=/path/to/ludashix11`. The library and normal tests have no app-source dependency.

The CI validates host rendering with ASan/UBSan and builds Android ARM64. Manual builds can publish private releases containing the library, checksum and source commit. Game-test reports are excluded; rendering regression tests remain included.

## History and licensing

The original upstream commits retain their hashes and authors. Direct-port changes are authored by StevenMXZ and retain a `Ludashi-source-commit` trailer identifying their source revision before path extraction. `upstream` is the original Bruno repository. LGPL-2.1 applies to this derivative; see LICENSE and LICENSE.upstream. Third-party ucpp licensing remains in third_party/ucpp. The initial private-repository commit remains in history; its initial MIT declaration does not replace the upstream license.
