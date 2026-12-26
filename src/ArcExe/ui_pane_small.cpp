// ui_pane_small.cpp - the in-game menu (game state 1).
//
// The menu key enters state 1. EnterMenu saves the four strips of the
// back buffer around the 640 x 480 menu area (the field picture), then
// builds a UIDesktop with the menu (UIItemMode) in it. UpdateMenu puts
// the strips back every frame, so the frozen field stays visible around
// the menu, and runs until the menu's close button clears
// UIDesktop::m_open. The field is not updated or redrawn meanwhile.

#include "Common.h"
#include "platform/settings.h"
#include "App.h"
#include "Input.h"
#include "Controller.h"
#include "RC.h"
#include "ResMgr.h"
#include "ArcturusFrame.h"
#include "ArcturusView.h"
#include "Texture.h"
#include "UI.h"
#include "UIPanes.h"

#include <SDL3/SDL.h>

namespace {
int         s_menuW        = 0;
int         s_menuH        = 0;
int         s_menuFbW      = 0;
int         s_menuFbH      = 0;
noah::FilterMode s_menuTexFilter = noah::FilterMode::Nearest;
noah::FilterMode s_menuSprFilter = noah::FilterMode::Nearest;
bool s_menuFog = true;
bool s_menuFullscreen = false;
UIItemMode* s_menuItemMode = nullptr;

void getCurrentFbSize(int& fbW, int& fbH) {
    fbW = 0; fbH = 0;
    if (SDL_Window* win = SDL_GL_GetCurrentWindow()) {
        SDL_GetWindowSizeInPixels(win, &fbW, &fbH);
    }
}
}

