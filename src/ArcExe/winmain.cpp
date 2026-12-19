// winmain.cpp - WinMain, the registry settings, and RunGame, which loads
// the game data and runs the scene loop.
//
// The whole game runs inside RunGame (g_sceneManager.Run); everything
// WinMain does after that call is shutdown.

#include "Common.h"
#include <io.h>
#include <typeinfo>
#include <ddraw.h>
#include "App.h"
#include "DataFile.h"
#include "UI.h"
#include "Input.h"
#include "Controller.h"
#include "Sprite.h"
#include "Texture.h"
#include "TgaTexture.h"
#include "Device.h"
#include "DispBmp.h"
#include "D3DEnum.h"
#include "ResMgr.h"
#include "Music.h"
#include "Wave.h"
#include "TextRes.h"
#include "Scrap.h"
#include "Item.h"
#include "Session.h"
#include "SceneManager.h"
#include "ArcturusFrame.h"
#include "ArcturusView.h"
#include "3dContext.h"
#include "MovieFrame.h"
#include "TitleFrame.h"
#include "GameData.h"
#include "Setup.h"

// E3 2001 is the English demo: the setup message is English there
// ("Please setting before execute game."). Limited Edition and Jewel keep
// the Korean text.
#if defined(ARC_RELEASE_E3)
#define E3_TEXT(kor, eng) (eng)
#else
#define E3_TEXT(kor, eng) (kor)
#endif

CTextRes g_shopText;            // 00E2D418 shop.txt
CTextRes g_libraryText;         // 00E2D3D8 library.txt

// The registry values, one uninitialised struct. The DVD keeps them in this order
// with an unreferenced 8-byte hole after BitPerPixel, which a run of
// separate uninitialised globals cannot give (VC6 orders those by name
// hash and 8-aligns the GUIDs). The placeholder name is one whose hash
// puts it before g_libraryText and g_shopText, as on the DVD.
CSetupValues g_setupData;
// Zero-initialised, so it is placed after the uninitialised
// .bss of this file (after g_shopText), as on the DVD.
DWORD g_setupWizard = 0;

// "Please run the configuration before you start the game." (Korean,
// EUC-KR; a key for Translate.) Each use is its own copy in .rdata.
#define TEXT_RUN_SETUP_FIRST \
    "\xb0\xd4\xc0\xd3\xc0\xbb \xbd\xc7\xc7\xe0\xc7\xcf\xb1\xe2 " \
    "\xc0\xfc\xbf\xa1 \xc8\xaf\xb0\xe6\xbc\xb3\xc1\xa4\xc0\xbb " \
    "\xb8\xd5\xc0\xfa \xc7\xd8\xc1\xd6\xbc\xbc\xbf\xe4."

