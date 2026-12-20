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

Playable native Linux build (C++20, CMake, SDL3, OpenGL 3.3 Core):

- **Rendering:** Hardware-accelerated OpenGL 3.3 3D/2D renderer with configurable resolution, 4:3 / 16:9 aspect ratio, whole-integer UI scaling (`1x`–`4x`), separate texture and sprite filtering (`nearest` / `linear`), VSync, and an optional FPS counter.
- **Audio & Video:** SDL3 audio playback for SFX and BGM (`.wav` / `.mp3` / `.ogg`), plus optional dynamically linked FFmpeg decoding for AVI movies and cutscenes.
- **Settings & Persistence:** In-game Display and Audio options on the Title Screen and in the Diary menu, saved to `noah.ini` in the game directory.
- **Screenshots & Saves:** Native BMP screenshots and save-slot thumbnail capture.
- **Next up:** Keybindings, framerate/pacing options, and Windows / cross-platform builds (OpenGL function loader).

## Building (Linux)

### Dependencies

- C++20 compiler (`g++` or `clang++`) and CMake 3.20+
- SDL3 development libraries (`SDL3`)
- OpenGL development libraries
- *(Optional)* FFmpeg development libraries (`libavformat`, `libavcodec`, `libswscale`, `libswresample`, `libavutil`) for movie/cutscene playback

### Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
./build/noah --smoke-test
```

## Running

Place the `noah` binary in your *Arcturus* directory (alongside `data.pak`), or pass `--data-dir`:

```bash
./noah --data-dir /path/to/Arcturus
```

Run `./noah --help` for all command-line options (`--fullscreen`, `--windowed`, `--width`, `--height`, `--scale`, `--aspect`, `--ui-scale`, `--filter`, `--vsync`/`--no-vsync`, `--fps`, `--no-sound`, `--no-music`, `--mute`, `--sfx-volume`, `--music-volume`, `--skip-intro`, `--skip-logo`, `--edition`, `--mod`). Press `Alt+Enter` or `F11` at any time to toggle fullscreen.

## Community

If you run into a bug or want to help out, join the [Constellarium Discord Server](https://discord.gg/ScrfkqPYZZ) or open an issue / pull request.
