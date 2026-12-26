// worldmap.cpp - the world map.
//
// The world map: the table of map locations read from worldmap.txt, the
// list of locations the story has made visible, and CWorldMapFrame, the
// scrolling 1280 x 1024 map screen where the player picks where to go.
//


#include "Common.h"
#include "platform/settings.h"
#include <strstream>
#include <set>
#include "App.h"
#include "Tokenizer.h"
#include "DataFile.h"
#include "GameData.h"
#include "TitleFrame.h"
#include "SceneManager.h"
#include "Input.h"
#include "Controller.h"
#include "RC.h"
#include "Texture.h"
#include "TgaTexture.h"
#include "ResMgr.h"
#include "ActRes.h"
#include "DispBmp.h"
#include "Session.h"

// One line of worldmap.txt, 0x5C bytes. The line is
//   name x y map startX startZ cameraAngle facing nameBmp highlightBmp type
// where x, y place the flag on the 1280 x 1024 map picture.
struct CWorldMapPoint
{
    std::string name;           // +0x00 the name AddWorldMapPoint looks up
    int         x;              // +0x10 position on the map picture
    int         y;              // +0x14
    std::string map;            // +0x18 the map to load when clicked
    int         startX;         // +0x28 where the party appears there
    int         startZ;         // +0x2C
    int         cameraAngle;    // +0x30 -> g_nextCameraAngle
    int         facing;         // +0x34 -> g_arrivalFacing
    std::string nameBmp;        // +0x38 "worldmap\..." label at the cursor
    std::string highlightBmp;   // +0x48 "worldmap\..." glow under the flag
    int         type;           // +0x58 1 flag01, 2 flag02, 3 fild
};

// Every location in worldmap.txt. There is room for 300.
CWorldMapPoint g_worldMapPoints[300];
// Precompiled-header .bss is in reverse declaration order, so these
// are declared backwards from the original's layout (count, visible
// count, visible list); s_tiles is
// defined after the registrar below for the same reason.
// The visible locations, as indices into
// g_worldMapPoints, in the order the script added them.
int g_worldMapVisible[301];
int g_worldMapVisibleCount;
// How many records LoadWorldMap read.
int g_worldMapCount;

// Read worldmap.txt into g_worldMapPoints. The result of Open
// is not checked: a missing file gives no locations.
bool __fastcall LoadWorldMap(const char* name)
{
    CTokenizer tokens;
    CDataFile file;
    file.Open(name, 0);
    int fileSize = file.Size();
    char* contents = new char[fileSize + 1];
    file.Read(contents, fileSize);
    contents[fileSize] = 0;
    file.Close();

    std::istrstream src(contents);
    g_worldMapCount = 0;
    while (src)
    {
        tokens.ReadLine(src);
        if (tokens.size())
        {
            // BUG-WMAP-001: the location loader has no bound on the 300 records.
            if (g_worldMapCount >= 300)
                break;
            g_worldMapPoints[g_worldMapCount].name = tokens[0];
            g_worldMapPoints[g_worldMapCount].x = tokens.GetInt(1);
            g_worldMapPoints[g_worldMapCount].y = tokens.GetInt(2);
            g_worldMapPoints[g_worldMapCount].map = tokens[3];
            g_worldMapPoints[g_worldMapCount].startX = tokens.GetInt(4);
            g_worldMapPoints[g_worldMapCount].startZ = tokens.GetInt(5);
            g_worldMapPoints[g_worldMapCount].cameraAngle = tokens.GetInt(6);
            g_worldMapPoints[g_worldMapCount].facing = tokens.GetInt(7);
            g_worldMapPoints[g_worldMapCount].nameBmp = "worldmap\\" + tokens[8];
            g_worldMapPoints[g_worldMapCount].highlightBmp = "worldmap\\" + tokens[9];
            g_worldMapPoints[g_worldMapCount].type = tokens.GetInt(10);
            g_worldMapCount++;
        }
    }
    // BUG-MEM-001: an array is freed with scalar delete.
    delete[] contents;
#if !defined(ARC_FAMILY_2001)
    // The 2001 family does not store NULL after the delete.
    contents = 0;
#endif
    return true;
}

// Hide every location (a new game starts with none).
void ClearWorldMapPoints()
{
    g_worldMapVisibleCount = 0;
}

