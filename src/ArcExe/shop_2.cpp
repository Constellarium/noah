// shop_2.cpp - the shop (game state 4).
//
// The field command `callshop N mode [kind]` stores its arguments in the
// frame and enters state 4. EnterShop loads shop N from shop.txt and
// builds the screen: a UIDesktop with the buy screen in it. UpdateShop
// then runs every frame until the screen's close button clears
// UIDesktop::m_open. The game world is drawn behind the shop but not
// updated, so it stands still.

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
#include "UI.h"
#include "Shop.h"

void CArcturusFrame::UpdateShop()
{
    if (!noah::settings::redrawingBackground)
    {
    g_shopList.m_frames++;

    if (IsActionDown(ACTION_CANCEL) && ConfirmQuit() == IDYES)
    {
        g_sceneManager.ChangeScene("title");
        return;
    }

    // F1 or F5 leaves the shop at once.
    if (IsActionDown(ACTION_GAME_MODE) || IsActionDown(ACTION_OVERVIEW))
    {
        ResetFrameTimer();
        ChangeState(0);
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

    // The frame pacer: nothing is drawn on a late frame.
    if (noah::settings::redrawingBackground || WaitFrame())
    {
        m_rc->Clear(1);

        if (m_rc->BeginScene())
        {
            ((C3dView*)GetView())->Draw(m_rc);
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

        // Fades, then the mouse cursor (action 2 of system\cursors.act).
        if (m_rc->BeginScene())
        {
            DrawTimeAttack();
            m_rc->DrawAct(g_mouse.GetX(), g_mouse.GetY(),
                          (CActRes*)GetResMgr()->Get("system\\cursors.act"),
                          (CSprRes*)GetResMgr()->Get("system\\cursors.spr"),
                          2, 0, 1.0f, 0, 0xFFFFFFFF, 1);
            m_rc->EndScene();
        }

        if (!noah::settings::redrawingBackground)
        {
            CheckScreenshot();
            noah::settings::noteBackgroundScreen(noah::settings::BackgroundScreen::Shop);
            m_rc->Present();
        }

        if (!noah::settings::redrawingBackground && m_desktop->m_open == 0)
        {
            ResetFrameTimer();
            ChangeState(0);
        }
    }
}

// The texts of the two removed modes, in Korean (EUC-KR):
// "there is no sell mode any more" and "there is no appraise mode any
// more".
#define TEXT_NO_SELL_MODE \
    "\xc0\xcc\xc1\xa6 \xc6\xc8\xb1\xe2\xb8\xf0\xb5\xe5 " \
    "\xb1\xd7\xb7\xb1\xb0\xc5 \xbe\xf8\xc0\xbd"
#define TEXT_NO_APPRAISE_MODE \
    "\xc0\xcc\xc1\xa6 \xb0\xa8\xc1\xa4\xb8\xf0\xb5\xe5 " \
    "\xb1\xd7\xb7\xb1\xb0\xc5 \xbe\xf8\xc0\xbd"

void CArcturusFrame::EnterShop()
{
    UIObject* mode;

    // Centre the 640 x 480 layout on the screen.
    g_uiLeft = m_rc->m_halfWidth - 320;
    g_uiTop = m_rc->m_halfHeight - 240;

    g_shopList.Clear();
    g_shopList.Load(m_game.m_shopNumber);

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

    // Only the buy screen is left. The sell and appraise screens of an
    // earlier version were removed; asking for them shows a note.
    switch (m_game.m_callMode)
    {
    case 1:
        mode = new UIBuyMode;
        m_desktop->AddChild(mode);
        m_desktop->Notify(m_desktop, 0xC, m_game.m_shopKind, 0);
        break;
    case 2:
        ShowError(TEXT_NO_SELL_MODE);
        break;
    case 3:
        ShowError(TEXT_NO_APPRAISE_MODE);
        break;
    }
}
