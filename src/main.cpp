#define NOAH_NO_STDIO_WRAP
#include "Common.h"
#include "App.h"
#include "DataFile.h"
#include "Device.h"
#include "DispBmp.h"
#include "GameData.h"
#include "Input.h"
#include "Controller.h"
#include "Item.h"
#include "MenuTable.h"
#include "MovieFrame.h"
#include "Music.h"
#include "ResMgr.h"
#include "SceneManager.h"
#include "Scrap.h"
#include "Session.h"
#include "Setup.h"
#include "Sprite.h"
#include "TextRes.h"
#include "Texture.h"
#include "TgaTexture.h"
#include "TitleFrame.h"
#include "Wave.h"
#include "ArcturusFrame.h"
#include "ArcturusView.h"
#include "3dContext.h"
#include "platform/platform.h"
#include "render/renderer.h"

#include <SDL3/SDL.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <typeinfo>
#include <vector>

void LoadMessages(const char* src, const char* dst);
namespace noah {
void setDataDir(const std::string& dir);
namespace audio {
void setMusicEnabled(bool en);
void setSfxVolume(float v);
void setMusicVolume(float v);
} // namespace audio
} // namespace noah

static void PrintUsage(const char* prog) {
    std::printf(
        "Usage: %s [options]\n"
        "\n"
        "Paths & Mods:\n"
        "  --data-dir <dir>       Directory containing data.pak, music.pak, movie/\n"
        "  --mod <pak>            Mount an extra .pak override (repeatable)\n"
        "\n"
        "Display:\n"
        "  --fullscreen, -f       Start in fullscreen mode (Alt+Enter or F11 toggles)\n"
        "  --windowed             Start in windowed mode (default)\n"
        "  --width <px>           Initial window width (default: 640)\n"
        "  --height <px>          Initial window height (default: 480)\n"
        "  --scale <n>            Multiply 640x480 by n (e.g. --scale 2 -> 1280x960)\n"
        "  --vsync / --no-vsync   Enable or disable VSync (default: on)\n"
        "  --fps <n>              Target frame rate cap (default: 60)\n"
        "\n"
        "Audio:\n"
        "  --no-sound             Disable sound effects\n"
        "  --no-music             Disable background music\n"
        "  --mute                 Disable both sound effects and music\n"
        "  --sfx-volume <0-100>   Sound effects volume percent (default: 100)\n"
        "  --music-volume <0-100> Music volume percent (default: 100)\n"
        "\n"
        "Startup & Edition:\n"
        "  --skip-intro           Skip logo and intro movie, jump to title screen\n"
        "  --skip-logo            Skip logo screen, start at intro movie\n"
        "  --edition <name>       Runtime font/message set: jp-dvd (default), jp-cd,\n"
        "                         rotp, kr-limited, kr-jewel, cn\n"
        "  --smoke-test           Verify build/link and exit\n"
        "  --help, -h             Show this help message\n",
        prog ? prog : "noah");
}

static void RunGame(const std::string& startScene) {
    g_keyPad = g_pads.AddKeyPad();
    GetResMgr()->RunGlobalScript(std::string("global.ini"));

    g_magicTable.Load("diary/magic.txt");
    g_skillTable.Load("diary/skill.txt");
    g_monsterTable.Load("diary/monster.txt");
    g_itemTable.Load("diary/item.txt");

    g_sceneManager.Register(std::string("village"), &typeid(CArcturusFrame),
                            &typeid(CArcturusView), &typeid(CArcturusContext));
    g_sceneManager.Register(std::string("title"), &typeid(CTitleFrame),
                            &typeid(C3dView), &typeid(C3dContext));
    g_sceneManager.Register(std::string("logo"), &typeid(CLogoFrame),
                            &typeid(C3dView), &typeid(C3dContext));
    g_sceneManager.Register(std::string("movie"), &typeid(CMovieFrame),
                            &typeid(C3dView), &typeid(C3dContext));
    g_sceneManager.Register(std::string("worldmap"), &typeid(CWorldMapFrame),
                            &typeid(C3dView), &typeid(C3dContext));

    g_sceneManager.Build(std::string("title"), std::string("title"));
    g_sceneManager.Build(std::string("worldmap"), std::string("worldmap"));
    g_sceneManager.Build(std::string("logo"), std::string("logo"));
    g_sceneManager.Build(std::string("movie"), std::string("movie"));
    g_sceneManager.SetDefaultType(std::string("village"));

    g_scrapDict.Load("diary/");
    g_shopText.Load("shop.txt");
    g_libraryText.Load("library.txt");

    g_session.NewGame();
    g_session.SetDefaultKeys();
    g_menuTable.Build();
    LoadWorldMap("worldmap.txt");
    ClearWorldMapPoints();

    g_sceneManager.Run(startScene);

    g_itemTable.Clear();
    g_magicTable.Free();
    g_skillTable.Free();
    g_monsterTable.Free();
    g_menuTable.Clear();
    g_sceneManager.Clear();
}

