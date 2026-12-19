# NOAH — Noah Overhaul Arcturus Hub

**NOAH** (*Noah Overhaul Arcturus Hub*) is a native modern port and modding platform for *Arcturus: The Curse and Loss of Divinity*, forked from [arcturus-bugfix](https://github.com/Constellarium/arcturus-bugfix).

This repository contains code only and **does not ship any game assets** (`data.pak`, music, videos, fonts, or executables). You must supply your own copy of *Arcturus* to play.

## Goals

- **Native modern platforms:** First-class Linux and Windows builds using modern C++, SDL3, and an OpenGL 3.3 / OpenGL ES 3 renderer (with portability to macOS and ARM in mind).
- **Drop-in compatibility:** Reads original `data.pak` archives, save files, and native bitmap font files (`arcfont*.dat`, `jamo.fnt`) directly to preserve pixel-perfect rendering.
- **Multi-edition support:** Built around the Japan DVD codebase as the primary base, with runtime support for other editions (Japan CD, Romance of the Package, Korean Limited Edition, Korean Jewel Case, China).
- **Quality of life:** No CD checks, no separate setup or launcher programs, proper windowed/fullscreen support on modern displays, and in-game settings.
- **Modding:** Support for both loose-file overrides and layered `.pak` archives on top of `data.pak`.

## Status

Early setup — legacy Visual C++ 6.0 build scripts, launchers, and setup tools have been removed from the fork. The native CMake + SDL3 port of `src/ArcExe/` is up next.

## Community

If you run into a bug or want to help out, join the [Constellarium Discord Server](https://discord.gg/ScrfkqPYZZ) or open an issue / pull request.
