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
#include <cstdio>
#include <cstring>
#include <string>
#include <typeinfo>

static void RunGame() {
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

    g_sceneManager.Run(std::string("logo"));

    g_itemTable.Clear();
    g_magicTable.Free();
    g_skillTable.Free();
    g_monsterTable.Free();
    g_menuTable.Clear();
    g_sceneManager.Clear();
}

static void MountGamePaks(const std::string& baseDir) {
    MountPak((baseDir + "data.pak").c_str());
    MountPak((baseDir + "music.pak").c_str());
    for (int i = 20; i <= 99; ++i) {
        char buf[32];
        std::snprintf(buf, sizeof(buf), "data%02d.pak", i);
        MountPak((baseDir + buf).c_str());
    }
}

void LoadMessages(const char* src, const char* dst);
namespace noah { void setDataDir(const std::string& dir); }

int main(int argc, char** argv) {
    bool smokeTest = false;
    std::string dataDir;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--smoke-test") == 0) {
            smokeTest = true;
        } else if (std::strcmp(argv[i], "--data-dir") == 0 && i + 1 < argc) {
            dataDir = argv[++i];
            if (!dataDir.empty() && dataDir.back() != '/' && dataDir.back() != '\\')
                dataDir.push_back('/');
        }
    }

    if (smokeTest) {
        std::printf("NOAH smoke test OK\n");
        return 0;
    }

    noah::WindowConfig cfg;
    cfg.title = "NOAH - Arcturus";
    cfg.width = 640;
    cfg.height = 480;
    cfg.vsync = true;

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
            // Check CWD first; if no data.pak in CWD, fall back to executable directory.
            FILE* f = std::fopen("data.pak", "rb");
            if (f) {
                std::fclose(f);
            } else {
                dataDir = base;
            }
        }
    }

    noah::setDataDir(dataDir);
    MountGamePaks(dataDir);

    // Load Japan DVD message table & original bitmap fonts.
    LoadMessages("message_kr.txt", "message_jp.txt");
    LoadDoubleByteFont("font\\arcjapan1.dat");
    LoadSingleByteFont("arcfonte.dat");

    DDSURFACEDESC2 sd{};
    sd.dwWidth = static_cast<DWORD>(cfg.width);
    sd.dwHeight = static_cast<DWORD>(cfg.height);
    sd.ddpfPixelFormat.dwRGBBitCount = 16;
    g_h.Init(nullptr, nullptr, nullptr, &sd, D3DFW_BACKBUFFER | D3DFW_ZBUFFER);

    SetCurrentDir(g_basePath);
    SetFrameRate(60);
    g_mouse.Create();
    InitDirectSound();

    RunGame();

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
