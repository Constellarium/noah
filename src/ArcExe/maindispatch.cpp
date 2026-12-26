// maindispatch.cpp - the system screen (game state 7) and the
// scenario select screen (game state 9).
//
// State 7 is entered by the field commands callitembox, callparty,
// callsave and callload, which put 1 to 4 into m_callMode. Like the
// menu, it keeps the field picture and puts a UIDesktop with one page
// on top of it. Before that, EnterSystemScreen makes the thumbnail that
// a save stores. The screen returns to the state it came from.
//
// State 9 is entered by callscenarioselect N, which puts the act N
// (1 or 2) into m_scenarioAct. The player clicks one of two scenarios;
// the click changes the map.
//


#include <stdio.h>
#include "Common.h"
#include "platform/settings.h"
#include "App.h"
#include "Input.h"
#include "Controller.h"
#include "RC.h"
#include "ResMgr.h"
#include "Texture.h"
#include "TgaTexture.h"
#include "3dView.h"
#include "ArcturusFrame.h"
#include "SceneManager.h"
#include "UI.h"
#include "Shop.h"

void CArcturusFrame::UpdateSystemScreen()
{
    int mouseX;
    int mouseY;

    mouseX = g_mouse.GetX();
    mouseY = g_mouse.GetY();

    if (!noah::settings::redrawingBackground)
    {
    TakeSnapshot();

    if (IsActionDown(ACTION_GAME_MODE) || IsActionDown(ACTION_OVERVIEW))
    {
        m_rc->FreeBuckets();
        ResetFrameTimer();
        ChangeState(m_prevState);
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

    if (m_rc->Lock())
    {
        m_rc->RestoreRect(0, 0, 0, m_rc->m_width, m_rc->m_height);
        m_rc->Unlock();
    }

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
        noah::settings::noteBackgroundScreen(noah::settings::BackgroundScreen::System);
        m_rc->Present();
    }

    if (!noah::settings::redrawingBackground && m_desktop->m_open == 0)
    {
        ResetFrameTimer();
        ChangeState(m_prevState);
    }
}

// "Making the screenshot failed", in Korean (EUC-KR).
#define TEXT_THUMBNAIL_FAILED \
    "\xbd\xba\xc5\xa9\xb8\xb0 \xbc\xa6 \xb8\xb8\xb5\xe9\xb1\xe2 \xbd\xc7\xc6\xd0"

void CArcturusFrame::EnterSystemScreen()
{
    UIObject* loadMode;
    UIObject* saveMode;
    UIObject* itemBoxMode;
    UIObject* partyMode;

    g_uiLeft = m_rc->m_halfWidth - 320;
    g_uiTop = m_rc->m_halfHeight - 240;

    m_rc->Clear(0);
    if (m_rc->BeginScene())
    {
        ((C3dView*)GetView())->Draw(m_rc);
        if (!m_rc->MakeThumbnail())
            ShowError(TEXT_THUMBNAIL_FAILED);
        m_rc->EndScene();
    }

    // Kept so UpdateSystemScreen can put the field picture back every frame.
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

    // The page that the field command asked for. Any other value leaves
    // the desktop empty.
    switch (m_game.m_callMode)
    {
    case 1:
        itemBoxMode = new UIItemBoxMode;
        m_desktop->AddChild(itemBoxMode);
        m_desktop->Notify(m_desktop, 0xC, 0, 0);
        break;
    case 2:
        partyMode = new UIPartyMode;
        m_desktop->AddChild(partyMode);
        m_desktop->Notify(m_desktop, 0xC, 0, 0);
        break;
    case 3:
        saveMode = new UISaveMode;
        m_desktop->AddChild(saveMode);
        m_desktop->Notify(m_desktop, 0xC, 0, 0);
        break;
    case 4:
        loadMode = new UILoadMode;
        m_desktop->AddChild(loadMode);
        m_desktop->Notify(m_desktop, 0xC, 0, 0);
        break;
    }
}

void CArcturusFrame::EnterScenarioSelect()
{
    char fileName[80];
    int i;

    for (i = 1; i < 12; i++)
    {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        // China and the 2001 family use the Korean file name.
        sprintf(fileName, "scenario\\\xbd\xc3\xb3\xaa\xb8\xae\xbf\xc0\xbc\xbf\xb7\xba\xc6\xae%d.tga", i);
#else
        sprintf(fileName, "scenario\\sinariohsllgtu%d.tga", i);
#endif
        g_tgaTextures.Get(fileName);
    }
}

void CArcturusFrame::UpdateScenarioSelect()
{
    POINT stretch;
    CTexture* tiles[4];
    POINT pct;
    int region;
    int mouseY;
    int mouseX;
    float alpha;
    RECT rect;
    char fileName[40];

    // This fade value is computed below but never used.
    alpha = 1.0f;
    mouseX = g_mouse.GetX();
    mouseY = g_mouse.GetY();
    region = 0;

    if (!noah::settings::redrawingBackground)
    {
#if defined(ARC_FAMILY_2001)
    // The 2001 family only: F1 or F5 leaves the screen at once, as in
    // UpdateShop.
    if (IsActionDown(ACTION_GAME_MODE) || IsActionDown(ACTION_OVERVIEW))
    {
        ResetFrameTimer();
        ChangeState(0);
        return;
    }
#endif

    }

    // The frame pacer: nothing is drawn on a late frame.
    if (noah::settings::redrawingBackground || WaitFrame())
    {
        m_rc->Clear(1);
        if (m_rc->BeginScene())
        {
#if !defined(ARC_FAMILY_2001)
            // The result is dead either way, but with this test VC6 /O2
            // inlines _Tidy at the tranquilee_night ChangeScene; without
            // it the body matches the later releases. The 2001 family
            // does not have this test.
            if (m_game.m_stateTime < 200)
                alpha = m_game.m_stateTime / 200.0f;
#endif

            // The region under the mouse, from the position in percent of
            // the screen. Region 2 exists only in act 1, region 3 only in
            // act 2.
            pct.x = mouseX * 100 / m_rc->m_width;
            pct.y = mouseY * 100 / m_rc->m_height;
            if (pct.x > 26 && pct.x < 40 && pct.y > 46 && pct.y < 80)
                region = 1;
            else if (pct.x > 59 && pct.x < 72 && pct.y > 49 && pct.y < 74
                     && m_game.m_scenarioAct == 1)
                region = 2;
            else if (pct.x > 60 && pct.x < 75 && pct.y > 20 && pct.y < 45
                     && m_game.m_scenarioAct == 2)
                region = 3;
            else
                region = 0;

            if (region == 0)
            {
                tiles[0] = g_textures.GetOrLoad("scenario\\sselect01.bmp", 0);
                tiles[1] = g_textures.GetOrLoad("scenario\\sselect02.bmp", 0);
                tiles[2] = g_textures.GetOrLoad("scenario\\sselect03.bmp", 0);
                tiles[3] = g_textures.GetOrLoad("scenario\\sselect04.bmp", 0);
            }
            else if (m_game.m_scenarioAct == 1)
            {
                if (region == 1)
                {
                    tiles[0] = g_textures.GetOrLoad("scenario\\sselecta1.bmp", 0);
                    tiles[1] = g_textures.GetOrLoad("scenario\\sselecta2.bmp", 0);
                    tiles[2] = g_textures.GetOrLoad("scenario\\sselecta3.bmp", 0);
                    tiles[3] = g_textures.GetOrLoad("scenario\\sselecta4.bmp", 0);
                }
                else if (region == 2)
                {
                    tiles[0] = g_textures.GetOrLoad("scenario\\sselectb1.bmp", 0);
                    tiles[1] = g_textures.GetOrLoad("scenario\\sselectb2.bmp", 0);
                    tiles[2] = g_textures.GetOrLoad("scenario\\sselectb3.bmp", 0);
                    tiles[3] = g_textures.GetOrLoad("scenario\\sselectb4.bmp", 0);
                }
            }
            else
            {
                if (region == 3)
                {
                    tiles[0] = g_textures.GetOrLoad("scenario\\sselectc1.bmp", 0);
                    tiles[1] = g_textures.GetOrLoad("scenario\\sselectc2.bmp", 0);
                    tiles[2] = g_textures.GetOrLoad("scenario\\sselectc3.bmp", 0);
                    tiles[3] = g_textures.GetOrLoad("scenario\\sselectc4.bmp", 0);
                }
                else if (region == 1)
                {
                    tiles[0] = g_textures.GetOrLoad("scenario\\sselectd1.bmp", 0);
                    tiles[1] = g_textures.GetOrLoad("scenario\\sselectd2.bmp", 0);
                    tiles[2] = g_textures.GetOrLoad("scenario\\sselectd3.bmp", 0);
                    tiles[3] = g_textures.GetOrLoad("scenario\\sselectd4.bmp", 0);
                }
            }

            // DrawTexture puts texture row 0 at rect.bottom, so the smaller
            // screen y goes into `bottom` for these .bmp quarters.
            rect.bottom = 0;
            rect.top = m_rc->m_halfHeight;
            rect.left = 0;
            rect.right = m_rc->m_halfWidth;
            m_rc->DrawTexture(&rect, tiles[0], 1.0f, 0xFFFFFF, 1, 1);

            rect.bottom = 0;
            rect.top = m_rc->m_halfHeight;
            rect.left = m_rc->m_halfWidth;
            rect.right = m_rc->m_width;
            m_rc->DrawTexture(&rect, tiles[1], 1.0f, 0xFFFFFF, 1, 1);

            rect.bottom = m_rc->m_halfHeight;
            rect.top = m_rc->m_height;
            rect.left = 0;
            rect.right = m_rc->m_halfWidth;
            m_rc->DrawTexture(&rect, tiles[2], 1.0f, 0xFFFFFF, 1, 1);

            rect.bottom = m_rc->m_halfHeight;
            rect.top = m_rc->m_height;
            rect.left = m_rc->m_halfWidth;
            rect.right = m_rc->m_width;
            m_rc->DrawTexture(&rect, tiles[3], 1.0f, 0xFFFFFF, 1, 1);

            // The title animation over the first 200 frames: it shrinks in
            // (0-99), rests (100-150), then grows and fades out (151-199).
            if (m_game.m_stateTime < 200)
            {
                if (m_game.m_stateTime > 150)
                {
                    stretch.x = m_rc->m_width / 50 * (m_game.m_stateTime - 150);
                    stretch.y = m_rc->m_height / 50 * (m_game.m_stateTime - 150);
                }
                else if (m_game.m_stateTime < 100)
                {
                    stretch.x = -(m_rc->m_width / 200 * (m_game.m_stateTime - 100));
                    stretch.y = 0;
                }
                else
                {
                    stretch.x = stretch.y = 0;
                }

                // A black copy of the last picture that slides down and
                // fades (frames 101-199), drawn below the title.
                if (m_game.m_stateTime < 200 && m_game.m_stateTime > 100)
                {
                    rect.top = m_rc->m_halfHeight - 64 + (m_game.m_stateTime - 100) / 2;
                    rect.bottom = m_rc->m_halfHeight + 64 + (m_game.m_stateTime - 100) / 2;
                    rect.left = m_rc->m_halfWidth - 246;
                    rect.right = m_rc->m_halfWidth + 266;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                    // China and the 2001 family use the Korean file name.
                    sprintf(fileName, "scenario\\\xbd\xc3\xb3\xaa\xb8\xae\xbf\xc0\xbc\xbf\xb7\xba\xc6\xae" "11.tga");
#else
                    sprintf(fileName, "scenario\\sinariohsllgtu11.tga");
#endif
                    m_rc->DrawTexture(&rect, g_tgaTextures.Get(fileName),
                                      1.0f - (m_game.m_stateTime - 100) / 100.0f, 0, 1, 1);
                }

                // The title: pictures 1-10 every 8 frames, then picture 11.
                // For the .tga pictures the smaller y goes into `top`.
                rect.top = m_rc->m_halfHeight - 64 - stretch.y;
                rect.bottom = m_rc->m_halfHeight + stretch.y + 64;
                rect.left = m_rc->m_halfWidth - 256 - stretch.x;
                rect.right = m_rc->m_halfWidth + stretch.x + 256;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                // China and the 2001 family use the Korean file name.
                sprintf(fileName, "scenario\\\xbd\xc3\xb3\xaa\xb8\xae\xbf\xc0\xbc\xbf\xb7\xba\xc6\xae%d.tga",
#else
                sprintf(fileName, "scenario\\sinariohsllgtu%d.tga",
#endif
                        m_game.m_stateTime / 8 + 1 < 11 ? m_game.m_stateTime / 8 + 1 : 11);
                m_rc->DrawTexture(&rect, g_tgaTextures.Get(fileName),
                                  m_game.m_stateTime < 150
                                      ? 1.0f
                                      : 1.0f - (m_game.m_stateTime - 150) / 50.0f,
                                  0xFFFFFF, 1, 1);
            }

            // A click on a region starts that scenario's map. Every act
            // other than 1 is treated as act 2.
            if (!noah::settings::redrawingBackground && g_mouse.GetLeftButton() == KEY_PRESSED && region)
            {
                if (m_game.m_scenarioAct == 1)
                {
                    if (region == 1)
#if defined(ARC_RELEASE_E3)
                    {
                        // E3 2001: the branch is empty, so the demo cannot
                        // start this scenario. The call is still in the
                        // source but dead: it spends the /O2 inline budget,
                        // and its literal is dropped. The braces are
                        // E3-only: in Limited Edition they change the code
                        // of this function.
                        if (0)
                            g_sceneManager.ChangeScene("dome_premier_office");
                    }
#else
                        g_sceneManager.ChangeScene("dome_premier_office");
#endif
                    else if (region == 2)
                        g_sceneManager.ChangeScene("tranquilee_night");
                }
                else
                {
                    if (region == 3)
                        g_sceneManager.ChangeScene("2_emperor_tomb_entrance");
                    else if (region == 1)
                        g_sceneManager.ChangeScene("thyatira_inter");
                }
            }

            m_rc->DrawAct(mouseX, mouseY,
                          (CActRes*)GetResMgr()->Get("system\\cursors.act"),
                          (CSprRes*)GetResMgr()->Get("system\\cursors.spr"),
                          2, 0, 1.0f, 0, 0xFFFFFFFF, 1);
            m_rc->EndScene();
        }
        if (!noah::settings::redrawingBackground)
        {
            noah::settings::noteBackgroundScreen(noah::settings::BackgroundScreen::Scenario);
            m_rc->Present();
        }
    }
}
