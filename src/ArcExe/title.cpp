// title.cpp - the two screens before the game: CTitleFrame, the title
// menu with its load window, and CLogoFrame, the three company and
// notice pictures that run before the intro movie.
//
// The title screen has two pages. Page 0 is the menu: title.bmp, a white
// fade, the three logo textures, a dialog frame with the three entries
// (start a new game, load a game, exit to Windows), the copyright line
// and the version. Page 1 is the load window, the same UILoadMode page
// that the field's system screen uses.

#include "Common.h"
#include "App.h"
#include "TitleFrame.h"
#include "SceneManager.h"
#include "Input.h"
#include "Controller.h"
#include "RC.h"
#include "Texture.h"
#include "TgaTexture.h"
#include "ResMgr.h"
#include "BitmapRes.h"
#include "ActRes.h"
#include "Sprite.h"
#include "DispBmp.h"
#include "Music.h"
#include "DataFile.h"
#include "GameData.h"
#include "Item.h"
#include "Session.h"
#include "Setup.h"
#include "UI.h"
#include "Shop.h"
#include "platform/settings.h"

// E3 2001 is the English demo: the title menu is English there
// Other releases keep the Korean keys.
#if defined(ARC_RELEASE_E3)
#define E3_TEXT(kor, eng) (eng)
#else
#define E3_TEXT(kor, eng) (kor)
#endif

// The static registrar instance.
IMPLEMENT_FACTORY(CTitleFrame)

// The menu string pointer table. DrawMenuText only draws the first
// three strings (m_menuRows is 3). The two trailing "" entries are never
// drawn, but they are what makes the original point at two unused globals.
// The table is a member of a struct rather than a plain pointer array,
// because the original table is 8-aligned, and VC6 gives a .data section
// 8-byte alignment only when it holds a class object of 8 bytes or more.
static struct CTitleMenuText
{
    const char* item[5];
} s_menuText =
{{
    E3_TEXT("\xc3\xb3\xc0\xbd\xba\xce\xc5\xcd \xbd\xc3\xc0\xdb", "New game"),    // "처음부터 시작" ("start from the beginning")
    E3_TEXT("\xb0\xd4\xc0\xd3 \xba\xd2\xb7\xaf\xbf\xc0\xb1\xe2", "Load game"),    // "게임 불러오기" ("load a game")
    "Options",
    E3_TEXT("\xc0\xa9\xb5\xb5\xbf\xec\xb7\xce \xb3\xaa\xb0\xa8", "Exit to window"),    // "윈도우로 나감" ("exit to Windows")
    "",
}};

// Frames the up or down button has been held on the menu.
static int s_keyRepeat;

CTitleFrame::CTitleFrame()
{
}

CTitleFrame::~CTitleFrame()
{
}

// Slot 5: free the load window, if there is one.
void CTitleFrame::End()
{
    if (m_desktop)
    {
        delete m_desktop;
        m_desktop = 0;
    }
    C3dFrame::End();
}

// Slot 3. Without the game disc in a drive the "insert the disc" screen
// comes first. The title music is started twice, with a stop between.
void CTitleFrame::Begin()
{
    C3dFrame::Begin();
    if (g_fogEnabled)
        m_rc->SetFog(0);
    ResetFrameTimer();
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
    // The 2001 family also calls CheckMusicDisc(0); it has no "ARC_DVD"
    // or "Disk1" string.
    // RotP has no DVD check. Begin and InsertDisc still call
    // CheckMusicDisc(0), and InsertDisc still shows disk1.bmp.
    // CheckMusicDisc itself always returns true, so Begin skips
    // InsertDisc. Mid-game AskDisc is the same screen with the same
    // always-true check.
    if (!CheckMusicDisc(0))
#elif defined(ARC_RELEASE_CHINA)
    // China has no DVD check; it calls CheckMusicDisc(4).
    if (!CheckMusicDisc(4))
#else
    if (!CheckDvd(0))
#endif
        InsertDisc();
    PlayMusic(g_musicGroup, 2);
    StopMusic();
    PlayMusic(g_musicGroup, 2);

    // The menu: six cells wide, three rows, centred 60 pixels below the
    // middle of the screen.
    m_menuColumns = 6;
    m_menuRows = 4;
    m_menuX = m_rc->m_halfWidth - m_menuColumns * 10;
    m_menuY = m_rc->m_halfHeight + 48;
    m_selection = 0;
    m_itemCount = 4;
    m_scrollZone = -1;
    m_scroll = 0;
    m_unused54 = 0;
    m_unused58 = 0;
    m_page = 0;
    m_desktop = 0;
    m_frameCount = 0;

    // A time attack still running in a game the player left is over.
    g_timeAttackOn = 0;
    g_timeAttackStart = 0;
    g_timeAttackEnd = 0;

    CBitmapRes* background = dynamic_cast<CBitmapRes*>(GetResMgr()->Get("title.bmp"));
    g_dispBmp.Load(background);
}

