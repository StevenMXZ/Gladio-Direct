# Gladio Direct

[![Build](https://github.com/StevenMXZ/Gladio-Direct/actions/workflows/build.yml/badge.svg)](https://github.com/StevenMXZ/Gladio-Direct/actions/workflows/build.yml)
[![License: LGPL-2.1](https://img.shields.io/badge/License-LGPL--2.1-blue.svg)](LICENSE)
[![Releases](https://img.shields.io/github/v/release/StevenMXZ/Gladio-Direct)](https://github.com/StevenMXZ/Gladio-Direct/releases)

Gladio Direct is a standalone desktop OpenGL-to-OpenGL ES translation library for Android ARM64, based on [Gladio by BrunoSX](https://github.com/brunodev85/gladio). It runs GL translation and client-side GLX in the application's process, using the Android GPU driver's native EGL/GLES implementation.

Developed for [Winlator-Ludashi](https://github.com/StevenMXZ/Winlator-Ludashi), with an emphasis on low-overhead rendering, desktop OpenGL compatibility and direct AHardwareBuffer presentation.

## Features

- Single Wine-facing `libGL.so.1`, without a separate rendering process or GL command serialization.
- Client-side GLX contexts, FBConfigs, window drawables and pbuffers.
- AHardwareBuffer/EGLImage sharing through the compatible X11 DRI3/Present path.
- Legacy fixed-function OpenGL, display lists, modern shader translation, buffer and texture objects, framebuffer operations and supported desktop extensions.
- Native BCn/S3TC uploads where supported, with software compatibility paths when needed.
- Persistent streaming, batched uploads and capability-gated direct rendering paths.
- Versioned component packages and independent Android ARM64 builds.

## Rendering architecture

```text
Wine / desktop OpenGL application
    └── libGL.so.1 (GLadio translation + client GLX)
          └── Android EGL / OpenGL ES
                └── AHardwareBuffer / EGLImage
                      └── DRI3 / Present → X11 compositor
```

Gladio Direct targets GLES 3.2 and a local X11 server implementing the compatible Android AHB handle-transfer protocol. This is not generic DRM dma-buf DRI3. Direct rendering and asynchronous presentation depend on the available driver capabilities; some operations require intermediate GPU work or compatibility paths. Desktop OpenGL conformance and game compatibility are not guaranteed.

## Download and install

Get a versioned `Gladio-Direct-vN.zip` from [Releases](https://github.com/StevenMXZ/Gladio-Direct/releases).

In a compatible Ludashi build:

1. Open **Components** and import the ZIP.
2. Select **Gladio** as the OpenGL driver in the container or shortcut.
3. Select the imported version (`vN`) or **Gladio** for the APK-provided version.

The ZIP contains `meta.json` and `libGL.so.1`; the importer validates the ARM64 library and its SHA-256. Releases also provide the raw library, checksums, source commit and license notices. For manual integration, install the library as `libGL.so.1` and create a relative `libGL.so` symlink. A compatible launcher and X11 server are required.

## Build from source

Requirements: CMake 3.22.1+, Android NDK 29.0.14206865, Android API 28 target, Python 3 and an ARM64 Android device.

```sh
cmake -S . -B build/android \
  -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake" \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-28 \
  -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build/android -j
python3 tools/check_exports.py build/android/libgladio.so
```

The Android build produces `build/android/libgladio.so` with SONAME `libGL.so.1`. Ludashi bundles a verified binary and its source metadata rather than rebuilding the library as part of the APK.

## Tests

Host rendering tests use Mesa EGL/GLES. On Debian/Ubuntu:

```sh
sudo apt-get install libegl-dev libgles-dev libegl-mesa0 libgl1-mesa-dri
cmake -S . -B build/host -DGLADIO_GPU_TESTS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build/host -j
ctest --test-dir build/host --output-on-failure
python3 tools/check_exports.py build/host/libGL.so.1
```

The optional GLX integration tests require an external compatible X11 fixture: set `GLADIO_X11_TESTS=ON` and `GLADIO_X11_SOURCE_DIR=/path/to/ludashix11`. Host tests do not replace testing on Android GPUs. GitHub Actions runs host tests with ASan/UBSan, verifies required exports and cross-compiles the Android library. Manual workflow runs can publish versioned releases.

## Credits and source origins

- **BrunoSX (brunodev85)** — original [Gladio](https://github.com/brunodev85/gladio) project and [Winlator](https://github.com/brunodev85/winlator-app). The renderer and Winlator helpers originate from winlator-app revision `f8a211ce7fd776de9a2642b45d166016876eaa86`; desktop API signatures and aliases reference Gladio revision `3861b0a6ed290adce2658d01d07db3532d4641e2` (see [upstream API metadata](tools/upstream_api.json)). Original upstream history and contributor authorship are retained.
- **StevenMXZ** — direct Android/GLX port, Ludashi integration, ongoing compatibility and performance work. AHB handle transfer follows the compatible [Freedreno port](https://github.com/StevenMXZ/Freedreno), branch `26.3.0`, revision `dfa64afc6b37bb14f0c828a065fe8c1c3bcf3d70`.
- **Thomas Pornin** — [ucpp](https://github.com/lpsantil/ucpp), revision `3e62f13c6e786d2c8eff38fbfd1da4c2ffac4a53`; see [local integration notes](third_party/ucpp/README.gladio.md) and [license](third_party/ucpp/LICENSE).
- **Fabian Giesen, Sean Barrett and contributors** — [stb_dxt](https://github.com/nothings/stb), with its original notices in [the bundled header](include/stb_dxt.h).
- **SwiftShader contributors** — [BC decoder reference](https://github.com/google/swiftshader/blob/master/src/Device/BC_Decoder.cpp), acknowledged in [bc_decoder.h](include/bc_decoder.h).
- **Khronos Group** — OpenGL and EGL registries used for API declarations and generated dispatch.

## License

Gladio Direct is a modified derivative of Gladio distributed under the GNU Lesser General Public License version 2.1. See [LICENSE](LICENSE) and [LICENSE.upstream](LICENSE.upstream). Third-party components retain their respective licenses and notices. Source revisions for distributed binaries are provided with their releases.

Gladio Direct is an independent derivative, not an official release of the original Gladio project.