// Make the location `name` visible.
bool __fastcall IsWorldMapPointVisible(int index);

void __fastcall AddWorldMapPoint(std::string name)
{
    int index = -1;
    for (int i = 0; i < g_worldMapCount; i++)
    {
        if (g_worldMapPoints[i].name == name)
        {
            index = i;
            break;
        }
    }
    if (index == -1)
    {
        ShowError("Error : Unknown worldmap name");
        ShowError(name.c_str());
        return;
    }
    // BUG-WMAP-002: addworldmappoint checks neither for a full list nor for duplicates.
    if (IsWorldMapPointVisible(index) || g_worldMapVisibleCount >= 300)
        return;
    g_worldMapVisible[g_worldMapVisibleCount] = index;
    g_worldMapVisibleCount++;
}

// True when location `index` is in the visible list. Nothing
// in the game calls it.
bool __fastcall IsWorldMapPointVisible(int index)
{
    for (int i = 0; i < g_worldMapVisibleCount; i++)
    {
        if (g_worldMapVisible[i] == index)
            return true;
    }
    return false;
}

IMPLEMENT_FACTORY(CWorldMapFrame)

// The 16 tiles of the map picture, 4 x 4 of 320 x 256 pixels.
// Defined after the registrar (see g_worldMapVisible above).
static CTexture* s_tiles[16];

CWorldMapFrame::CWorldMapFrame()
{
}

CWorldMapFrame::~CWorldMapFrame()
{
}

// A set of ints that nothing in the file uses. Its
// constructor and destructor still run at start-up and exit.
static std::set<int> s_unusedSet;

// The visible location whose flag covers the map point
// (x, y): a 43 x 33 box around the flag's position. The first match in
// list order wins.
int CWorldMapFrame::HitTest(int x, int y)
{
    for (int i = 0; i < g_worldMapVisibleCount; i++)
    {
        int idx = g_worldMapVisible[i];
        if (x < g_worldMapPoints[idx].x - 0x15)
            continue;
        if (x > g_worldMapPoints[idx].x + 0x15)
            continue;
        if (y < g_worldMapPoints[idx].y - 0x10)
            continue;
        if (y > g_worldMapPoints[idx].y + 0x10)
            continue;
        return idx;
    }
    return -1;
}

// Load the 16 map tiles and centre the view on the average
// position of the visible locations.
void CWorldMapFrame::Begin()
{
    C3dFrame::Begin();
    m_frameCount = 0;

    int i;
    for (i = 0; i < 9; i++)
    {
        char name[80];
        sprintf(name, "worldmap\\worldmap_0%d.bmp", i + 1);
        s_tiles[i] = g_textures.GetOrLoad(name, 0);
    }
    for (i = 9; i < 16; i++)
    {
        char name2[80];
        sprintf(name2, "worldmap\\worldmap_%d.bmp", i + 1);
        s_tiles[i] = g_textures.GetOrLoad(name2, 0);
    }

    int sumX = 0;
    int sumY = 0;
    for (i = 0; i < g_worldMapVisibleCount; i++)
    {
        int idx = g_worldMapVisible[i];
        sumX += g_worldMapPoints[idx].x;
        sumY += g_worldMapPoints[idx].y;
    }
    // BUG-WMAP-003: the map screen divides by zero when no location is visible.
    if (g_worldMapVisibleCount > 0)
    {
        sumX /= g_worldMapVisibleCount;
        sumY /= g_worldMapVisibleCount;
    }
    else
    {
        sumX = 640;
        sumY = 512;
    }

    m_scrollX = sumX - m_rc->m_width / 2;
    m_scrollY = sumY - m_rc->m_height / 2;
    if (m_scrollX > 0x500 - m_rc->m_width)
        m_scrollX = 0x500 - m_rc->m_width;
    if (m_scrollY > 0x400 - m_rc->m_height)
        m_scrollY = 0x400 - m_rc->m_height;
    if (m_scrollX < 0)
        m_scrollX = 0;
    if (m_scrollY < 0)
        m_scrollY = 0;
    ResetFrameTimer();
}

// The map screen. Every frame it draws the visible part of the
// map, the flags of the visible locations and the cursor; the mouse
// scrolls the map (drag it, or push the cursor against a screen edge),
// and a left click on a flag travels there. Escape asks to quit to the
// title screen.
static int s_worldMapFlagFrame = 0;