void CArcturusFrame::UpdateMenu()
{
    int mouseX;
    int mouseY;

    mouseX = g_mouse.GetX();
    mouseY = g_mouse.GetY();

    if (!noah::settings::redrawingBackground)
    {
    // F1 or F5 closes the menu at once.
    if (IsActionDown(ACTION_GAME_MODE) || IsActionDown(ACTION_OVERVIEW))
    {
        s_menuItemMode = nullptr;
        m_rc->FreeBuckets();
        ResetFrameTimer();
        ChangeState(0);
        return;
        // Unreachable: emits nothing but moves the /Od register turn
        // for the next statement, as in the original.
        m_desktop->OnHover();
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

    // Sync CRC logical dimensions with any display change (Alt+Enter, resolution,
    // aspect ratio, or UI scale). If the menu layout size changed, re-render the
    // frozen 3D field backdrop at the new size, re-capture the four surrounding
    // strips, and rebuild the Diary widgets at the new centered (g_uiLeft, g_uiTop)
    // while keeping the active tab/page open.
    if (m_rc->BeginScene())
        m_rc->EndScene();
    int curFbW = 0, curFbH = 0;
    getCurrentFbSize(curFbW, curFbH);
    auto curTexFilter = noah::settings::current().textureFilter;
    auto curSprFilter = noah::settings::current().spriteFilter;
    bool curFog = noah::settings::current().fogEnabled;
    bool sizeChanged = (m_rc->m_width != s_menuW || m_rc->m_height != s_menuH
                        || curFbW != s_menuFbW || curFbH != s_menuFbH);
    bool filterChanged = (curTexFilter != s_menuTexFilter || curSprFilter != s_menuSprFilter);
    bool fogChanged = (curFog != s_menuFog);
    bool fullscreenChanged = (noah::settings::current().fullscreen != s_menuFullscreen);
    if (sizeChanged || filterChanged || fogChanged || fullscreenChanged)
    {
        s_menuW   = m_rc->m_width;
        s_menuH   = m_rc->m_height;
        s_menuFbW = curFbW;
        s_menuFbH = curFbH;
        s_menuTexFilter = curTexFilter;
        s_menuSprFilter = curSprFilter;
        s_menuFog = curFog;
        s_menuFullscreen = noah::settings::current().fullscreen;
        g_uiLeft = m_rc->m_halfWidth - 320;
        g_uiTop  = m_rc->m_halfHeight - 240;

        m_rc->Clear(1);
        if (m_rc->BeginScene())
        {
            if (auto* view = static_cast<CArcturusView*>(GetView()))
            {
                if ((view->m_keyLock == 0 || view->m_noMap == 0)
                    && !view->m_skyName.empty() && view->m_skyName != "none")
                {
                    m_rc->DrawSky(view->GetYaw(), view->GetPitch(),
                                  g_textures.GetOrLoad(view->m_skyName.c_str(), 0));
                }
                m_rc->m_frame++;
                view->Draw(m_rc);
                m_rc->m_frame++;
                DrawWeather(m_rc);
            }
            m_rc->EndScene();
        }
        if (m_rc->Lock())
        {
            m_rc->SaveRect(0, 0, 0, m_rc->m_width, g_uiTop);
            m_rc->SaveRect(1, 0, g_uiTop + 480, m_rc->m_width, m_rc->m_height);
            m_rc->SaveRect(2, 0, g_uiTop, g_uiLeft, g_uiTop + 480);
            m_rc->SaveRect(3, g_uiLeft + 640, g_uiTop, m_rc->m_width, g_uiTop + 480);
            m_rc->Unlock();
        }

        if (sizeChanged)
        {
                int savedTab = s_menuItemMode ? s_menuItemMode->GetTab() : 0;
        int savedStatusSel = (s_menuItemMode && s_menuItemMode->GetStatusTab())
                                 ? s_menuItemMode->GetStatusTab()->GetSel() : 0;
        int savedDiarySel  = (s_menuItemMode && s_menuItemMode->GetDiaryTab())
                                 ? s_menuItemMode->GetDiaryTab()->GetSel() : 0;
        int savedTacticsSel = (s_menuItemMode && s_menuItemMode->GetTacticsTab())
                                  ? s_menuItemMode->GetTacticsTab()->GetSel() : 0;
        bool wasOpen = (m_desktop && m_desktop->m_open != 0);

        delete m_desktop;
        m_desktop = new UIDesktop;
        m_desktop->m_open = wasOpen ? 1 : 0;
        s_menuItemMode = new UIItemMode;
        m_desktop->AddChild(s_menuItemMode);
        m_desktop->Notify(m_desktop, 0xC, 0, 0);
        s_menuItemMode->Select(savedTab);
        if (savedTab == 0 && s_menuItemMode->GetStatusTab())
            s_menuItemMode->GetStatusTab()->Select(savedStatusSel);
        else if (savedTab == 1 && s_menuItemMode->GetDiaryTab())
            s_menuItemMode->GetDiaryTab()->Select(savedDiarySel);
        else if (savedTab == 2 && s_menuItemMode->GetTacticsTab())
            s_menuItemMode->GetTacticsTab()->Select(savedTacticsSel);
        }
    }

    // Put back the field picture around the menu area: above, below,
    // left and right of it.
    if (m_rc->Lock())
    {
        m_rc->RestoreRect(0, 0, 0, m_rc->m_width, g_uiTop);
        m_rc->RestoreRect(1, 0, g_uiTop + 480, m_rc->m_width, m_rc->m_height);
        m_rc->RestoreRect(2, 0, g_uiTop, g_uiLeft, g_uiTop + 480);
        m_rc->RestoreRect(3, g_uiLeft + 640, g_uiTop, m_rc->m_width, g_uiTop + 480);
        m_rc->Unlock();
    }

    if (m_rc->Lock())
    {
        m_desktop->Draw2d(m_rc);
        m_rc->Unlock();
    }
    // BUG-UI-006: clear the depth buffer before the field menu's 3D pass so stale field depth cannot mask menu sprites.
    m_rc->Clear(0);
    if (m_rc->BeginScene())
    {
        m_desktop->Draw3d(m_rc);
        m_rc->EndScene();
    }

    // An open popup or message box is drawn again on top. The tactics
    // menu is left out of the first 3D pass and gets its own after the
    // 2D pass.
    if (m_desktop->m_menu.IsOpen() || m_desktop->m_playerMenu.IsOpen()
        || m_desktop->m_tacticsMenu.IsOpen() || m_desktop->m_message.IsShown())
    {
        if (m_rc->BeginScene())
        {
            m_desktop->m_menu.Draw3d(m_rc);
            m_desktop->m_playerMenu.Draw3d(m_rc);
            m_desktop->m_message.Draw3d(m_rc);
            m_rc->EndScene();
        }
        if (m_rc->Lock())
        {
            m_desktop->m_menu.Draw2d(m_rc);
            m_desktop->m_playerMenu.Draw2d(m_rc);
            m_desktop->m_tacticsMenu.Draw2d(m_rc);
            m_desktop->m_message.Draw2d(m_rc);
            m_rc->Unlock();
        }
        if (m_desktop->m_tacticsMenu.IsOpen() && m_rc->BeginScene())
        {
            m_desktop->m_tacticsMenu.Draw3d(m_rc);
            m_rc->EndScene();
        }
    }

    // Fades, then the mouse cursor (action 2 of system\cursors.act).
    if (m_rc->BeginScene())
    {
        DrawTimeAttack();
        m_rc->DrawAct(mouseX, mouseY,
                      (CActRes*)GetResMgr()->Get("system\\cursors.act"),
                      (CSprRes*)GetResMgr()->Get("system\\cursors.spr"),
                      2, 0, 1.0f, 0, 0xFFFFFFFF, 1);
        m_rc->EndScene();
    }

    if (!noah::settings::redrawingBackground)
    {
        CheckScreenshot();
        noah::settings::noteBackgroundScreen(noah::settings::BackgroundScreen::Menu);
        m_rc->Present();
    }

    if (!noah::settings::redrawingBackground && m_desktop->m_open == 0)
    {
        s_menuItemMode = nullptr;
        ResetFrameTimer();
        ChangeState(0);
    }
}

void CArcturusFrame::EnterMenu()
{
    UIItemMode* menu;

    // Centre the 640 x 480 layout on the screen.
    s_menuW  = m_rc->m_width;
    s_menuH  = m_rc->m_height;
    getCurrentFbSize(s_menuFbW, s_menuFbH);
    s_menuTexFilter = noah::settings::current().textureFilter;
    s_menuSprFilter = noah::settings::current().spriteFilter;
    s_menuFog = noah::settings::current().fogEnabled;
    s_menuFullscreen = noah::settings::current().fullscreen;
    g_uiLeft = m_rc->m_halfWidth - 320;
    g_uiTop  = m_rc->m_halfHeight - 240;

    // Re-render a clean 3D field frame before capturing the four strips so
    // any post-frame overlays (such as the transparent FPS counter) are never
    // baked into the saved backdrop.
    m_rc->Clear(1);
    if (m_rc->BeginScene())
    {
        if (auto* view = static_cast<CArcturusView*>(GetView()))
        {
            if ((view->m_keyLock == 0 || view->m_noMap == 0)
                && !view->m_skyName.empty() && view->m_skyName != "none")
            {
                m_rc->DrawSky(view->GetYaw(), view->GetPitch(),
                              g_textures.GetOrLoad(view->m_skyName.c_str(), 0));
            }
            m_rc->m_frame++;
            view->Draw(m_rc);
            m_rc->m_frame++;
            DrawWeather(m_rc);
        }
        m_rc->EndScene();
    }
    if (m_rc->Lock())
    {
        m_rc->SaveRect(0, 0, 0, m_rc->m_width, g_uiTop);
        m_rc->SaveRect(1, 0, g_uiTop + 480, m_rc->m_width, m_rc->m_height);
        m_rc->SaveRect(2, 0, g_uiTop, g_uiLeft, g_uiTop + 480);
        m_rc->SaveRect(3, g_uiLeft + 640, g_uiTop, m_rc->m_width, g_uiTop + 480);
        m_rc->Unlock();
    }

    m_uiB44 = 0;
    m_uiB48 = 0;
    m_uiB4C = 0;
    m_uiB50 = 0;

    if (m_desktop)
    {
        delete m_desktop;
        m_desktop = 0;
    }
    m_desktop = new UIDesktop;

    menu = new UIItemMode;
    s_menuItemMode = menu;
    m_desktop->AddChild(menu);
    m_desktop->Notify(m_desktop, 0xC, 0, 0);
}