// Show disk1.bmp until the disc is found. An action button,
// Enter or a click checks the drive again; Escape asks whether to quit.
void CTitleFrame::InsertDisc()
{
    char path[80];
    CRes* discBmp;
    int x;
    int y;

    StopMusic();
#if defined(ARC_RELEASE_CHINA)
    // China checks disc 4, the disc the title checks for.
    wsprintfA(path, "disk%d.bmp", 4);
#else
    wsprintfA(path, "disk%d.bmp", 1);
#endif
    discBmp = GetResMgr()->Get(path);
    g_dispBmp.Load((CBitmapRes*)discBmp);

    while (!g_quit)
    {
        x = g_mouse.GetX();
        y = g_mouse.GetY();
        if ((g_keyPad->GetButton(BUTTON_ACTION0) == KEY_PRESSED ||
             g_keyPad->GetButton(BUTTON_ACTION1) == KEY_PRESSED ||
             IsActionDown(ACTION_CONFIRM) ||
             g_mouse.GetLeftButton() == KEY_PRESSED) &&
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
            // The 2001 family calls CheckMusicDisc(0).
            CheckMusicDisc(0))
#elif defined(ARC_RELEASE_CHINA)
            // China calls CheckMusicDisc(4).
            CheckMusicDisc(4))
#else
            CheckDvd(0))
#endif
        {
            GetResMgr()->Free(discBmp);
            ResetFrameTimer();
            break;
        }
        if (IsActionDown(ACTION_CANCEL))
        {
            if (ConfirmQuit() == IDYES)
            {
                g_quit = 1;
                ResetFrameTimer();
                GetResMgr()->Free(discBmp);
                break;
            }
            // The dialog replaced the picture; put it back.
            g_dispBmp.Load((CBitmapRes*)discBmp);
        }
        PumpMessages();
        g_mouse.Poll();
        g_pads.Update();
        g_dispBmp.Draw();
        if (m_rc->BeginScene())
        {
            DrawCursorAct8(m_rc, x, y);
            m_rc->EndScene();
        }
        if (m_rc->Lock())
            m_rc->Unlock();
        if (!noah::settings::redrawingBackground)
        {
            noah::settings::noteBackgroundScreen(noah::settings::BackgroundScreen::TitleDisc);
            m_rc->Present();
        }
    }
}

// The "quit the game?" picture with its two buttons, a copy of
// CArcturusFrame::ConfirmQuit and of
// CWorldMapFrame::ConfirmQuit. Unlike those two, this copy
// scales the mouse x to the screen before the hit test scales it back.
struct CQuitButton
{
    int left;
    int top;
    int right;
    int bottom;
    int value;                      // 1 yes, 0 no
};

int CTitleFrame::ConfirmQuit()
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
        // BUG-TITLE-001: quit dialog scaled mouse x twice instead of using raw GetX().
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
            noah::settings::noteBackgroundScreen(noah::settings::BackgroundScreen::TitleQuit);
            m_rc->Present();
        }
    }
    m_rc->SetFog(oldFog);
    return choice ? IDYES : IDNO;
}

static noah::settings::PanelState s_titleOptState;

// Slot 4: one page per frame until the scene changes.
void CTitleFrame::Run()
{
    int unused = 0;

    while (m_running && !g_quit)
    {
        m_frameCount++;
        PumpMessages();
        g_pads.Update();
        switch (m_page)
        {
        case 0:
            UpdateMenuPage();
            break;
        case 1:
            UpdateLoadPage();
            break;
        case 2:
            {
                g_mouse.Poll();
                const int px = g_uiLeft + 90, py = g_uiTop + 56, pw = 460, ph = 380;
                if (noah::settings::consumeOverlayToggle() ||
                    noah::settings::updatePanel(s_titleOptState, px, py, pw, ph, true, true, true))
                {
                    m_page = 0;
                    ResetFrameTimer();
                    break;
                }
                m_rc->Clear(1);
                g_dispBmp.Draw();
                if (m_rc->BeginScene())
                {
                    m_rc->Dim(0.45f);
                    DrawDialogFrame(m_rc, px, py, pw / 20, ph / 20, 0, 0xFFFFFFFF, 1);
                    m_rc->EndScene();
                }
                if (m_rc->Lock())
                {
                    noah::settings::drawPanel2d(m_rc, s_titleOptState, px, py, pw, ph, true, noah::settings::PanelTheme::TitleDialog, true);
                    m_rc->Unlock();
                }
                if (m_rc->BeginScene())
                {
                    noah::settings::drawPanel3d(m_rc, s_titleOptState, px, py, pw, ph, true, noah::settings::PanelTheme::TitleDialog, true);
                    m_rc->DrawAct(g_mouse.GetX(), g_mouse.GetY(),
                                  (CActRes*)GetResMgr()->Get("system\\cursors.act"),
                                  (CSprRes*)GetResMgr()->Get("system\\cursors.spr"),
                                  2, 0, 1.0f, 0, 0xFFFFFFFF, 1);
                    m_rc->EndScene();
                }
                if (!noah::settings::redrawingBackground)
                {
                    noah::settings::noteBackgroundScreen(noah::settings::BackgroundScreen::TitleOptions);
                    m_rc->Present();
                }
            }
            break;
        }
    }
    g_dispBmp.Release();
}