static int drawWorldMapScreen(CWorldMapFrame* self, int frame, int mx, int my)
{
    int hover = -1;
self->m_rc->Clear(1);
if (self->m_rc->BeginScene())
{
    // The 4 x 4 tiles of the map, skipping those off screen.
    // The rectangle's top is the larger y: DrawTexture puts
    // texture row 0 at rect->bottom.
    int i;
    for (i = 0; i < 4; i++)
    {
        for (int j = 0; j < 4; j++)
        {
            RECT tile;
            tile.top = i * 0x100 + 0x100 - self->m_scrollY;
            tile.bottom = i * 0x100 - self->m_scrollY;
            tile.left = j * 0x140 - self->m_scrollX;
            tile.right = j * 0x140 + 0x140 - self->m_scrollX;
            if (tile.bottom > self->m_rc->m_height)
                continue;
            if (tile.top < 0)
                continue;
            if (tile.left > self->m_rc->m_width)
                continue;
            if (tile.right < 0)
                continue;
            self->m_rc->DrawTexture(&tile, s_tiles[i * 4 + j], 1.0f,
                              0xFFFFFFFF, 1, 1);
        }
    }

    // The glow under the location the cursor is on. The
    // field locations (type 3) have none.
    hover = self->HitTest(mx + self->m_scrollX, my + self->m_scrollY);
    if (hover != -1 && g_worldMapPoints[hover].type != 3)
    {
        RECT glow;
        glow.top = g_worldMapPoints[hover].y - self->m_scrollY - 0x40;
        glow.bottom = g_worldMapPoints[hover].y - self->m_scrollY + 0x40;
        glow.left = g_worldMapPoints[hover].x - self->m_scrollX - 0x56;
        glow.right = g_worldMapPoints[hover].x - self->m_scrollX + 0x56;
        self->m_rc->DrawTexture(&glow,
            g_tgaTextures.Get(g_worldMapPoints[hover].highlightBmp.c_str()),
            1.0f, 0xFFFFFFFF, 1, 1);
    }

    // The flags. The party leader stands on the location of
    // the current map; the flag under the cursor waves.
    for (i = 0; i < g_worldMapVisibleCount; i++)
    {
        int index = g_worldMapVisible[i];
        int fildCel;            // the fild.act frame
        CActRes* act;
        int flagCel;            // the flag01/02.act frame
        CSprRes* spr;
        flagCel = 0;
        fildCel = 0;
        if (g_mapName == g_worldMapPoints[index].map)
        {
            act = (CActRes*)GetResMgr()->Get("system\\battle.act");
            spr = (CSprRes*)GetResMgr()->Get("system\\battle.spr");
            int leader = g_session.m_party[0];
            self->m_rc->DrawAct(g_worldMapPoints[index].x - self->m_scrollX,
                          g_worldMapPoints[index].y - self->m_scrollY,
                          act, spr, leader + 6, 0, 0.6f, 0,
                          0xFFFFFFFF, 1);
        }
        switch (g_worldMapPoints[index].type)
        {
        case 1:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            // China and the 2001 family use the Korean file names.
            act = (CActRes*)GetResMgr()->Get("\xb1\xea\xb9\xdf" "01.act");
            spr = (CSprRes*)GetResMgr()->Get("\xb1\xea\xb9\xdf" "01.spr");
#else
            act = (CActRes*)GetResMgr()->Get("flag01.act");
            spr = (CSprRes*)GetResMgr()->Get("flag01.spr");
#endif
            if (index == hover)
                flagCel = (frame / 5) % act->GetFrameCount(0);
            self->m_rc->DrawAct(g_worldMapPoints[index].x - self->m_scrollX,
                          g_worldMapPoints[index].y - self->m_scrollY,
                          act, spr, 0, flagCel, 1.0f, 0,
                          0xFFFFFFFF, 1);
            break;
        case 2:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            // China and the 2001 family use the Korean file names.
            act = (CActRes*)GetResMgr()->Get("\xb1\xea\xb9\xdf" "02.act");
            spr = (CSprRes*)GetResMgr()->Get("\xb1\xea\xb9\xdf" "02.spr");
#else
            act = (CActRes*)GetResMgr()->Get("flag02.act");
            spr = (CSprRes*)GetResMgr()->Get("flag02.spr");
#endif
            if (index == hover)
                flagCel = (frame / 5) % act->GetFrameCount(0);
            self->m_rc->DrawAct(g_worldMapPoints[index].x - self->m_scrollX,
                          g_worldMapPoints[index].y - self->m_scrollY,
                          act, spr, 0, flagCel, 1.0f, 0,
                          0xFFFFFFFF, 1);
            break;
        case 3:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            // China and the 2001 family use the Korean file names.
            act = (CActRes*)GetResMgr()->Get("\xc7\xca\xb5\xe5.act");
            spr = (CSprRes*)GetResMgr()->Get("\xc7\xca\xb5\xe5.spr");
#else
            act = (CActRes*)GetResMgr()->Get("fild.act");
            spr = (CSprRes*)GetResMgr()->Get("fild.spr");
#endif
            if (index == hover)
                fildCel = (frame / 6) % act->GetFrameCount(0);
            self->m_rc->DrawAct(g_worldMapPoints[index].x - self->m_scrollX,
                          g_worldMapPoints[index].y - self->m_scrollY,
                          act, spr, 0, fildCel, 1.0f, 0,
                          0xFFFFFFFF, 1);
            break;
        default:
            // "It dies": an unknown type shows a message box
            // every frame.
            ShowError("\xc1\xd7\xb4\xc2\xb4\xd9");
        }
    }

    self->m_rc->DrawAct(mx, my,
                  (CActRes*)GetResMgr()->Get("system\\cursors.act"),
                  (CSprRes*)GetResMgr()->Get("system\\cursors.spr"),
                  2, 0, 1.0f, 0, 0xFFFFFFFF, 1);

    // The location's name label next to the cursor.
    if (hover != -1 && g_worldMapPoints[hover].type != 3)
    {
        RECT label;
        label.top = my - 0x40;
        label.bottom = my + 0x40;
        label.left = mx;
        label.right = mx + 0x80;
        self->m_rc->DrawTexture(&label,
            g_tgaTextures.Get(g_worldMapPoints[hover].nameBmp.c_str()),
            1.0f, 0xFFFFFFFF, 1, 1);
    }
    if (!noah::settings::redrawingBackground)
        self->CheckScreenshot();
    self->m_rc->EndScene();
}
    return hover;
}

