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
#include "platform/settings.h"
#include "platform/edition.h"
#include "platform/crash_handler.h"
#include "render/renderer.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_dialog.h>
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <typeinfo>
#include <vector>

void LoadMessages(const char* src, const char* dst);
void __fastcall LoadHanjaFont(const char* name);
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
        "  --windowed             Start in windowed mode\n"
        "  --width <px>           Initial window width (default: 800)\n"
        "  --height <px>          Initial window height (default: 600)\n"
        "  --scale <n>            Multiply 640x480 by n (e.g. --scale 2 -> 1280x960)\n"
        "  --aspect <ratio>       Aspect ratio: 4:3 (default), 16:9\n"
        "  --ui-scale <n>         Whole-integer UI scale: 1, 2, 3 (default), 4\n"
        "  --filter <mode>        Texture filtering: nearest (default), linear\n"
        "  --vsync / --no-vsync   Enable or disable VSync (default: on)\n"
        "  --fps <n>              Target frame rate cap (default: 60)\n"
        "\n"
        "Audio:\n"
        "  --no-sound             Disable sound effects\n"
        "  --no-music             Disable background music\n"
        "  --mute                 Disable both sound effects and music\n"
        "  --sfx-volume <0-100>   Sound effects volume percent (default: 70)\n"
        "  --music-volume <0-100> Music volume percent (default: 70)\n"
        "\n"
        "Startup & Edition:\n"
        "  --skip-intro           Skip logo and intro movie, jump to title screen\n"
        "  --skip-logo            Skip logo screen, start at intro movie\n"
        "  --edition <name>       Runtime font/message set: jp-dvd, jp-cd,\n"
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

static void LoadEditionResources(const std::string& edition, bool editionSet, const std::string& dataDir) {
    noah::Edition chosen = noah::Edition::Japan;
    if (!editionSet) {
        chosen = noah::detectEdition(dataDir);
    } else if (edition == "rotp") {
        chosen = noah::Edition::RotP;
    } else if (edition == "kr-limited" || edition == "kr-jewel" || edition == "kr") {
        chosen = noah::Edition::Korean;
    } else if (edition == "cn" || edition == "china") {
        chosen = noah::Edition::China;
    }
    noah::setEdition(chosen);

    if (noah::editionKorean()) {
        LoadDoubleByteFont("font\\arcfont1.dat");
        LoadHanjaFont("arcfonth.dat");
        LoadSingleByteFont("arcfonte.dat");
    } else if (noah::editionChina()) {
        LoadMessages("message_kr.txt", "message_ch.txt");
        LoadDoubleByteFont("font\\arcchinaSM1.dat");
        LoadSingleByteFont("arcfonte.dat");
    } else {
        LoadMessages("message_kr.txt", "message_jp.txt");
        LoadDoubleByteFont("font\\arcjapan1.dat");
        LoadSingleByteFont("arcfonte.dat");
    }
}

#if defined(__ANDROID__)
#include <SDL3/SDL_main.h>
#include <unistd.h>

// Shared storage first, then the app's own external files directory.
static std::string findAndroidDataDir() {
    std::vector<std::string> candidates;
    candidates.push_back("/storage/emulated/0/Arcturus/");
    if (const char* ext = SDL_GetAndroidExternalStoragePath()) {
        candidates.push_back(std::string(ext) + "/");
    }
    for (;;) {
        for (const std::string& dir : candidates) {
            if (access((dir + "data.pak").c_str(), R_OK) == 0) return dir;
        }
        std::string msg = "data.pak was not found.\n\nCopy your Arcturus folder to\n" + candidates[0] +
                          "\n(allow \"All files access\" for NOAH when asked)";
        if (candidates.size() > 1) msg += "\n\nor to\n" + candidates[1];
        msg += "\n\nthen tap Retry.";
        const SDL_MessageBoxButtonData buttons[] = {
            {SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, "Retry"},
            {SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, "Quit"},
        };
        SDL_MessageBoxData box{};
        box.flags = SDL_MESSAGEBOX_WARNING;
        box.title = "NOAH: game data not found";
        box.message = msg.c_str();
        box.numbuttons = 2;
        box.buttons = buttons;
        int hit = 0;
        if (!SDL_ShowMessageBox(&box, &hit) || hit != 1) return {};
    }
}
#endif

#if !defined(__ANDROID__)
static bool fileReadable(const std::string& path) {
    FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return false;
    std::fclose(f);
    return true;
}

static std::string withTrailingSlash(std::string dir) {
    if (!dir.empty() && dir.back() != '/' && dir.back() != '\\') dir.push_back('/');
    return dir;
}

static bool dirHasDataPak(const std::string& dir) {
    if (dir.empty()) return fileReadable("data.pak");
    return fileReadable(withTrailingSlash(dir) + "data.pak");
}

static std::string directoryOfFile(const char* path) {
    if (!path || !*path) return {};
    std::string p(path);
    const auto pos = p.find_last_of("/\\");
    if (pos == std::string::npos) return {};
    return p.substr(0, pos + 1);
}