// The menu entries and the version line, on the locked back
// buffer. The highlighted entry gets the "&r" colour markup; the others
// are drawn with the inverted-colour call. The version is drawn twice,
// one pixel apart, as text over a shadow.
void CTitleFrame::DrawMenuText()
{
    int i;
    m_menuX = m_rc->m_halfWidth - m_menuColumns * 10;
    m_menuY = m_rc->m_halfHeight + 48;

    for (i = 0; i < m_menuRows; i++)
    {
        if (m_itemCount > i)
        {
            std::string item(i == 2 ? noah::strings::get("menu.options", "Options") : s_menuText.item[i]);
            if (m_selection == i)
            {
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate and does not copy: "&r"
                // + the item itself.
                item = "&r" + item;
#else
                item = "&r" + std::string(Translate(item.c_str()));
#endif
                m_rc->DrawString(m_menuX, m_menuY + i * 20 - 2, item.c_str(),
                                 0, 255, 255, 255);
            }
            else
            {
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate (the argument is passed as is).
                m_rc->DrawStringInv(m_menuX, m_menuY + i * 20 - 2,
                                    item.c_str(), 0, 255, 255, 255);
#else
                m_rc->DrawStringInv(m_menuX, m_menuY + i * 20 - 2,
                                    Translate(item.c_str()), 0, 255, 255, 255);
#endif
            }
        }
    }

#if defined(ARC_RELEASE_ROTP)
    // RotP picks the version line by g_setupWizard. 100 is "Ver 1.13"
    // plus the same limited-edition clause as the DVD; 200 is
    // "Ver 2.00" plus a package-edition string; any other nonzero value
    // draws nothing; zero is plain "Ver 1.13". g_setupWizard is only
    // read from the registry value "SetWizard" in WinMain, and the game
    // never assigns 100 or 200.
    if (g_setupWizard)
    {
        if (g_setupWizard == 100)
        {
            m_rc->DrawStringInv(1, m_rc->m_height - 37,
                                Translate("Ver 1.13 \xc7\xd1\xc1\xa4\xc6\xc7"),
                                0, 255, 255, 255);
            m_rc->DrawString(0, m_rc->m_height - 38,
                             Translate("Ver 1.13 \xc7\xd1\xc1\xa4\xc6\xc7"),
                             0, 255, 255, 255);
        }
        else if (g_setupWizard == 200)
        {
            m_rc->DrawStringInv(1, m_rc->m_height - 37,
                                Translate("Ver 2.00 \xc6\xd0\xc5\xb0\xc1\xf6\xc0\xc7 \xb7\xce\xb8\xc1\xc6\xc7"),
                                0, 255, 255, 255);
            m_rc->DrawString(0, m_rc->m_height - 38,
                             Translate("Ver 2.00 \xc6\xd0\xc5\xb0\xc1\xf6\xc0\xc7 \xb7\xce\xb8\xc1\xc6\xc7"),
                             0, 255, 255, 255);
        }
    }
    else
    {
        m_rc->DrawStringInv(1, m_rc->m_height - 37, "NOAH Ver. 0.3.5", 0, 255, 255, 255);
        m_rc->DrawString(0, m_rc->m_height - 38, "NOAH Ver. 0.3.5", 0, 255, 255, 255);
    }
#else
    // "Ver 1.13 한정판" ("limited edition") when the Limited Edition
    // switch is set.
    if (g_setupWizard)
    {
#if defined(ARC_FAMILY_2001)
        // The 2001 family does not translate.
        m_rc->DrawStringInv(1, m_rc->m_height - 37,
                            "Ver 1.13 \xc7\xd1\xc1\xa4\xc6\xc7",
                            0, 255, 255, 255);
        m_rc->DrawString(0, m_rc->m_height - 38,
                         "Ver 1.13 \xc7\xd1\xc1\xa4\xc6\xc7",
                         0, 255, 255, 255);
#else
        m_rc->DrawStringInv(1, m_rc->m_height - 37,
                            Translate("Ver 1.13 \xc7\xd1\xc1\xa4\xc6\xc7"),
                            0, 255, 255, 255);
        m_rc->DrawString(0, m_rc->m_height - 38,
                         Translate("Ver 1.13 \xc7\xd1\xc1\xa4\xc6\xc7"),
                         0, 255, 255, 255);
#endif
    }
    else
    {
        m_rc->DrawStringInv(1, m_rc->m_height - 37, "NOAH Ver. 0.3.5", 0, 255, 255, 255);
        m_rc->DrawString(0, m_rc->m_height - 38, "NOAH Ver. 0.3.5", 0, 255, 255, 255);
    }
#endif

    const char* url = "github.com/Constellarium/noah ";
    m_rc->DrawStringInv(1, m_rc->m_height - 19, url, 0, 255, 255, 255);
    m_rc->DrawString(0, m_rc->m_height - 20, url, 0, 255, 255, 255);

    const char* discord = "discord.gg/ScrfkqPYZZ ";
    const int discordW = GetStringWidth(discord);
    m_rc->DrawStringInv(m_rc->m_width - discordW, m_rc->m_height - 19, discord, 0, 255, 255, 255);
    m_rc->DrawString(m_rc->m_width - discordW - 1, m_rc->m_height - 20, discord, 0, 255, 255, 255);
}