void CWorldMapFrame::Run()
{
    // The declaration order below only fixes where VC6 puts the locals
    // on the stack; the assignments follow the original's order.
    int frame;                      // the flag animation clock
    int hover;                      // the location under the cursor
    int lastCurX;                   // the cursor position of the last frame
    int spare;                      // set to 0 and never read
    int lastCurY;
    int drag;                       // 1 while the left button drags the map
    frame = 0;
    drag = 0;
    spare = 0;
    hover = -1;
    lastCurX = g_mouse.GetX();
    lastCurY = g_mouse.GetY();

    while (m_running && !g_quit)
    {
        m_frameCount++;
        PumpMessages();
        g_pads.Update();
        g_mouse.Poll();
        if (IsActionDown(ACTION_CANCEL) && ConfirmQuit() == IDYES)
        {
            g_sceneManager.ChangeScene(std::string("title"));
            return;
        }

        int mx = g_mouse.GetX();
        int my = g_mouse.GetY();
        if (noah::settings::redrawingBackground || WaitFrame())
        {
            hover = drawWorldMapScreen(this, frame, mx, my);
            if (!noah::settings::redrawingBackground)
            {
                s_worldMapFlagFrame = frame;
                noah::settings::noteBackgroundScreen(noah::settings::BackgroundScreen::WorldMap);
                m_rc->Present();
            }
        }

        switch (g_mouse.GetLeftButton())
        {
        case 1:
            // Pressed. On empty map, or on a type 2 flag, it starts a
            // drag. On any other location it travels there: the record
            // gives the arrival position and angles, and y -1.0 puts the
            // party on the ground.
            if (hover == -1)
            {
                drag = 1;
            }
            else
            {
                if (g_worldMapPoints[hover].type == 2)
                {
                    drag = 1;
                    break;
                }
                g_partyX = (float)g_worldMapPoints[hover].startX;
                g_partyZ = (float)g_worldMapPoints[hover].startZ;
                g_partyY = -1.0f;
                g_arrivalFacing = (float)g_worldMapPoints[hover].facing;
                g_nextCameraAngle = (float)g_worldMapPoints[hover].cameraAngle;
                g_sceneManager.ChangeScene(g_worldMapPoints[hover].map);
            }
            break;
        case 0:
        case 3:
            drag = 0;
            break;
        }

        if (drag)
        {
            m_scrollX += lastCurX - mx;
            m_scrollY += lastCurY - my;
        }
        else
        {
            if (mx == 0)
                m_scrollX -= 4;
            else if (mx == m_rc->m_width - 1)
                m_scrollX += 4;
            if (my == 0)
                m_scrollY -= 4;
            else if (my == m_rc->m_height - 1)
                m_scrollY += 4;
        }
        if (m_scrollX > 0x500 - m_rc->m_width)
            m_scrollX = 0x500 - m_rc->m_width;
        if (m_scrollY > 0x400 - m_rc->m_height)
            m_scrollY = 0x400 - m_rc->m_height;
        if (m_scrollX < 0)
            m_scrollX = 0;
        if (m_scrollY < 0)
            m_scrollY = 0;
        lastCurX = mx;
        lastCurY = my;
        frame++;
    }
}

