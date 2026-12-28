# Third-Party Libraries & Attribution

NOAH links against the following third-party libraries (none are vendored directly in this repository):

| Library | License | Usage | Link |
| --- | --- | --- | --- |
| **SDL3** (Simple DirectMedia Layer) | zlib License | Windowing, input, audio, timing, and OpenGL context creation | https://libsdl.org/ |
| **OpenGL** | System / Khronos headers | 3D/2D hardware rendering backend (OpenGL 3.3 Core / OpenGL ES 3) | https://www.opengl.org/ |
| **FFmpeg** (`libavformat`, `libavcodec`, `libswscale`, `libswresample`, `libavutil`) | LGPL v2.1 or later | Optional dynamically linked AVI movie and cutscene decoding | https://ffmpeg.org/ |

## FFmpeg Notice

When built with FFmpeg support enabled, NOAH dynamically links against libraries from the [FFmpeg](https://ffmpeg.org/) project under the [GNU Lesser General Public License (LGPL) version 2.1 or later](https://www.gnu.org/licenses/old-licenses/lgpl-2.1.html). NOAH does not vendor FFmpeg source code or binaries in this repository, and does not use GPL-only FFmpeg components.

Release builds carry those FFmpeg libraries as separate files: the Linux AppImages include them as shared libraries, and the Windows zip includes the FFmpeg 7.0.0 DLLs beside `NOAH.exe`. The matching FFmpeg source, the LGPL text, and a notice are attached to the same release. The Android build downloads FFmpeg source into the ignored `android/deps/` folder, builds it as shared libraries, and packs those libraries into the APK. FFmpeg is a trademark of Fabrice Bellard, originator of the FFmpeg project.

Any additional libraries added in future milestones will be documented here with their license and attribution.