// What the mouse is over. A row number (0 and up) on the
// entries; -100, -99 and -98 on the scroll arrows and bar right of the
// list; -97 on the strip above it; 100 and up on the 25-pixel cells of
// the strip below it; -1 elsewhere. The title screen has no arrows or
// strips to show, but the zones are still tested.
int CTitleFrame::HitTest()
{
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();

    if (x > m_menuX + m_menuColumns * 20 && x < m_menuX + (m_menuColumns + 2) * 20)
    {
        if (y < m_menuY + 5 && y > m_menuY - 20)
            return -100;
        if (y > m_menuY + (m_menuRows - 1) * 20 - 5 && y < m_menuY + m_menuRows * 20)
            return -99;
        if (y > m_menuY && y < m_menuY + (m_menuRows - 1) * 20)
            return -98;
    }
    if (x > m_menuX && x < m_menuX + (m_menuColumns + 1) * 20 &&
        y > m_menuY - 20 && y < m_menuY)
        return -97;
    if (x > m_menuX && x < m_menuX + 100 &&
        y < m_menuY + (m_menuRows + 1) * 20 - 1 && y > m_menuY + m_menuRows * 20 - 1)
        return (x - m_menuX) / 25 + 100;
    if (x < m_menuX || y < m_menuY)
        return -1;
    if (x > m_menuX + (m_menuColumns + 1) * 20 || y > m_menuY + m_menuRows * 20 - 1)
        return -1;
    return (y - m_menuY) / 20;
}

// Keep the menu inside the screen margins. Nothing calls it.
void CTitleFrame::ClampPosition()
{
    const int minX = 15;
    const int minY = 25;
    int maxX = m_rc->m_width - 35;
    int maxY = m_rc->m_height - 17;

    if (m_menuX < minX)
        m_menuX = minX;
    if (m_menuY < minY)
        m_menuY = minY;
    if (m_menuX > maxX - m_menuColumns * 20)
        m_menuX = maxX - m_menuColumns * 20;
    if (m_menuY > maxY - m_menuRows * 20)
        m_menuY = maxY - m_menuRows * 20;
}