void CWorldMapFrame::CheckScreenshot()
{
    m_rc->CheckScreenshotKey();
}

// Free the 16 map tiles.
void CWorldMapFrame::End()
{
    for (int i = 0; i < 16; i++)
        g_textures.Destroy(s_tiles[i]);
    // BUG-WMAP-004: leaving the map screen does not call C3dFrame::End.
    C3dFrame::End();
}

// The "quit the game?" picture with its two buttons, the same
// code as CArcturusFrame::ConfirmQuit. It
// returns IDYES or IDNO. The button positions are in 640 x 480 picture
// pixels. A button press counts only after the action buttons have
// been let go, so the key that opened the dialog does not answer it.
struct CQuitButton
{
    int left;
    int top;
    int right;
    int bottom;
    int value;                      // 1 yes, 0 no
};

int CWorldMapFrame::ConfirmQuit()
{
    CRes* quitRes = GetResMgr()->Get("quitgame.bmp");
    int oldFog = 0;
    g_dispBmp.Load((CBitmapRes*)quitRes);
    int choice = IDYES;
    int holding = 1;
    if (g_fogEnabled)
    {
        oldFog = 1;
        m_rc->SetFog(0);
    }
    CQuitButton buttons[2] =
    {
        { 446, 361, 489, 394, 1 },
        { 503, 363, 558, 391, 0 },
    };
    while (!g_quit)
    {
        int mx = g_mouse.GetX();
        int my = g_mouse.GetY();
        if (!holding && g_mouse.GetLeftButton() == 1)
        {
            int i;
            for (i = 0; i < sizeof(buttons) / sizeof(buttons[0]); i++)
            {
                if (buttons[i].left <= mx * 640 / m_rc->m_width &&
                    buttons[i].right >= mx * 640 / m_rc->m_width &&
                    buttons[i].top <= my * 480 / m_rc->m_height &&
                    buttons[i].bottom >= my * 480 / m_rc->m_height)
                    break;
            }
            if (i != 2)
            {
                GetResMgr()->Free(quitRes);
                ResetFrameTimer();
                choice = buttons[i].value;
                break;
            }
        }
        holding = (g_keyPad->GetButton(4) == 1 || g_keyPad->GetButton(5) == 1);
        PumpMessages();
        g_mouse.Poll();
        g_pads.Update();
        g_dispBmp.Draw();
        m_rc->ApplyFog();
        if (m_rc->BeginScene())
        {
            DrawCursor(m_rc, mx, my);
            m_rc->EndScene();
        }
        if (m_rc->Lock())
            m_rc->Unlock();
        if (!noah::settings::redrawingBackground)
        {
            noah::settings::noteBackgroundScreen(noah::settings::BackgroundScreen::WorldMapQuit);
            m_rc->Present();
        }
    }
    m_rc->SetFog(oldFog);
    return choice ? IDYES : IDNO;
}

void redrawWorldMapBackground(CWorldMapFrame* frame)
{
    drawWorldMapScreen(frame, s_worldMapFlagFrame, g_mouse.GetX(), g_mouse.GetY());
}