// Load the data tables, register and build the scenes, and run
// the game from the logo scene. Returns when the game quits, after
// freeing the tables.
void RunGame()
{
    g_keyPad = g_pads.AddKeyPad();
    GetResMgr()->RunGlobalScript(std::string("global.ini"));

    g_magicTable.Load("diary/magic.txt");
    g_skillTable.Load("diary/skill.txt");
    g_monsterTable.Load("diary/monster.txt");
    g_itemTable.Load("diary/item.txt");

    // A scene type is a frame, a view and a context class. The scene
    // manager creates them by type_info (the class registry, see
    // Object.h).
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
    // Every other scene name (the maps) is built as a "village".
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

// Read the settings the setup program stored in the registry,
// start DirectSound and create the Direct3D device. Returns 0 (after a
// message box) when the setup has not been run or a step fails.
int ReadSetup()
{
    HKEY          hRoot;
    DWORD         cbData;
    DWORD         type;
    LONG          res;
    LONG          subRes;
    DDSURFACEDESC2 sd;
    HRESULT       hr;
    DWORD         initFlags;
    HKEY          hSub;

    // The top key only proves that the setup program has run.
    res = RegOpenKeyExA(HKEY_LOCAL_MACHINE,
                        "Software\\ProjectArcturus\\Arcturus", 0,
                        KEY_QUERY_VALUE, &hRoot);
    // BUG-START-002: the top-level registry key is closed before the open is checked.
    if (res == ERROR_SUCCESS)
    {
        RegCloseKey(hRoot);
        subRes = RegOpenKeyExA(HKEY_LOCAL_MACHINE,
                               "Software\\ProjectArcturus\\Arcturus\\Video Setup",
                               0, KEY_QUERY_VALUE, &hSub);
        if (subRes == ERROR_SUCCESS)
        {
            type = REG_DWORD;
            cbData = 4;
            RegQueryValueExA(hSub, "isFullScreenMode", 0, &type, (BYTE*)&g_setupData.fullScreen, &cbData);
            RegQueryValueExA(hSub, "isLowResTexture", 0, &type, (BYTE*)&g_setupData.lowResTexture, &cbData);
            RegQueryValueExA(hSub, "isLowResSprite", 0, &type, (BYTE*)&g_setupData.lowResSprite, &cbData);
            RegQueryValueExA(hSub, "useCompressedTexture", 0, &type, (BYTE*)&g_setupData.compressedTexture, &cbData);
            RegQueryValueExA(hSub, "Width", 0, &type, (BYTE*)&g_setupData.width, &cbData);
            RegQueryValueExA(hSub, "Height", 0, &type, (BYTE*)&g_setupData.height, &cbData);
            RegQueryValueExA(hSub, "BitPerPixel", 0, &type, (BYTE*)&g_setupData.bitsPerPixel, &cbData);
            RegQueryValueExA(hSub, "FrameSkip", 0, &type, (BYTE*)&g_setupData.frameSkip, &cbData);
            RegQueryValueExA(hSub, "zBufferSort", 0, &type, (BYTE*)&g_setupData.zBufferSort, &cbData);
            RegQueryValueExA(hSub, "wFogRender", 0, &type, (BYTE*)&g_setupData.fogRender, &cbData);
            RegQueryValueExA(hSub, "Filtering", 0, &type, (BYTE*)&g_setupData.filtering, &cbData);
            RegQueryValueExA(hSub, "SprFiltering", 0, &type, (BYTE*)&g_setupData.sprFiltering, &cbData);
            RegQueryValueExA(hSub, "TexelShift", 0, &type, (BYTE*)&g_setupData.texelShift, &cbData);
            RegQueryValueExA(hSub, "SingleDecal", 0, &type, (BYTE*)&g_setupData.singleDecal, &cbData);
            if (RegQueryValueExA(hSub, "SetWizard", 0, &type, (BYTE*)&g_setupWizard, &cbData))
                g_setupWizard = 0;

            type = REG_SZ;
            cbData = 0x28;
            RegQueryValueExA(hSub, "DeviceName", 0, &type, (BYTE*)g_setupData.deviceName, &cbData);
            type = REG_BINARY;
            cbData = sizeof(GUID);
            RegQueryValueExA(hSub, "GuidDevice", 0, &type, (BYTE*)&g_setupData.guidDevice, &cbData);
            RegQueryValueExA(hSub, "GuidDriver", 0, &type, (BYTE*)&g_setupData.guidDriver, &cbData);
            RegCloseKey(hSub);
        }
        else
        {
#if defined(ARC_FAMILY_2001)
            // The 2001 family passes the text to MessageBoxA as it is.
            MessageBoxA(NULL, E3_TEXT(TEXT_RUN_SETUP_FIRST, "Please setting before execute game."), "", MB_OK);
#else
            MessageBoxA(NULL, Translate(TEXT_RUN_SETUP_FIRST), "", MB_OK);
#endif
            return 0;
        }

        subRes = RegOpenKeyExA(HKEY_LOCAL_MACHINE,
                               "Software\\ProjectArcturus\\Arcturus\\Sound Setup",
                               0, KEY_QUERY_VALUE, &hSub);
        if (subRes == ERROR_SUCCESS)
        {
            type = REG_DWORD;
            cbData = 4;
            RegQueryValueExA(hSub, "Use3dSound", 0, &type, (BYTE*)&g_setupData.use3dSound, &cbData);
            RegQueryValueExA(hSub, "SoundDriver", 0, &type, (BYTE*)&g_setupData.soundDriver, &cbData);
            RegQueryValueExA(hSub, "SoundOutPut", 0, &type, (BYTE*)&g_setupData.soundOutput, &cbData);
            RegQueryValueExA(hSub, "UseSound", 0, &type, (BYTE*)&g_setupData.useSound, &cbData);
            RegCloseKey(hSub);
        }
        else
        {
#if defined(ARC_FAMILY_2001)
            // The 2001 family passes the text to MessageBoxA as it is.
            MessageBoxA(NULL, E3_TEXT(TEXT_RUN_SETUP_FIRST, "Please setting before execute game."), "", MB_OK);
#else
            MessageBoxA(NULL, Translate(TEXT_RUN_SETUP_FIRST), "", MB_OK);
#endif
            return 0;
        }

        g_useSound = g_setupData.useSound;
        if (!InitDirectSound())
        {
            ShowError("Audio System Init Failed");
            return 0;
        }

        initFlags = 6;
        if (g_setupData.fullScreen)
            initFlags |= 1;
        sd.dwWidth = g_setupData.width;
        sd.dwHeight = g_setupData.height;
        sd.ddpfPixelFormat.dwRGBBitCount = g_setupData.bitsPerPixel;
        sd.dwRefreshRate = 0;

        g_zBufferSort = g_setupData.zBufferSort;
        g_fogRender = g_setupData.fogRender;
        g_j = g_setupData.lowResTexture;
        g_k = g_setupData.lowResSprite;
        g_l = g_setupData.compressedTexture;
        g_m = 1 - g_setupData.filtering;
        g_n = 1 - g_setupData.sprFiltering;
        g_o = g_setupData.singleDecal;
        if (g_setupData.texelShift)
            g_texelOffset = 0.5f;
        else
            g_texelOffset = 0.0f;

        hr = g_h.Init(g_hWnd, &g_setupData.guidDriver, &g_setupData.guidDevice,
                           &sd, initFlags);
        if (FAILED(hr))
        {
            ShowError("Cannot init d3d!");
            return 0;
        }
        return 1;
    }
    else
    {
#if defined(ARC_FAMILY_2001)
        // The 2001 family passes the text to MessageBoxA as it is.
        MessageBoxA(NULL, E3_TEXT(TEXT_RUN_SETUP_FIRST, "Please setting before execute game."), "", MB_OK);
#else
        MessageBoxA(NULL, Translate(TEXT_RUN_SETUP_FIRST), "", MB_OK);
#endif
        return 0;
    }
}

// The program entry after the C runtime start-up.
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                   LPSTR lpCmdLine, int nCmdShow)
{
    int   i;
    char* pCmd;
    char  pakName[260];
    char  exeDir[260];
#if defined(ARC_RELEASE_E3)
    char  outDir[128];

    // E3 2001: the switch "-out <folder>" turns on the file dump of the
    // VFS (vfs.cpp).
    pCmd = strstr(GetCommandLineA(), "-out");
    if (pCmd)
    {
        sscanf(pCmd + 5, "%s", outDir);
        SetOutDir(outDir);
    }
#endif

    if (!InitWindow(hInstance, nCmdShow))
        return 0;

    // The program path is the first word of the command line, in quotes
    // when it contains spaces.
    // Bug: no closing quote makes strchr return NULL and the
    // copy length huge.
    pCmd = GetCommandLineA();
    if (*pCmd == '"')
    {
        // BUG-START-003: a quoted command line without a closing quote, or a long path, overruns exeDir.
        char* endq = strchr(pCmd + 1, '"');
        size_t len = endq ? (size_t)(endq - (pCmd + 1)) : strlen(pCmd + 1);
        if (len >= sizeof(exeDir))
            len = sizeof(exeDir) - 1;
        memcpy(exeDir, pCmd + 1, len);
        exeDir[len] = 0;
    }
    else
    {
        sscanf(pCmd, "%259s", exeDir);
    }
    // Cut the file name to keep the folder ...
    if (strrchr(exeDir, '\\'))
        strcpy(strrchr(exeDir, '\\') + 1, "");
    // BUG-START-001: the executable's folder is computed and then thrown away.
    // The 2001 family keeps the folder, so the paks are opened from it.

    sprintf(pakName, "%s%s", exeDir, "data.pak");
    MountPak(pakName);
#if !defined(ARC_RELEASE_LIMITED)
    // Limited Edition plays its music from CD audio (audio_dialog.cpp),
    // so it does not mount music.pak.
    sprintf(pakName, "%s%s", exeDir, "music.pak");
    MountPak(pakName);
#endif
    // Optional extra archives data20.pak ... data99.pak.
    for (i = 20; i <= 99; i++)
    {
        sprintf(pakName, "%sdata%2d.pak", exeDir, i);
        if (!access(pakName, 0))
            MountPak(pakName);
    }

#if defined(ARC_FAMILY_2001)
    // The 2001 family loads the fonts later, after SetFrameRate (see below).
#elif defined(ARC_RELEASE_ROTP)
    // RotP loads the fonts here without loading the message files.
    // Fonts are font\arcfont1.dat, arcfonth.dat, and arcfonte.dat.
    LoadDoubleByteFont("font\\arcfont1.dat");
    LoadHanjaFont("arcfonth.dat");
    LoadSingleByteFont("arcfonte.dat");
#elif defined(ARC_RELEASE_CHINA)
    // China loads message_ch.txt and its own Chinese font.
    LoadMessages("message_kr.txt", "message_ch.txt");
    LoadDoubleByteFont("font\\arcchinaSM1.dat");
    LoadSingleByteFont("arcfonte.dat");
#else
    LoadMessages("message_kr.txt", "message_jp.txt");
    LoadDoubleByteFont("font\\arcjapan1.dat");
    LoadSingleByteFont("arcfonte.dat");
#endif

    if (!ReadSetup())
        return 0;

    if (g_o)
        g_sharedDecal.Create(0x100, 0x100, -1);
    SetCurrentDir(g_basePath);
    SetFrameRate(60);
#if defined(ARC_FAMILY_2001)
    // The 2001 family loads the three fonts right after SetFrameRate(60),
    // before SetFocus, and does not load the message files.
    LoadDoubleByteFont("font\\arcfont1.dat");
    LoadHanjaFont("arcfonth.dat");
    LoadSingleByteFont("arcfonte.dat");
#endif
    SetFocus(g_hWnd);
    ShowCursor(FALSE);
    g_mouse.Create();

    RunGame();

    // Shutdown.
    StopMusic();
    g_dispBmp.Release();
    GetResMgr()->FreeAll();
    if (g_o)
        g_sharedDecal.Release();
    g_textures.DeleteAll();
    g_tgaTextures.DeleteAll();
    g_h.Release();
    D3DEnum_FreeResources();
    ReleaseDirectSound();
    g_mouse.Release();
    StartupHook();
    ShutdownWindow();
    return 0;
}