// The menu's keys and clicks. Moving the mouse over an entry
// highlights it. Up and down move the highlight, wrapping at both ends;
// held, they repeat every 5 frames after a delay of 40. The first action
// button or a click chooses the highlighted entry.
void CTitleFrame::HandleInput()
{
    int hit = HitTest();

    if (hit != -1 && (g_mouse.GetDX() || g_mouse.GetDY()) &&
        hit >= 0 && hit <= m_itemCount - 1)
        m_selection = hit;

    if (g_keyPad->GetButton(BUTTON_UP) == KEY_PRESSED ||
        g_keyPad->GetButton(BUTTON_DOWN) == KEY_PRESSED ||
        g_mouse.GetLeftButton() == KEY_PRESSED)
        s_keyRepeat = 0;

    int delay = 40;
    if (g_keyPad->GetButton(BUTTON_UP) == KEY_PRESSED ||
        g_keyPad->GetButton(BUTTON_UP) == KEY_DOUBLE ||
        g_keyPad->GetButton(BUTTON_UP) == KEY_HELD)
    {
        s_keyRepeat++;
        if ((g_keyPad->GetButton(BUTTON_UP) != KEY_HELD || s_keyRepeat % 5 == 0) &&
            (g_keyPad->GetButton(BUTTON_UP) != KEY_HELD || s_keyRepeat > delay))
        {
            m_selection--;
            if (m_selection < 0)
            {
                m_selection = 0;
                m_scroll--;
                if (m_scroll < 0)
                {
                    m_scroll = m_itemCount - m_menuRows;
                    m_selection = m_menuRows - 1;
                }
            }
        }
    }
    if (g_keyPad->GetButton(BUTTON_DOWN) == KEY_PRESSED ||
        g_keyPad->GetButton(BUTTON_DOWN) == KEY_DOUBLE ||
        g_keyPad->GetButton(BUTTON_DOWN) == KEY_HELD)
    {
        s_keyRepeat++;
        if ((g_keyPad->GetButton(BUTTON_DOWN) != KEY_HELD || s_keyRepeat % 5 == 0) &&
            (g_keyPad->GetButton(BUTTON_DOWN) != KEY_HELD || s_keyRepeat > delay))
        {
            m_selection++;
            if (m_selection > m_menuRows - 1)
            {
                m_selection = m_menuRows - 1;
                m_scroll++;
                if (m_scroll > m_itemCount - m_menuRows)
                {
                    m_scroll = 0;
                    m_selection = 0;
                }
            }
        }
    }

    // BUG-TITLE-002: clicking outside the menu rows chose the highlighted entry.
    bool mouseChoose = (hit >= 0 && hit < m_itemCount && g_mouse.GetLeftButton() == KEY_PRESSED);
    if (mouseChoose)
        m_selection = hit;
    if (g_keyPad->GetButton(BUTTON_ACTION0) == KEY_PRESSED || mouseChoose)
    {
        // The scroll arrows of a longer list. m_scrollZone is never set,
        // so this branch is never taken.
        if (m_scrollZone != -1 && hit != -1)
        {
            if (m_itemCount >= m_menuRows)
            {
                if (m_scrollZone == -100)
                {
                    m_scroll--;
                    if (m_scroll < 0)
                    {
                        m_scroll = 0;
                        m_selection = 0;
                    }
                }
                else if (m_scrollZone == -99)
                {
                    m_scroll++;
                    if (m_scroll > m_itemCount - m_menuRows)
                    {
                        m_scroll = m_itemCount - m_menuRows;
                        m_selection = m_menuRows - 1;
                    }
                }
            }
        }
        else
        {
            // Bug: any zone counts as a click on the menu, so a
            // click just above, right of or below the entries chooses the
            // highlighted entry.
            int chosen = m_selection + m_scroll;
            if (chosen == 2)
            {
                m_page = 2;
                return;
            }
            g_session.NewGame();
            SetCurrentDir(g_basePath);
            g_itemTable.Load("diary/item.txt");
            StopMusic();
            switch (chosen)
            {
            case 0:
                // A new game starts on the "newgame" scene with the party
                // at (0, 75).
                g_partyX = 0;
                g_partyZ = 75.0f;
                g_sceneManager.ChangeScene("newgame");
                break;
            case 1:
                CreateLoadMenu();
                m_page = 1;
                break;
            case 3:
                g_sceneManager.Quit();
                break;
            }
        }
    }
}

// One frame of page 0.
void CTitleFrame::UpdateMenuPage()
{
    RECT rect;
    float alpha;
    DWORD colour;
    CBitmapRes* copyright;

    if (!noah::settings::redrawingBackground)
    {
    if (m_desktop)
    {
        delete m_desktop;
        m_desktop = 0;
    }
    g_mouse.Poll();
    HandleInput();
    }

    // Load the three logo textures now (the drawing below fetches them
    // again by name).
    g_tgaTextures.Get("logo01.tga");
    g_tgaTextures.Get("logo02.tga");
    g_tgaTextures.Get("logo03.tga");

    m_rc->Clear(1);
    g_dispBmp.Draw();

    // A white overlay that fades out: from opaque to 0 over the first
    // 100 frames, then it is 0 at frame 100 and jumps back to full at
    // frame 101, fading out again over the next 50.
    if (m_frameCount < 100)
        alpha = (100 - m_frameCount) / 100.0f;
    else if (m_frameCount < 150)
        alpha = (150 - m_frameCount) / 50.0f;
    else
        alpha = 0;

    if (m_rc->BeginScene())
    {
        rect.top = 0;
        rect.bottom = m_rc->m_height;
        rect.left = 0;
        rect.right = m_rc->m_width;
        colour = ((int)(alpha * 255.0f) << 24) + 0xFFFFFF;
        m_rc->FillRect(&rect, colour, colour);

        // The logo, three 256 x 256 textures side by side from x = 20,
        // y = 20 (in 640 x 480 picture pixels), after frame 100.
        if (m_frameCount > 100)
        {
            rect.left = m_rc->m_halfWidth - 320;
            rect.top = rect.top + 20;
            rect.bottom = rect.top + 256;
            rect.left = rect.left + 20;
            rect.right = rect.left + 256;
            m_rc->DrawTexture(&rect, g_tgaTextures.Get("logo01.tga"), 1.0f,
                              0xFFFFFF, 1, 1);
            rect.left = rect.left + 256;
            rect.right = rect.left + 256;
            m_rc->DrawTexture(&rect, g_tgaTextures.Get("logo02.tga"), 1.0f,
                              0xFFFFFF, 1, 1);
            rect.left = rect.left + 256;
            rect.right = rect.left + 256;
            m_rc->DrawTexture(&rect, g_tgaTextures.Get("logo03.tga"), 1.0f,
                              0xFFFFFF, 1, 1);
        }
        m_rc->EndScene();
    }

    if (m_rc->BeginScene())
    {
        DrawDialogFrame(m_rc, m_menuX, m_menuY, m_menuColumns, m_menuRows,
                        0, 0xFFFFFFFF, 1);
        m_rc->EndScene();
    }

    if (m_rc->Lock())
    {
        copyright = dynamic_cast<CBitmapRes*>(GetResMgr()->Get("copyright.bmp"));
        m_rc->DrawBitmap(m_rc->m_halfWidth - 320, m_rc->m_height - 80, copyright, 1);
        DrawMenuText();
        m_rc->Unlock();
    }

    // The mouse cursor, action 2 of system\cursors.act.
    if (m_rc->BeginScene())
    {
        m_rc->DrawAct(g_mouse.GetX(), g_mouse.GetY(),
                      (CActRes*)GetResMgr()->Get("system\\cursors.act"),
                      (CSprRes*)GetResMgr()->Get("system\\cursors.spr"),
                      2, 0, 1.0f, 0, 0xFFFFFFFF, 1);
        m_rc->EndScene();
    }
    if (!noah::settings::redrawingBackground)
    {
        noah::settings::noteBackgroundScreen(noah::settings::BackgroundScreen::TitleMenu);
        m_rc->Present();
    }
}

