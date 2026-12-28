# NOAH — Noah Overhaul Arcturus Hub

**NOAH** is a native modern port and modding platform for Arcturus: The Curse and Loss of Divinity, made as a universal drop-in replacement, with support for multiple platforms.

This repository **does not ship any game assets**. Your own copy of Arcturus is required.

## Features

- **Multi-platform:** Play on Windows, or Linux (x86 and ARM). Other platforms like Android are currently being worked on.
- **Multi-edition support:** Built around the Japan DVD codebase as the primary base, with runtime support for other editions (Japan CD, Romance of the Package, China, with Limited Edition, Jewel Case being worked on).
- **Rendering:** Hardware-accelerated OpenGL 3.3 3D/2D renderer with configurable resolution, 4:3 / 16:9 aspect ratio, whole-integer UI scaling (`1x`–`4x`), VSync, and an FPS counter.
- **Audio & Video:** SDL3 audio playback for SFX and BGM, plus optional dynamically linked FFmpeg decoding for the Indeo5 videos.
- **Settings & Persistence:** In-game Display and Audio options on the Title Screen and in the Diary menu, saved to `noah.ini` in the game directory.
- **Controls:** Keyboard remapping and controller support, saved to `noah_controls.ini` in the game directory.
- **Dialogue history:** `F6` opens a scrollable history of all dialogue.

## Future goals

- **Other platforms:** Android, with potential ports for Wii, Wii U, 3DS, and Vita later.
- **Mod support:** Separately packaged mods with the ability for broader gameplay changes, such as multiplayer.

## Downloads

Release builds:

- Windows x64 zip, containing `NOAH.exe`, `SDL3.dll`, and FFmpeg 7.0.0 DLLs
- Linux x86_64 AppImage
- Linux ARM64 AppImage

## Requirements

These are the requirements for the downloads you find on the Releases page, built using Github Actions.

- **Windows:** Windows 7 or newer, 64-bit, with OpenGL.
- **Linux AppImage:** Ubuntu 22.04 or newer, or another Linux distribution with glibc 2.35 or newer.
- **Linux graphics:** OpenGL 3.3 / OpenGL ES 3.0.
- **Game files:** your own copy of Arcturus.

## Running

- **Windows:** Place `NOAH.exe` and the DLL files in your Arcturus directory alongside `data.pak`.

- **Linux:** Place `NOAH` / the NOAH AppImage in your Arcturus directory alongside `data.pak`.

If `data.pak` is not found, NOAH asks you to select the game folder. You can also pass `--data-dir`.

```bash
./NOAH --data-dir /path/to/Arcturus
```

On Linux, NOAH uses OpenGL 3.3 Core when the GPU supports it and otherwise falls back to OpenGL ES 3.0 (for example on Raspberry Pi 4/5 and other ARM boards). Set `NOAH_GLES=1` to force the OpenGL ES path.

Run `NOAH --help` for all command-line options (`--fullscreen`, `--windowed`, `--width`, `--height`, `--scale`, `--aspect`, `--ui-scale`, `--filter`, `--vsync`/`--no-vsync`, `--fps`, `--no-sound`, `--no-music`, `--mute`, `--sfx-volume`, `--music-volume`, `--skip-intro`, `--skip-logo`, `--edition`, `--mod`). Press `Alt+Enter` or `F11` at any time to toggle fullscreen.


## Building

### Linux

Dependencies:
- C++20 compiler (`g++` or `clang++`) and CMake 3.20+
- `pkg-config`
- SDL3 development libraries (`SDL3`)
- OpenGL development libraries
- *(Optional)* FFmpeg development libraries (`libavformat`, `libavcodec`, `libswscale`, `libswresample`, `libavutil`) for video playback

To make an AppImage from a built `NOAH`, also install `linuxdeploy` and `appimagetool`:

```bash
packaging/build-appimage.sh build/NOAH dist
```

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
./build/NOAH --smoke-test
```

### Windows (MSYS2 / MinGW-w64)

Dependencies:
- MinGW-w64 GCC (`g++` with C++20), the MinGW resource compiler (`windres`), and CMake 3.20+
- `pkg-config`
- SDL3 development package (`SDL3` — `SDL3.dll` is required alongside `NOAH.exe` at runtime; MinGW runtime libraries are linked statically)
- *(Optional)* LGPL FFmpeg shared development package (for example, a `win64-lgpl-shared` build discovered via `pkg-config`; `avcodec-*.dll`, `avformat-*.dll`, `avutil-*.dll`, `swresample-*.dll`, and `swscale-*.dll` are required alongside `NOAH.exe` at runtime)

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/NOAH.exe --smoke-test
```

When cross-compiling from Linux with a standalone FFmpeg package, point `PKG_CONFIG_LIBDIR` at its `lib/pkgconfig` directory and pass `-DCMAKE_EXE_LINKER_FLAGS="-L<ffmpeg>/lib"` to CMake so `pkg-config` and the MinGW linker find the import libraries.

### Android (APK)

> [!WARNING]
> **Work in progress:** No proper controls yet, proper gameplay is currently unviable.

NOAH runs on Android 6.0 (API 23) and newer, on devices with OpenGL ES 3.0. The APK contains `arm64-v8a`, `armeabi-v7a` and `x86_64` builds.

`android/build.sh` builds the APK without Gradle or `aapt2`, so it also works on ARM64 Linux hosts, where Google ships no `aapt2`. It needs:
- CMake 3.20+, `zip`, `curl`, `xz`
- A JDK 17+ (`javac`, `javap`, `keytool`)
- The Android NDK (r28 or newer; on ARM64 hosts use an NDK with a `linux-arm64` prebuilt toolchain)
- An SDK platform (`platforms/android-*/android.jar`) and build-tools (only `lib/d8.jar` and `lib/apksigner.jar` are used)

```bash
ANDROID_HOME=~/Android/Sdk JAVA_HOME=/path/to/jdk android/build.sh
# -> android/build/noah.apk  (set ABIS="arm64-v8a" to build only one ABI)
```

The script downloads SDL3 and FFmpeg (checksum-verified) into `android/deps/`, and builds FFmpeg as shared LGPL libraries for the video files. It signs the APK with the debug key in `~/.android/debug.keystore` and creates that key if it is missing.

To play on Android:
1. Install `noah.apk` and open it once. On Android 11+ it asks for *All files access*. Allow it, so NOAH can read your game files and write saves in shared storage.
2. Copy your Arcturus folder (with `data.pak`) to `/storage/emulated/0/Arcturus`. Without that permission, the app's own folder `Android/data/org.noah.arcturus/files/` also works.
3. Start NOAH. If it can't find `data.pak` yet, it says where it looked and offers *Retry*. Console output goes to `noah-log.txt` in the game folder.

A tap acts as a left click, and the Back button acts as `Escape`.

## Debugging

On Linux and Android, a crash writes a `NOAH-CRASH` backtrace to stderr. On Android, stderr goes to `noah-log.txt` in the game folder. The log starts with a `NOAH: ... abi=... build-id=...` line. Run `android/tools/symbolize.sh noah-log.txt` to turn the backtrace into functions and source lines, using the unstripped libraries in `android/build/symbols/`.

## Community

If you run into a bug or want to help out, join the [Constellarium Discord Server](https://discord.gg/ScrfkqPYZZ) or open an issue / pull request.

## AI Disclosure

This project was made possible with LLM assistance.