static void MountGamePaks(const std::string& baseDir, const std::vector<std::string>& mods) {
    MountPak((baseDir + "data.pak").c_str());
    MountPak((baseDir + "music.pak").c_str());
    for (int i = 20; i <= 99; ++i) {
        char buf[32];
        std::snprintf(buf, sizeof(buf), "data%02d.pak", i);
        MountPak((baseDir + buf).c_str());
    }
    for (const auto& mod : mods) {
        MountPak(mod.c_str());
    }
}

static void LoadEditionResources(const std::string& edition) {
    if (edition == "rotp" || edition == "kr-limited" || edition == "kr-jewel" || edition == "kr") {
        LoadDoubleByteFont("font\\arcfont1.dat");
        LoadSingleByteFont("arcfonte.dat");
    } else if (edition == "cn" || edition == "china") {
        LoadMessages("message_kr.txt", "message_ch.txt");
        LoadDoubleByteFont("font\\arcchinaSM1.dat");
        LoadSingleByteFont("arcfonte.dat");
    } else {
        // Default: Japan DVD / Japan CD
        LoadMessages("message_kr.txt", "message_jp.txt");
        LoadDoubleByteFont("font\\arcjapan1.dat");
        LoadSingleByteFont("arcfonte.dat");
    }
}

int main(int argc, char** argv) {
    bool smokeTest = false;
    std::string dataDir;
    std::vector<std::string> mods;
    std::string startScene = "logo";
    std::string edition = "jp-dvd";

    noah::WindowConfig cfg;
    cfg.title = "NOAH - Arcturus";
    cfg.width = 640;
    cfg.height = 480;
    cfg.fullscreen = false;
    cfg.vsync = true;

    int targetFps = 60;
    bool enableSound = true;
    bool enableMusic = true;
    float sfxVolume = 1.0f;
    float musicVolume = 1.0f;

    for (int i = 1; i < argc; ++i) {
        const char* arg = argv[i];
        if (std::strcmp(arg, "--help") == 0 || std::strcmp(arg, "-h") == 0) {
            PrintUsage(argv[0]);
            return 0;
        } else if (std::strcmp(arg, "--smoke-test") == 0) {
            smokeTest = true;
        } else if (std::strcmp(arg, "--data-dir") == 0 && i + 1 < argc) {
            dataDir = argv[++i];
            if (!dataDir.empty() && dataDir.back() != '/' && dataDir.back() != '\\')
                dataDir.push_back('/');
        } else if (std::strcmp(arg, "--mod") == 0 && i + 1 < argc) {
            mods.emplace_back(argv[++i]);
        } else if (std::strcmp(arg, "--fullscreen") == 0 || std::strcmp(arg, "-f") == 0) {
            cfg.fullscreen = true;
        } else if (std::strcmp(arg, "--windowed") == 0) {
            cfg.fullscreen = false;
        } else if (std::strcmp(arg, "--width") == 0 && i + 1 < argc) {
            cfg.width = std::max(320, std::atoi(argv[++i]));
        } else if (std::strcmp(arg, "--height") == 0 && i + 1 < argc) {
            cfg.height = std::max(240, std::atoi(argv[++i]));
        } else if (std::strcmp(arg, "--scale") == 0 && i + 1 < argc) {
            int s = std::clamp(std::atoi(argv[++i]), 1, 8);
            cfg.width = 640 * s;
            cfg.height = 480 * s;
        } else if (std::strcmp(arg, "--vsync") == 0) {
            cfg.vsync = true;
        } else if (std::strcmp(arg, "--no-vsync") == 0) {
            cfg.vsync = false;
        } else if (std::strcmp(arg, "--fps") == 0 && i + 1 < argc) {
            targetFps = std::clamp(std::atoi(argv[++i]), 15, 240);
        } else if (std::strcmp(arg, "--no-sound") == 0) {
            enableSound = false;
        } else if (std::strcmp(arg, "--no-music") == 0) {
            enableMusic = false;
        } else if (std::strcmp(arg, "--mute") == 0) {
            enableSound = false;
            enableMusic = false;
        } else if (std::strcmp(arg, "--sfx-volume") == 0 && i + 1 < argc) {
            sfxVolume = std::clamp(std::atoi(argv[++i]), 0, 100) / 100.0f;
        } else if (std::strcmp(arg, "--music-volume") == 0 && i + 1 < argc) {
            musicVolume = std::clamp(std::atoi(argv[++i]), 0, 100) / 100.0f;
        } else if (std::strcmp(arg, "--skip-intro") == 0) {
            startScene = "title";
        } else if (std::strcmp(arg, "--skip-logo") == 0) {
            startScene = "movie";
        } else if (std::strcmp(arg, "--edition") == 0 && i + 1 < argc) {
            edition = argv[++i];
        } else {
            std::fprintf(stderr, "Unknown option: %s (use --help for usage)\n", arg);
            return 1;
        }
    }

    if (smokeTest) {
        std::printf("NOAH smoke test OK\n");
        return 0;
    }

    noah::Platform platform;
    if (!platform.Init(cfg)) {
        std::fprintf(stderr, "Failed to initialize SDL3 platform.\n");
        return 1;
    }

    noah::Renderer renderer;
    if (!renderer.Init(cfg.width, cfg.height)) {
        std::fprintf(stderr, "Failed to initialize OpenGL renderer.\n");
        platform.Shutdown();
        return 1;
    }

    // Look for data.pak in --data-dir, current working directory, or executable directory.
    if (dataDir.empty()) {
        if (const char* base = SDL_GetBasePath()) {
            FILE* f = std::fopen("data.pak", "rb");
            if (f) {
                std::fclose(f);
            } else {
                dataDir = base;
            }
        }
    }

    noah::setDataDir(dataDir);
    MountGamePaks(dataDir, mods);
    LoadEditionResources(edition);

    DDSURFACEDESC2 sd{};
    sd.dwWidth = 640;
    sd.dwHeight = 480;
    sd.ddpfPixelFormat.dwRGBBitCount = 16;
    g_h.Init(nullptr, nullptr, nullptr, &sd, D3DFW_BACKBUFFER | D3DFW_ZBUFFER);

    SetCurrentDir(g_basePath);
    SetFrameRate(targetFps);
    g_mouse.Create();

    g_useSound = enableSound ? 1 : 0;
    noah::audio::setMusicEnabled(enableMusic);
    noah::audio::setSfxVolume(sfxVolume);
    noah::audio::setMusicVolume(musicVolume);
    if (enableSound || enableMusic) {
        InitDirectSound();
    }

    RunGame(startScene);

    StopMusic();
    ReleaseDirectSound();
    g_dispBmp.Release();
    GetResMgr()->FreeAll();
    g_textures.DeleteAll();
    g_tgaTextures.DeleteAll();
    g_h.Release();
    g_mouse.Release();

    platform.Shutdown();
    return 0;
}