// One frame of page 1, the load window. The same steps as the
// field's system screen (CArcturusFrame::UpdateSystemScreen).
// Escape, or the window closing itself, goes back to page 0.
void CTitleFrame::UpdateLoadPage()
{
    int mouseX = g_mouse.GetX();
    int mouseY = g_mouse.GetY();

    if (!noah::settings::redrawingBackground)
    {
    g_mouse.Poll();
    if (IsActionDown(ACTION_CANCEL))
    {
        // BUG-TITLE-003: leaving the load window did not restart the title music.
        m_page = 0;
        PlayMusic(g_musicGroup, 2);
        ResetFrameTimer();
        return;
    }

    m_desktop->OnHover();
    if (g_mouse.GetLeftButton() == KEY_PRESSED)
        m_desktop->OnLeftDown();
    else if (g_mouse.GetLeftButton() == KEY_RELEASED)
        m_desktop->OnLeftUp();
    if (g_mouse.GetRightButton() == KEY_PRESSED)
        m_desktop->OnRightDown();
    else if (g_mouse.GetRightButton() == KEY_RELEASED)
        m_desktop->OnRightUp();
    if (g_mouse.GetWheel())
        m_desktop->OnWheel();
    }

    m_rc->Clear(1);
    if (m_rc->BeginScene())
    {
        m_desktop->Draw3d(m_rc);
        m_rc->EndScene();
    }
    if (m_rc->Lock())
    {
        m_desktop->Draw2d(m_rc);
        m_rc->Unlock();
    }

    // An open popup menu or message box is drawn again on top.
    if (m_desktop->m_menu.IsOpen() || m_desktop->m_message.IsShown())
    {
        if (m_rc->BeginScene())
        {
            m_desktop->m_menu.Draw3d(m_rc);
            m_desktop->m_message.Draw3d(m_rc);
            m_rc->EndScene();
        }
        if (m_rc->Lock())
        {
            m_desktop->m_menu.Draw2d(m_rc);
            m_desktop->m_message.Draw2d(m_rc);
            m_rc->Unlock();
        }
    }

    if (m_rc->BeginScene())
    {
        m_rc->DrawAct(mouseX, mouseY,
                      (CActRes*)GetResMgr()->Get("system\\cursors.act"),
                      (CSprRes*)GetResMgr()->Get("system\\cursors.spr"),
                      2, 0, 1.0f, 0, 0xFFFFFFFF, 1);
        m_rc->EndScene();
    }
    if (!noah::settings::redrawingBackground)
    {
        noah::settings::noteBackgroundScreen(noah::settings::BackgroundScreen::TitleLoad);
        m_rc->Present();
    }

    if (!noah::settings::redrawingBackground && m_desktop->m_open == 0)
    {
        // BUG-TITLE-003: leaving the load window did not restart the title music.
        m_page = 0;
        PlayMusic(g_musicGroup, 2);
        ResetFrameTimer();
    }
}

// A new desktop with the load page, placed in the middle of
// the screen.
void CTitleFrame::CreateLoadMenu()
{
    g_uiLeft = m_rc->m_halfWidth - 320;
    g_uiTop = m_rc->m_halfHeight - 240;
    m_rc->Clear(0);
    if (m_desktop)
    {
        delete m_desktop;
        m_desktop = 0;
    }
    m_desktop = new UIDesktop;
    UILoadMode* loadMode = new UILoadMode;
    m_desktop->AddChild(loadMode);
    m_desktop->Notify(m_desktop, 0xC, 0, 0);
}

// The static registrar instance.
IMPLEMENT_FACTORY(CLogoFrame)

CLogoFrame::CLogoFrame()
{
}

CLogoFrame::~CLogoFrame()
{
}

