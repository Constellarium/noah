// gamestate.cpp - the game-over screen (game state 10).
//
// A lost battle enters state 10. EnterGameOver keeps a copy of the last
// field picture, builds a UIDesktop with a three-row menu and loads the
// picture GAMEOVER2.bmp. UpdateGameOver then plays a short sequence:
//
//   frames   0-75   the dimmed field picture fades to white
//   frames  75-150  white
//   frames 150-225  the game-over picture fades in from the white
//   frame   90 on   the menu is open
//
// The menu rows are reported to the desktop with Notify and stored in
// UIDesktop::m_mode, which UpdateGameOver reads at the start of the
// next frame.
//

#include "Common.h"
#include "platform/settings.h"
#include "App.h"
#include "Input.h"
#include "Controller.h"
#include "RC.h"
#include "ResMgr.h"
#include "3dView.h"
#include "ArcturusFrame.h"
#include "ArcturusActor.h"
#include "SceneManager.h"
#include "Session.h"
#include "Music.h"
#include "UI.h"
#include "DispBmp.h"
#include "SaveList.h"

void CArcturusFrame::UpdateGameOver()
{
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();

    if (!noah::settings::redrawingBackground)
    {
    TakeSnapshot();

    // The row picked in the menu (EnterGameOver gives the ids 0, 1, 2).
    if (m_desktop->m_mode != -1)
    {
        switch (m_desktop->m_mode)
        {
        case 0:
            // "To the last place": load the save that was saved or
            // loaded last, then go to the snapshot it holds. With no
            // such save the row does nothing and the menu opens again.
            if (g_session.m_lastSaveSlot != -1)
            {
                CSaveList saves;
                saves.ReadIndex();
                saves.Select(g_session.m_lastSaveSlot);
                // BUG-SAVE-009: a failed load stays on the game-over menu.
                if (saves.Load())
                {
                    StopMusic();
                    g_dispBmp.Release();
                    g_session.GoToSnapshot();
                    return;
                }
            }
            break;
        case 1:
            // "To loading": the load page (4) of the state 7 screen.
            g_dispBmp.Release();
            m_rc->FreeBuckets();
            ResetFrameTimer();
            m_game.m_callMode = 4;
            ChangeState(7);
            return;
        case 2:
            // "To the title screen".
            g_dispBmp.Release();
            m_rc->FreeBuckets();
            ResetFrameTimer();
            g_sceneManager.ChangeScene("title");
            return;
        }
    }

    // The menu opens after 1.5 seconds (90 frames), centred, its top
    // 110/480 of the screen height above the bottom edge.
    if (m_game.m_stateTime > 90 && !m_desktop->m_menu.IsOpen())
        m_desktop->m_menu.Open(m_rc->m_halfWidth - 68,
                               m_rc->m_height - m_rc->m_height * 110 / 480,
                               m_desktop);

    // Turn the mouse edge states into widget calls. A released right
    // button is passed on as a released LEFT button (slot 5, the shop
    // uses slot 6 here). On this screen both slots are empty in every
    // widget, so the slip has no effect.
    m_desktop->OnHover();
    if (g_mouse.GetLeftButton() == KEY_PRESSED)
        m_desktop->OnLeftDown();
    else if (g_mouse.GetLeftButton() == KEY_RELEASED)
        m_desktop->OnLeftUp();
    if (g_mouse.GetRightButton() == KEY_PRESSED)
        m_desktop->OnRightDown();
    else if (g_mouse.GetRightButton() == KEY_RELEASED)
        m_desktop->OnLeftUp();

    }

    // The opacity of the white overlay: up over frames 0-75, full until
    // 150, down over 150-225, then none.
    float alpha = 1.0f;
    if (m_game.m_stateTime < 225)
    {
        if (m_game.m_stateTime < 75)
            alpha = m_game.m_stateTime / 75.0f;
        if (m_game.m_stateTime > 150)
            alpha = (225 - m_game.m_stateTime) / 75.0f;
    }
    else
        alpha = 0.0f;
    if (alpha < 0.0f)
        alpha = 0.0f;
    if (alpha > 1.0f)
        alpha = 1.0f;

    if (noah::settings::redrawingBackground)
    {
        m_rc->Clear(0);
        if (m_rc->BeginScene())
        {
            m_rc->m_frame++;
            ((C3dView*)GetView())->Draw(m_rc);
            m_rc->EndScene();
        }
        if (m_rc->Lock())
        {
            m_rc->SaveRect(0, 0, 0, m_rc->m_width, m_rc->m_height);
            m_rc->Unlock();
        }
    }

    // The field picture saved by EnterGameOver, at half brightness.
    if (m_rc->Lock())
    {
        m_rc->RestoreRect(0, 0, 0, m_rc->m_width, m_rc->m_height);
        m_rc->Unlock();
    }
    m_rc->Dim(0.5f);

    // Once the overlay is fully white, the game-over picture replaces
    // the field picture underneath it.
    if (m_game.m_stateTime > 150)
        g_dispBmp.Draw();

    // The white overlay over the whole screen.
    if (m_rc->BeginScene())
    {
        RECT rect;
        rect.top = 0;
        rect.bottom = m_rc->m_height;
        rect.left = 0;
        rect.right = m_rc->m_width;
        DWORD colour = ((int)(alpha * 255.0f) << 24) + 0xFFFFFF;
        m_rc->FillRect(&rect, colour, colour);
        m_rc->EndScene();
    }

    // The menu screen.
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

    // The mouse cursor (action 2 of system\cursors.act).
    if (m_rc->BeginScene())
    {
        m_rc->DrawAct(x, y,
                      (CActRes*)GetResMgr()->Get("system\\cursors.act"),
                      (CSprRes*)GetResMgr()->Get("system\\cursors.spr"),
                      2, 0, 1.0f, 0, 0xFFFFFFFF, 1);
        m_rc->EndScene();
    }

    if (!noah::settings::redrawingBackground)
    {
        CheckScreenshot();
        noah::settings::noteBackgroundScreen(noah::settings::BackgroundScreen::GameOver);
        m_rc->Present();
    }
}