struct FolderChoice {
    std::atomic<int> state{0};
    std::string path;
};

static void SDLCALL folderChosen(void* userdata, const char* const* filelist, int) {
    auto* choice = static_cast<FolderChoice*>(userdata);
    if (!filelist) {
        choice->state.store(3, std::memory_order_release);
    } else if (!filelist[0]) {
        choice->state.store(2, std::memory_order_release);
    } else {
        choice->path = filelist[0];
        choice->state.store(1, std::memory_order_release);
    }
}

static bool askForGameFolder(SDL_Window* window, std::string& dataDir) {
    for (;;) {
        const SDL_MessageBoxButtonData buttons[] = {
            {SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, "Select folder"},
            {SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, "Quit"},
        };
        SDL_MessageBoxData box{};
        box.flags = SDL_MESSAGEBOX_WARNING;
        box.window = window;
        box.title = "NOAH";
        box.message = "data.pak was not found.\n\nSelect the folder that contains data.pak.";
        box.numbuttons = 2;
        box.buttons = buttons;
        int hit = 0;
        if (!SDL_ShowMessageBox(&box, &hit) || hit != 1) return false;

        FolderChoice choice;
        SDL_ShowOpenFolderDialog(folderChosen, &choice, window, nullptr, false);
        while (choice.state.load(std::memory_order_acquire) == 0) {
            SDL_PumpEvents();
            SDL_Delay(10);
        }
        const int state = choice.state.load(std::memory_order_acquire);
        if (state == 2) continue;
        if (state == 3) {
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "NOAH",
                "The folder picker could not be opened.\n\nStart NOAH with --data-dir pointing at the folder that contains data.pak.",
                window);
            return false;
        }
        std::string picked = withTrailingSlash(choice.path);
        if (dirHasDataPak(picked)) {
            dataDir = picked;
            return true;
        }
    }
}
#endif

int main(int argc, char** argv) {
    bool smokeTest = false;
    std::string dataDir;
    std::vector<std::string> mods;
    std::string startScene = "logo";
    std::string edition = "jp-dvd";
    bool editionSet = false;

    // Pre-scan --data-dir so noah.ini is loaded from the data directory first.
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--data-dir") == 0 && i + 1 < argc) {
            dataDir = argv[++i];
            if (!dataDir.empty() && dataDir.back() != '/' && dataDir.back() != '\\')
                dataDir.push_back('/');
        }
    }
#if defined(__ANDROID__)
    if (dataDir.empty()) {
        dataDir = findAndroidDataDir();
        if (dataDir.empty()) return 1;
    }
    if (std::freopen((dataDir + "noah-log.txt").c_str(), "w", stdout)) {
        dup2(fileno(stdout), fileno(stderr));
    }
    std::setvbuf(stdout, nullptr, _IOLBF, 0);
    std::setvbuf(stderr, nullptr, _IONBF, 0);
    chdir(dataDir.c_str());
#endif
#if !defined(__SANITIZE_ADDRESS__)
    noah::installCrashHandler();