// Slot 3.
void CLogoFrame::Begin()
{
    C3dFrame::Begin();
    m_frameCount = 0;
    ResetFrameTimer();
}

// Slot 4: 150 frames each of gravity.bmp and sonnori.bmp, faded in and
// out, then notice.bmp, faded in and kept. An action button or a click
// skips to the title; after frame 600 the intro movie follows.
static CBitmapRes* s_logoPicture = 0;
static CBitmapRes* s_logoOldBmp = 0;
static float s_logoOpacity = 0.0f;

void CLogoFrame::Run()
{
    int result = 0;                 // set and never read
    CBitmapRes* oldBmp = 0;
    CBitmapRes* picture;
    float opacity;
    RECT area;
    DWORD fillColour;

    while (m_running && !g_quit)
    {
        if (!noah::settings::redrawingBackground)
            m_frameCount++;
        PumpMessages();
        g_pads.Update();
        g_mouse.Poll();
        if (noah::settings::redrawingBackground || WaitFrame())
        {
            m_rc->Clear(1);
            opacity = 1.0f;
#if defined(ARC_FAMILY_2001)
            // The 2001 family uses the RotP form with
            // wizard.bmp, gravity.bmp, sonnori.bmp, then notice.bmp
            // (fade-in to 500, fade-out from 550), 150 frames each.
            if (m_frameCount < 150)
            {
                picture = dynamic_cast<CBitmapRes*>(GetResMgr()->Get("wizard.bmp"));
                if (m_frameCount < 50)
                    opacity = m_frameCount / 50.0f;
                if (m_frameCount > 100)
                    opacity = (150 - m_frameCount) / 50.0f;
            }
            else if (m_frameCount < 300)
            {
                picture = dynamic_cast<CBitmapRes*>(GetResMgr()->Get("gravity.bmp"));
                if (m_frameCount < 200)
                    opacity = (m_frameCount - 150) / 50.0f;
                if (m_frameCount > 250)
                    opacity = (300 - m_frameCount) / 50.0f;
            }
            else if (m_frameCount < 450)
            {
                picture = dynamic_cast<CBitmapRes*>(GetResMgr()->Get("sonnori.bmp"));
                if (m_frameCount < 350)
                    opacity = (m_frameCount - 300) / 50.0f;
                if (m_frameCount > 400)
                    opacity = (450 - m_frameCount) / 50.0f;
            }
            else
            {
                picture = dynamic_cast<CBitmapRes*>(GetResMgr()->Get("notice.bmp"));
                if (m_frameCount < 500)
                    opacity = (m_frameCount - 450) / 50.0f;
                if (m_frameCount > 550)
                    opacity = (600 - m_frameCount) / 50.0f;
            }
#elif defined(ARC_RELEASE_ROTP)
            // RotP shows sonnori, gravity, rop.bmp,
            // then notice (with fade-out), 150 frames each. The movie still
            // starts after frame 600.
            if (m_frameCount < 150)
            {
                picture = dynamic_cast<CBitmapRes*>(GetResMgr()->Get("sonnori.bmp"));
                if (m_frameCount < 50)
                    opacity = m_frameCount / 50.0f;
                if (m_frameCount > 100)
                    opacity = (150 - m_frameCount) / 50.0f;
            }
            else if (m_frameCount < 300)
            {
                picture = dynamic_cast<CBitmapRes*>(GetResMgr()->Get("gravity.bmp"));
                if (m_frameCount < 200)
                    opacity = (m_frameCount - 150) / 50.0f;
                if (m_frameCount > 250)
                    opacity = (300 - m_frameCount) / 50.0f;
            }
            else if (m_frameCount < 450)
            {
                picture = dynamic_cast<CBitmapRes*>(GetResMgr()->Get("rop.bmp"));
                if (m_frameCount < 350)
                    opacity = (m_frameCount - 300) / 50.0f;
                if (m_frameCount > 400)
                    opacity = (450 - m_frameCount) / 50.0f;
            }
            else
            {
                picture = dynamic_cast<CBitmapRes*>(GetResMgr()->Get("notice.bmp"));
                if (m_frameCount < 500)
                    opacity = (m_frameCount - 450) / 50.0f;
                if (m_frameCount > 550)
                    opacity = (600 - m_frameCount) / 50.0f;
            }
#else
            // From frame 450 on, no branch sets picture, so the picture of the
            // previous frame (notice.bmp) stays.
            if (m_frameCount < 150)
            {
                picture = dynamic_cast<CBitmapRes*>(GetResMgr()->Get("gravity.bmp"));
                if (m_frameCount < 50)
                    opacity = m_frameCount / 50.0f;
                if (m_frameCount > 100)
                    opacity = (150 - m_frameCount) / 50.0f;
            }
            else if (m_frameCount < 300)
            {
                picture = dynamic_cast<CBitmapRes*>(GetResMgr()->Get("sonnori.bmp"));
                if (m_frameCount < 200)
                    opacity = (m_frameCount - 150) / 50.0f;
                if (m_frameCount > 250)
                    opacity = (300 - m_frameCount) / 50.0f;
            }
            else if (m_frameCount < 450)
            {
                picture = dynamic_cast<CBitmapRes*>(GetResMgr()->Get("notice.bmp"));
                if (m_frameCount < 350)
                    opacity = (m_frameCount - 300) / 50.0f;
            }
#endif

            // opacity is how much of the picture shows; the white overlay
            // gets the rest.
            opacity = 1.0f - opacity;
            if (opacity < 0)
                opacity = 0;
            if (opacity > 1.0f)
                opacity = 1.0f;

            if (!noah::settings::redrawingBackground &&
                (g_keyPad->GetButton(BUTTON_ACTION0) == KEY_PRESSED ||
                g_keyPad->GetButton(BUTTON_ACTION1) == KEY_PRESSED ||
                g_mouse.GetLeftButton() == KEY_PRESSED))
            {
                opacity = 1.0f;
                g_sceneManager.ChangeScene("title");
            }
            if (!noah::settings::redrawingBackground && m_frameCount > 600)
#if defined(ARC_FAMILY_2001)
            {
                // The 2001 family stores opacity = 1.0 here too, before
                // the "movie" scene change.
                opacity = 1.0f;
                g_sceneManager.ChangeScene("movie");
            }
#else
                g_sceneManager.ChangeScene("movie");
#endif

            if (noah::settings::redrawingBackground)
            {
                picture = s_logoPicture;
                opacity = s_logoOpacity;
                oldBmp = s_logoOldBmp;
            }
            else
            {
                s_logoPicture = picture;
                s_logoOpacity = opacity;
                s_logoOldBmp = oldBmp;
            }
            if (oldBmp != picture)
                g_dispBmp.Load(picture);
            g_dispBmp.Draw();
            if (m_rc->BeginScene())
            {
                area.top = 0;
                area.bottom = m_rc->m_height;
                area.left = 0;
                area.right = m_rc->m_width;
                fillColour = ((int)(opacity * 255.0f) << 24) + 0xFFFFFF;
                m_rc->FillRect(&area, fillColour, fillColour);
                m_rc->EndScene();
            }
            if (!noah::settings::redrawingBackground)
            {
                noah::settings::noteBackgroundScreen(noah::settings::BackgroundScreen::Logo);
                m_rc->Present();
            }
            oldBmp = picture;
        }
    }
    g_dispBmp.Release();
}

