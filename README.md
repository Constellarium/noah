# NOAH — Noah Overhaul Arcturus Hub

**NOAH** (*Noah Overhaul Arcturus Hub*) is a native modern port and modding platform for *Arcturus: The Curse and Loss of Divinity*, forked from [arcturus-bugfix](https://github.com/Constellarium/arcturus-bugfix).

This repository contains code only and **does not ship any game assets** (`data.pak`, music, videos, fonts, or executables). You must supply your own copy of *Arcturus* to play.

## Goals

- **Native modern platforms:** First-class Linux and Windows builds using modern C++20, SDL3, and an OpenGL 3.3 / OpenGL ES 3 renderer (with portability to macOS and ARM in mind).
- **Drop-in compatibility:** Reads original `data.pak` archives, save files, and native bitmap font files (`arcfont*.dat`, `jamo.fnt`) directly to preserve pixel-perfect rendering.
- **Multi-edition support:** Built around the Japan DVD codebase as the primary base, with runtime support for other editions (Japan CD, Romance of the Package, Korean Limited Edition, Korean Jewel Case, China).
- **Quality of life:** No CD checks, proper windowed/fullscreen support on modern displays, and in-game settings.
- **Modding:** Support for both loose-file overrides and layered `.pak` archives on top of `data.pak`.

## Status

Playable native Linux and Windows builds (C++20, CMake, SDL3, OpenGL 3.3 Core):

- **Rendering:** Hardware-accelerated OpenGL 3.3 3D/2D renderer with configurable resolution, 4:3 / 16:9 aspect ratio, whole-integer UI scaling (`1x`–`4x`), separate texture and sprite filtering (`nearest` / `linear`), VSync, and an optional FPS counter.
- **Audio & Video:** SDL3 audio playback for SFX and BGM (`.wav` / `.mp3` / `.ogg`), plus optional dynamically linked FFmpeg decoding for AVI movies and cutscenes.
- **Settings & Persistence:** In-game Display and Audio options on the Title Screen and in the Diary menu, saved to `noah.ini` in the game directory.
- **Screenshots & Saves:** Native BMP screenshots and save-slot thumbnail capture.
- **Next up:** Keybindings, framerate/pacing options, and broader platform support.

## Building

### Linux

Dependencies:
- C++20 compiler (`g++` or `clang++`) and CMake 3.20+
- SDL3 development libraries (`SDL3`)
- OpenGL development libraries
- *(Optional)* FFmpeg development libraries (`libavformat`, `libavcodec`, `libswscale`, `libswresample`, `libavutil`) for movie/cutscene playback

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
./build/noah --smoke-test
```

### Windows (MSYS2 / MinGW-w64)

Dependencies:
- MinGW-w64 GCC (`g++` with C++20) and CMake 3.20+
- SDL3 development package (`SDL3` — `SDL3.dll` is required alongside `noah.exe` at runtime; MinGW runtime libraries are linked statically)
- *(Optional)* LGPL FFmpeg shared development package (for example, a `win64-lgpl-shared` build discovered via `pkg-config`; `avcodec-*.dll`, `avformat-*.dll`, `avutil-*.dll`, `swresample-*.dll`, and `swscale-*.dll` are required alongside `noah.exe` at runtime)

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/noah.exe --smoke-test
```

When cross-compiling from Linux with a standalone FFmpeg package, point `PKG_CONFIG_LIBDIR` at its `lib/pkgconfig` directory and pass `-DCMAKE_EXE_LINKER_FLAGS="-L<ffmpeg>/lib"` to CMake so `pkg-config` and the MinGW linker find the import libraries.

### Android (APK)

NOAH runs on Android 6.0 (API 23) and newer, on devices with OpenGL ES 3.0. The APK contains `arm64-v8a`, `armeabi-v7a` and `x86_64` builds.

`android/build.sh` builds the APK without Gradle or `aapt2`, so it also works on ARM64 Linux hosts, where Google ships no `aapt2`. It needs:
- CMake 3.20+, Python 3, `zip`, `curl`, `xz`
- A JDK 17+ (`javac`, `javap`, `keytool`)
- The Android NDK (r28 or newer; on ARM64 hosts use an NDK with a `linux-arm64` prebuilt toolchain)
- An SDK platform (`platforms/android-*/android.jar`) and build-tools (only `lib/d8.jar` and `lib/apksigner.jar` are used)

```bash
ANDROID_HOME=~/Android/Sdk JAVA_HOME=/path/to/jdk android/build.sh
# -> android/build/noah.apk  (set ABIS="arm64-v8a" to build only one ABI)
```

The script downloads SDL3 and FFmpeg (checksum-verified) into `android/deps/`, and builds FFmpeg as shared LGPL libraries for movies and cutscenes. It signs the APK with the debug key in `~/.android/debug.keystore` and creates that key if it is missing.

To play on Android:
1. Install `noah.apk` and open it once. On Android 11+ it asks for *All files access*. Allow it, so NOAH can read your game files and write saves in shared storage.
2. Copy your *Arcturus* folder (with `data.pak`) to `/storage/emulated/0/Arcturus`. Without that permission, the app's own folder `Android/data/org.noah.arcturus/files/` also works.
3. Start NOAH. If it can't find `data.pak` yet, it says where it looked and offers *Retry*. Console output goes to `noah-log.txt` in the game folder.

A tap acts as a left click, and the Back button acts as `Escape`.

## Running

Place `noah` (Linux) or `noah.exe` and `SDL3.dll` — plus the five FFmpeg DLLs if built with FFmpeg — (Windows) in your *Arcturus* directory alongside `data.pak`, or pass `--data-dir`:

```bash
./noah --data-dir /path/to/Arcturus
```

On Linux, NOAH uses OpenGL 3.3 Core when the GPU supports it and otherwise falls back to OpenGL ES 3.0 (for example on Raspberry Pi 4/5 and other ARM boards). Set `NOAH_GLES=1` to force the OpenGL ES path.

Run `noah --help` for all command-line options (`--fullscreen`, `--windowed`, `--width`, `--height`, `--scale`, `--aspect`, `--ui-scale`, `--filter`, `--vsync`/`--no-vsync`, `--fps`, `--no-sound`, `--no-music`, `--mute`, `--sfx-volume`, `--music-volume`, `--skip-intro`, `--skip-logo`, `--edition`, `--mod`). Press `Alt+Enter` or `F11` at any time to toggle fullscreen.

## Debugging

On Linux and Android, a crash writes a `NOAH-CRASH` backtrace to stderr. On Android, stderr goes to `noah-log.txt` in the game folder. The log starts with a `NOAH: ... abi=... build-id=...` line. Run `android/tools/symbolize.sh noah-log.txt` to turn the backtrace into functions and source lines, using the unstripped libraries in `android/build/symbols/`.

## Community

If you run into a bug or want to help out, join the [Constellarium Discord Server](https://discord.gg/ScrfkqPYZZ) or open an issue / pull request.