#endif
    noah::logBuildInfo("NOAH 0.3.5");
    if (!dataDir.empty()) {
        noah::setDataDir(dataDir);
    }
    noah::settings::load();
    noah::Settings& st = noah::settings::current();
    bool cliSizeSet = false;
    bool cliAspectSet = false;

    for (int i = 1; i < argc; ++i) {
        const char* arg = argv[i];
        if (std::strcmp(arg, "--help") == 0 || std::strcmp(arg, "-h") == 0) {
            PrintUsage(argv[0]);
            return 0;
        } else if (std::strcmp(arg, "--smoke-test") == 0) {
            smokeTest = true;
        } else if (std::strcmp(arg, "--data-dir") == 0 && i + 1 < argc) {
            ++i; // already handled above
        } else if (std::strcmp(arg, "--mod") == 0 && i + 1 < argc) {
            mods.emplace_back(argv[++i]);
        } else if (std::strcmp(arg, "--fullscreen") == 0 || std::strcmp(arg, "-f") == 0) {
            st.fullscreen = true;
        } else if (std::strcmp(arg, "--windowed") == 0) {
            st.fullscreen = false;
        } else if (std::strcmp(arg, "--width") == 0 && i + 1 < argc) {
            st.windowWidth = std::max(320, std::atoi(argv[++i])); cliSizeSet = true;
        } else if (std::strcmp(arg, "--height") == 0 && i + 1 < argc) {
            st.windowHeight = std::max(240, std::atoi(argv[++i])); cliSizeSet = true;
        } else if (std::strcmp(arg, "--scale") == 0 && i + 1 < argc) {
            int sc = std::clamp(std::atoi(argv[++i]), 1, 8);
            st.windowWidth = 640 * sc;
            st.windowHeight = 480 * sc; cliSizeSet = true;
        } else if (std::strcmp(arg, "--aspect") == 0 && i + 1 < argc) {
            const char* m = argv[++i];
            if (std::strcmp(m, "16:9") == 0 || std::strcmp(m, "16x9") == 0)
                st.aspect = noah::AspectRatio::Ratio16x9;
            else
                st.aspect = noah::AspectRatio::Ratio4x3;
            cliAspectSet = true;
        } else if (std::strcmp(arg, "--ui-scale") == 0 && i + 1 < argc) {
            int sc = std::atoi(argv[++i]);
            st.uiScale = std::clamp(sc > 0 ? sc : 1, 1, 4);
        } else if (std::strcmp(arg, "--filter") == 0 && i + 1 < argc) {
            const char* m = argv[++i];
            auto fm = (std::strcmp(m, "nearest") == 0) ? noah::FilterMode::Nearest
                                                       : noah::FilterMode::Linear;
            st.textureFilter = fm;
            st.spriteFilter  = fm;
        } else if (std::strcmp(arg, "--vsync") == 0) {
            st.vsync = true;
        } else if (std::strcmp(arg, "--no-vsync") == 0) {
            st.vsync = false;
        } else if (std::strcmp(arg, "--fps") == 0 && i + 1 < argc) {
            st.fps = std::clamp(std::atoi(argv[++i]), 15, 240);
        } else if (std::strcmp(arg, "--no-sound") == 0) {
            st.soundEnabled = false;
        } else if (std::strcmp(arg, "--no-music") == 0) {
            st.musicEnabled = false;
        } else if (std::strcmp(arg, "--mute") == 0) {
            st.soundEnabled = false;
            st.musicEnabled = false;
        } else if (std::strcmp(arg, "--sfx-volume") == 0 && i + 1 < argc) {
            st.sfxVolume = std::clamp(std::atoi(argv[++i]), 0, 100);
        } else if (std::strcmp(arg, "--music-volume") == 0 && i + 1 < argc) {
            st.musicVolume = std::clamp(std::atoi(argv[++i]), 0, 100);
        } else if (std::strcmp(arg, "--skip-intro") == 0) {
            startScene = "title";
        } else if (std::strcmp(arg, "--skip-logo") == 0) {
            startScene = "movie";
        } else if (std::strcmp(arg, "--edition") == 0 && i + 1 < argc) {
            edition = argv[++i];
            editionSet = true;
        } else {
            std::fprintf(stderr, "Unknown option: %s (use --help for usage)\n", arg);
            return 1;
        }
    }

    if (cliSizeSet && !cliAspectSet) {
        st.aspect = (st.windowWidth * 3 == st.windowHeight * 4)
                        ? noah::AspectRatio::Ratio4x3
                        : noah::AspectRatio::Ratio16x9;
    }

    if (smokeTest) {
        std::printf("NOAH smoke test OK\n");
        return 0;
    }

    noah::WindowConfig cfg;
    cfg.title = "NOAH - Arcturus";
    cfg.width = st.windowWidth;
    cfg.height = st.windowHeight;
    cfg.fullscreen = st.fullscreen;
    cfg.vsync = st.vsync;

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

    // Look for data.pak in --data-dir, current working directory, executable directory,
    // or the folder containing the AppImage. Otherwise ask for the folder.
#if !defined(__ANDROID__)
    if (!dataDir.empty()) {
        if (!dirHasDataPak(dataDir) && !askForGameFolder(platform.GetWindow(), dataDir)) {
            platform.Shutdown();
            return 1;
        }
    } else if (!dirHasDataPak("")) {
        if (const char* base = SDL_GetBasePath(); base && dirHasDataPak(base)) {
            dataDir = base;
        } else if (const char* appimage = std::getenv("APPIMAGE"); appimage && dirHasDataPak(directoryOfFile(appimage))) {
            dataDir = directoryOfFile(appimage);
        } else if (!askForGameFolder(platform.GetWindow(), dataDir)) {
            platform.Shutdown();
            return 1;
        }
    }
#else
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
#endif

    noah::setDataDir(dataDir);
    MountGamePaks(dataDir, mods);
    LoadEditionResources(edition, editionSet, dataDir);
    noah::strings::load();

    DDSURFACEDESC2 sd{};
    sd.dwWidth = 640;
    sd.dwHeight = 480;
    sd.ddpfPixelFormat.dwRGBBitCount = 16;
    g_h.Init(nullptr, nullptr, nullptr, &sd, D3DFW_BACKBUFFER | D3DFW_ZBUFFER);

    SetCurrentDir(g_basePath);
    SetFrameRate(st.fps);
    g_mouse.Create();

    g_useSound = st.soundEnabled ? 1 : 0;
    noah::audio::setMusicEnabled(st.musicEnabled);
    noah::audio::setSfxVolume(st.sfxVolume / 100.0f);
    noah::audio::setMusicVolume(st.musicVolume / 100.0f);
    if (st.soundEnabled || st.musicEnabled) {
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