void redrawTitleOptionsBackground(CTitleFrame* frame)
{
    const int px = g_uiLeft + 90, py = g_uiTop + 56, pw = 460, ph = 380;
    frame->m_rc->Clear(1);
    g_dispBmp.Draw();
    if (frame->m_rc->BeginScene())
    {
        frame->m_rc->Dim(0.45f);
        DrawDialogFrame(frame->m_rc, px, py, pw / 20, ph / 20, 0, 0xFFFFFFFF, 1);
        frame->m_rc->EndScene();
    }
    if (frame->m_rc->Lock())
    {
        noah::settings::drawPanel2d(frame->m_rc, s_titleOptState, px, py, pw, ph, true, noah::settings::PanelTheme::TitleDialog, true);
        frame->m_rc->Unlock();
    }
    if (frame->m_rc->BeginScene())
    {
        noah::settings::drawPanel3d(frame->m_rc, s_titleOptState, px, py, pw, ph, true, noah::settings::PanelTheme::TitleDialog, true);
        frame->m_rc->DrawAct(g_mouse.GetX(), g_mouse.GetY(),
                             (CActRes*)GetResMgr()->Get("system\\cursors.act"),
                             (CSprRes*)GetResMgr()->Get("system\\cursors.spr"),
                             2, 0, 1.0f, 0, 0xFFFFFFFF, 1);
        frame->m_rc->EndScene();
    }
}

void redrawLogoBackground(CLogoFrame* frame)
{
    frame->m_rc->Clear(1);
    if (s_logoOldBmp != s_logoPicture && s_logoPicture)
        g_dispBmp.Load(s_logoPicture);
    g_dispBmp.Draw();
    if (frame->m_rc->BeginScene())
    {
        RECT area;
        area.top = 0;
        area.bottom = frame->m_rc->m_height;
        area.left = 0;
        area.right = frame->m_rc->m_width;
        DWORD fillColour = ((int)(s_logoOpacity * 255.0f) << 24) + 0xFFFFFF;
        frame->m_rc->FillRect(&area, fillColour, fillColour);
        frame->m_rc->EndScene();
    }
}

void redrawPictureBackground(CRC* rc, bool disc)
{
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();
    g_dispBmp.Draw();
    if (!disc)
        rc->ApplyFog();
    if (rc->BeginScene())
    {
        if (disc)
            DrawCursorAct8(rc, x, y);
        else
            DrawCursor(rc, x, y);
        rc->EndScene();
    }
}
