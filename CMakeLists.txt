cmake_minimum_required(VERSION 3.20)
project(noah LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# The original code assumes x86's signed char, e.g. DBCS lead-byte checks like c < 0.
if(NOT MSVC)
    add_compile_options(-fsigned-char)
endif()

# Android builds SDL3 from source (android/build.sh). The game is a shared
# library, libmain.so, loaded by SDL's Java activity. GL is OpenGL ES 3.0.
set(NOAH_SDL3_SOURCE_DIR "" CACHE PATH "Build SDL3 from this source tree instead of using an installed SDL3")
if(NOAH_SDL3_SOURCE_DIR)
    set(SDL_SHARED ON CACHE BOOL "" FORCE)
    set(SDL_STATIC OFF CACHE BOOL "" FORCE)
    set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
    set(SDL_TESTS OFF CACHE BOOL "" FORCE)
    set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(SDL_ANDROID_JAR OFF CACHE BOOL "" FORCE)
    add_subdirectory(${NOAH_SDL3_SOURCE_DIR} ${CMAKE_BINARY_DIR}/SDL3 EXCLUDE_FROM_ALL)
else()
    find_package(SDL3 REQUIRED)
endif()
if(NOT ANDROID)
    find_package(OpenGL REQUIRED)
endif()


set(NOAH_ICON_PNG "${CMAKE_CURRENT_SOURCE_DIR}/packaging/NOAH.png")
set(NOAH_ICON_ICO "${CMAKE_CURRENT_SOURCE_DIR}/packaging/NOAH.ico")
set(NOAH_ICON_HEADER "${CMAKE_CURRENT_BINARY_DIR}/noah_icon_png.h")
set(NOAH_ICON_RC "${CMAKE_CURRENT_BINARY_DIR}/noah_icon.rc")
add_custom_command(
    OUTPUT "${NOAH_ICON_HEADER}"
    COMMAND "${CMAKE_COMMAND}"
            "-DSRC=${NOAH_ICON_PNG}"
            "-DDST=${NOAH_ICON_HEADER}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/packaging/embed_icon.cmake"
    DEPENDS "${NOAH_ICON_PNG}" "${CMAKE_CURRENT_SOURCE_DIR}/packaging/embed_icon.cmake"
    VERBATIM
)
add_custom_target(noah_icon_header DEPENDS "${NOAH_ICON_HEADER}")
if(WIN32 AND NOT ANDROID)
    file(GENERATE OUTPUT "${NOAH_ICON_RC}" CONTENT "1 ICON \"${NOAH_ICON_ICO}\"\n")
    enable_language(RC)
endif()

add_library(noah_platform STATIC
    src/platform/platform_sdl.cpp
    src/render/gl_loader.cpp
    src/platform/compat_win32.cpp
    src/platform/input_sdl.cpp
    src/platform/gamepad_sdl.cpp
    src/platform/bindings.cpp
    src/platform/app_sdl.cpp
    src/platform/audio_sdl.cpp
    src/platform/settings.cpp
    src/platform/edition.cpp
    src/platform/dialogue_history.cpp
    src/platform/arctools_live.cpp
    src/platform/crash_handler.cpp
)
add_dependencies(noah_platform noah_icon_header)
target_include_directories(noah_platform PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_BINARY_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ArcExe
)
if(NOT WIN32)
    target_include_directories(noah_platform PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/compat
    )
endif()
target_link_libraries(noah_platform PUBLIC
    SDL3::SDL3
)

if(ANDROID)
    # Host pkg-config would find the build machine's FFmpeg, not an Android one.
    set(NOAH_FFMPEG_ROOT "" CACHE PATH "Android FFmpeg install prefix built by android/build.sh")
    if(NOT NOAH_FFMPEG_ROOT)
        message(FATAL_ERROR "Android builds need NOAH_FFMPEG_ROOT (android/build.sh sets it)")
    endif()
    set(FFMPEG_FOUND TRUE)
else()
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(FFMPEG QUIET IMPORTED_TARGET libavformat libavcodec libswscale libswresample libavutil)
    endif()
endif()

add_library(noah_render STATIC
    src/render/renderer_gl.cpp
    src/render/textures_gl.cpp
    src/render/display_gl.cpp
    src/render/render3d_gl.cpp
    src/render/video_ffmpeg.cpp
)
target_include_directories(noah_render PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(noah_render PUBLIC
    noah_platform
)
# Windows links opengl32 for GL 1.1. Elsewhere GL is resolved at runtime.
if(WIN32)
    target_link_libraries(noah_render PUBLIC OpenGL::GL)
endif()
if(FFMPEG_FOUND)
    message(STATUS "NOAH: FFmpeg found - movie and AVI playback enabled")
    target_compile_definitions(noah_render PRIVATE NOAH_HAVE_FFMPEG=1)
    if(ANDROID)
        target_include_directories(noah_render PRIVATE ${NOAH_FFMPEG_ROOT}/include)
        # PUBLIC: noah_render is static, so the directory has to reach libmain.so.
        target_link_directories(noah_render PUBLIC ${NOAH_FFMPEG_ROOT}/lib)
        target_link_libraries(noah_render PRIVATE avformat avcodec swscale swresample avutil)
    else()
        target_link_libraries(noah_render PRIVATE PkgConfig::FFMPEG)
    endif()
else()
    message(STATUS "NOAH: FFmpeg dev libraries not found - movie and AVI playback disabled")
endif()

# Core gameplay, battle, field, script, resource, save, shop, and UI modules
# ported from src/ArcExe/ to compile natively under C++20 on 64-bit platforms.
# Remaining Win32/DirectX/DirectSound/DirectInput/VFW backend files will be
# replaced by SDL3 + OpenGL implementations in src/platform/ and src/render/.
add_library(noah_game OBJECT
    src/ArcExe/act_res.cpp
    src/ArcExe/arcturus_context.cpp
    src/ArcExe/arcturus_frame.cpp
    src/ArcExe/audio_res.cpp
    src/ArcExe/battle_ai.cpp
    src/ArcExe/battle_base.cpp
    src/ArcExe/battle_enemy.cpp
    src/ArcExe/battle_enemy3d_1.cpp
    src/ArcExe/battle_enemy3d_2.cpp
    src/ArcExe/battle_event.cpp
    src/ArcExe/battle_formula.cpp
    src/ArcExe/battle_item.cpp
    src/ArcExe/battle_magic.cpp
    src/ArcExe/battle_object.cpp
    src/ArcExe/battle_player.cpp
    src/ArcExe/battle_result.cpp
    src/ArcExe/battle_skill.cpp
    src/ArcExe/battle_summon.cpp
    src/ArcExe/battle_ui.cpp
    src/ArcExe/battle_ui_ai.cpp
    src/ArcExe/c2dactor.cpp
    src/ArcExe/c3dactor.cpp
    src/ArcExe/c3dcontext.cpp
    src/ArcExe/c3dfieldmodel.cpp
    src/ArcExe/c3dframe.cpp
    src/ArcExe/c3dview.cpp
    src/ArcExe/camera_state.cpp
    src/ArcExe/carcturusview.cpp
    src/ArcExe/ccontext.cpp
    src/ArcExe/cframe.cpp
    src/ArcExe/cmacroactor.cpp
    src/ArcExe/cmovingdoor1.cpp
    src/ArcExe/combat_phase.cpp
    src/ArcExe/cview.cpp
    src/ArcExe/datafile.cpp
    src/ArcExe/effect.cpp
    src/ArcExe/field_frame.cpp
    src/ArcExe/field_script.cpp
    src/ArcExe/field_trigger.cpp
    src/ArcExe/fieldactors.cpp
    src/ArcExe/fieldplayer_util.cpp
    src/ArcExe/gamestate.cpp
    src/ArcExe/ground.cpp
    src/ArcExe/item_table.cpp
    src/ArcExe/macro_frame.cpp
    src/ArcExe/magic_data.cpp
    src/ArcExe/maindispatch.cpp
    src/ArcExe/memfile.cpp
    src/ArcExe/menu_lists.cpp
    src/ArcExe/monster_data.cpp
    src/ArcExe/namemap.cpp
    src/ArcExe/player.cpp
    src/ArcExe/res_display.cpp
    src/ArcExe/res_mgr.cpp
    src/ArcExe/res_texture.cpp
    src/ArcExe/resfmt_4.cpp
    src/ArcExe/resfmt_5.cpp
    src/ArcExe/rsa_res.cpp
    src/ArcExe/rsm_camera.cpp
    src/ArcExe/rsm_load.cpp
    src/ArcExe/rsm_mesh.cpp
    src/ArcExe/save_res.cpp
    src/ArcExe/savecode.cpp
    src/ArcExe/scene_manager.cpp
    src/ArcExe/scrap_dict.cpp
    src/ArcExe/session.cpp
    src/ArcExe/session_formula.cpp
    src/ArcExe/shop_1.cpp
    src/ArcExe/shop_2.cpp
    src/ArcExe/shop_3.cpp
    src/ArcExe/skill_data.cpp
    src/ArcExe/skill_fx.cpp
    src/ArcExe/skill_session.cpp
    src/ArcExe/small_35.cpp
    src/ArcExe/small_88.cpp
    src/ArcExe/title.cpp
    src/ArcExe/ui_framework.cpp
    src/ArcExe/ui_hud.cpp
    src/ArcExe/ui_pane.cpp
    src/ArcExe/ui_pane_small.cpp
    src/ArcExe/ui_pane_world.cpp
    src/ArcExe/ui_rsa.cpp
    src/ArcExe/vfs.cpp
    src/ArcExe/villager.cpp
    src/ArcExe/world_skill.cpp
    src/ArcExe/worldmap.cpp
)
target_link_libraries(noah_game PRIVATE SDL3::SDL3)
target_include_directories(noah_game PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ArcExe
)
if(NOT WIN32)
    target_include_directories(noah_game PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/compat
    )
endif()

if(ANDROID)
    add_library(noah SHARED src/main.cpp)
    set_target_properties(noah PROPERTIES OUTPUT_NAME main)
    target_link_libraries(noah PRIVATE log android)
    target_link_options(noah PRIVATE "-Wl,-z,max-page-size=16384")
else()
    add_executable(noah
        src/main.cpp
    )
    if(WIN32)
        target_sources(noah PRIVATE "${NOAH_ICON_RC}")
        set_source_files_properties("${NOAH_ICON_RC}" PROPERTIES
            OBJECT_DEPENDS "${NOAH_ICON_ICO}")
    endif()
    set_target_properties(noah PROPERTIES OUTPUT_NAME NOAH)
endif()
target_link_libraries(noah PRIVATE
    noah_game
    noah_render
    noah_platform
)

if(MSVC)
    target_compile_options(noah_platform PRIVATE /W4)
    target_compile_options(noah_render PRIVATE /W4)
    target_compile_options(noah PRIVATE /W4)
else()
    target_compile_options(noah_platform PRIVATE -w)
    target_compile_options(noah_render PRIVATE -w)
    target_compile_options(noah PRIVATE -w)
    # Legacy game code is still being modernized; keep warnings quiet on noah_game for now.
    target_compile_options(noah_game PRIVATE -w)
endif()

if(MINGW)
    target_link_libraries(noah PRIVATE winmm -static-libgcc -static-libstdc++ -Wl,-Bstatic,--whole-archive -lwinpthread -Wl,--no-whole-archive,-Bdynamic)
endif()