// The menu rows, in Korean (EUC-KR). They are keys for Translate.
#define TEXT_TO_LAST_PLACE  /* "to the last place" */ \
    "\xb8\xb6\xc1\xf6\xb8\xb7 \xc0\xe5\xbc\xd2\xb7\xce"
#define TEXT_TO_LOAD        /* "to loading" */ \
    "\xba\xd2\xb7\xaf\xbf\xc0\xb1\xe2\xb7\xce"
#define TEXT_TO_TITLE       /* "to the title screen" */ \
    "\xc5\xb8\xc0\xcc\xc6\xb2 \xc8\xad\xb8\xe9\xc0\xb8\xb7\xce"

void CArcturusFrame::EnterGameOver()
{
    const char* labels[3];
    labels[0] = TEXT_TO_LAST_PLACE;
    labels[1] = TEXT_TO_LOAD;
    labels[2] = TEXT_TO_TITLE;

    m_rc->Clear(0);

    // Centre the 640 x 480 layout on the screen.
    g_uiLeft = m_rc->m_halfWidth - 320;
    g_uiTop = m_rc->m_halfHeight - 240;

    // Draw the field once more and keep the picture (slot 0) for the
    // fade in UpdateGameOver.
    if (m_rc->BeginScene())
    {
        ((C3dView*)GetView())->Draw(m_rc);
        m_rc->EndScene();
    }
    if (m_rc->Lock())
    {
        m_rc->SaveRect(0, 0, 0, m_rc->m_width, m_rc->m_height);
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
    m_desktop->Notify(m_desktop, 0xC, 0, 0);

    // The menu; the row ids are the values UpdateGameOver tests.
    m_desktop->m_menu.Clear();
#if defined(ARC_FAMILY_2001)
    // The 2001 family passes the label literals straight to AddItem.
    m_desktop->m_menu.AddItem(labels[0], 0, 0, 0, 1);
    m_desktop->m_menu.AddItem(labels[1], 1, 0, 0, 1);
    m_desktop->m_menu.AddItem(labels[2], 2, 0, 0, 1);
#else
    m_desktop->m_menu.AddItem(Translate(labels[0]), 0, 0, 0, 1);
    m_desktop->m_menu.AddItem(Translate(labels[1]), 1, 0, 0, 1);
    m_desktop->m_menu.AddItem(Translate(labels[2]), 2, 0, 0, 1);
#endif

    g_dispBmp.Load((CBitmapRes*)GetResMgr()->Get("GAMEOVER2.bmp"));
    PlayMusic(g_musicGroup, 5);
}
