#include "platform/dialogue_history.h"
// field_frame.cpp - the field (game state 0) of CArcturusFrame.
//
// State 0 is where the player walks around a map. Every frame,
// UpdateField reads the function keys, runs the time-attack end label,
// handles the message window and the `choose` menu, moves the world, and
// then draws the map, the overlays and the mouse cursor. The cursor's
// shape (UpdateCursorMode) tells the player what a click will do: walk,
// talk to an actor, look at a model, open the menu, and so on.
//


#include "Common.h"
#include "platform/settings.h"
#include "App.h"
#include "Input.h"
#include "Controller.h"
#include "Actor.h"
#include "RC.h"
#include "Texture.h"
#include "ArcturusView.h"
#include "ArcturusFrame.h"
#include "3dContext.h"
#include "SceneManager.h"
#include "Actor2d.h"
#include "GameData.h"
#include "TextRes.h"
#include "Tokenizer.h"
#include "ResMgr.h"
#include "ActRes.h"
#include "DispBmp.h"
#include "AviPlayer.h"
#include "Session.h"
#include "Wave.h"
#include "ArcturusActor.h"
#include "Arcturus3dActor.h"
#include "TriggerZone.h"
#include <math.h>

// The mouse is over a row of the `choose` menu.
// The file's .bss is in declaration order with the two bools packed
// which VC6 gives only for zero-initialised
// statics; uninitialised ones are ordered by name hash and padded.
static int s_choiceHover = 0;

// A state change asked for during the frame and carried out at
// the start of the next one: 1 the menu, 8 the overview camera.
static int s_request = 0;

// Frames spent on the field. Counted, never read.
static int s_frames = 0;

// F3 and F4 were down last frame, so that holding
// the key steps the compass only once.
static bool s_f3Down = false;
static bool s_f4Down = false;

// Never written, so always "". The first is the
// object name passed with the time-attack label, the second is compared
// with the sky texture name (as s_noSky in camera_state.cpp).
#if defined(ARC_RELEASE_ROTP)
// RotP uses an empty string literal at each of the two sites instead.
#define s_noName ""
#define s_noSky ""
#else
static char s_noName[4] = { 0 };
static char s_noSky[4] = { 0 };
#endif

// Choose which mouse cursor to show, and react to the clicks that do
// not go to the world: the compass, the turning camera, the compass
// button and the right click that opens the menu.
void CArcturusFrame::UpdateCursorMode()
{
    int x;
    int y;
    int type;
    float distance;
    CActor* actorPtr;
    CActor* modelPtr;

    x = g_mouse.GetX();
    y = g_mouse.GetY();

    // The compass ring: a left click marks the next point, a right
    // click the one before. -1 is "no point".
    if (x > 20 && x < 105 && y > 120 && y < 165 && m_compassOn
        && ((CArcturusView*)GetView())->m_keyLock == 0 && m_compassOn)
    {
        m_cursorMode = 7;
        if (g_mouse.GetLeftButton() == 1)
        {
            // BUG-FIELD-007: save the previous choice, not the point count, so the click sound plays only when the choice changes.
            int old = m_compassChoice;
            m_compassChoice++;
            if (m_compassChoice >= m_compassCount)
                m_compassChoice = -1;
            if (m_compassChoice != old)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                // China and the 2001 family play the Korean file name.
                PlayWave("\xb4\xeb\xbb\xe7\xb3\xd1\xb1\xe6\xb6\xa7\xb3\xaa\xbf\xc0\xb4\xc2\xbc\xd2\xb8\xae.wav");
#else
                PlayWave("desanmwydenaohnncwri.wav");
#endif
        }
        else if (g_mouse.GetRightButton() == 1)
        {
            // BUG-FIELD-007: save the previous choice, not the point count.
            int old = m_compassChoice;
            m_compassChoice--;
            if (m_compassChoice < -1)
                m_compassChoice = m_compassCount - 1;
            if (m_compassChoice != old)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                // China and the 2001 family play the Korean file name.
                PlayWave("\xb4\xeb\xbb\xe7\xb3\xd1\xb1\xe6\xb6\xa7\xb3\xaa\xbf\xc0\xb4\xc2\xbc\xd2\xb8\xae.wav");
#else
                PlayWave("desanmwydenaohnncwri.wav");
#endif
        }
        return;
    }

    // Right button held alone: turn the camera with the mouse.
    if (g_mouse.GetLeftButton() == 0 && g_mouse.GetRightButton() != 0
        && ((CArcturusView*)GetView())->m_keyLock == 0)
    {
        m_turning = 1;
        ((CArcturusView*)GetView())->TurnGoalYaw((float)g_mouse.GetDX());
    }
    else if (x > 34 && x < 94 && y > 34 && y < 94
             && ((CArcturusView*)GetView())->m_keyLock == 0
             && m_messageState == 0
             && ((CArcturusView*)GetView())->m_noMap == 0
             && m_compassOn)
    {
        // The compass button: a click opens the overview (state 8).
        m_cursorMode = 7;
        if (g_mouse.GetLeftButton() == 1 && m_playLock == 0)
            s_request = 8;
        return;
    }

    type = g_pickList.HitTest(g_mouse.GetX(), g_mouse.GetY(), &actorPtr, &modelPtr);
    // How far the mouse is from the leader, in pixels.
    distance = sqrt((g_leaderScreenX - x) * (g_leaderScreenX - x)
                    + (y - g_leaderScreenY) * (y - g_leaderScreenY));

    switch (type)
    {
    case 0:
        // Nothing: far from the leader the arrow becomes the walk cursor.
        // `distance` on the left in all three tests: Jewel's /O2 build then
        // keeps the sqrt on the FPU stack (no fstp) and compares
        // with fxch + fcompp. The /Od builds
        // (DVD, China, RotP) compile either order to the same object.
        if (distance > m_rc->m_width * 200 / 640)
            m_cursorMode = 3;
        else
            m_cursorMode = 0;
        break;
    case 1:
        // The ground.
        if (g_mouse.GetLeftButton() == 0)
            m_cursorMode = 4;
        else
            m_cursorMode = 0;
        if (g_mouse.GetRightButton() == 1 && g_mouse.GetLeftButton() == 0
            && m_messageState == 0 && m_choiceCount == 0 && m_playLock == 0
            && m_menuAllowed)
        {
            s_request = 1;
            return;
        }
        break;
    case 2:
        // An actor, close enough to talk to.
        if (distance < m_rc->m_width * 150 / 640)
        {
            m_cursorMode = 1;
            m_cursorActor = actorPtr;
        }
        else
            m_cursorMode = 0;
        break;
    case 3:
        // A model, close enough to look at.
        if (distance < m_rc->m_width * 150 / 640)
        {
            m_cursorMode = 2;
            m_cursorModel = modelPtr;
        }
        else
            m_cursorMode = 0;
        break;
    }

    if (m_turning)
        m_cursorMode = 5;
    if (m_messageState)
        m_cursorMode = 6;
    else if (m_choiceCount)
        m_cursorMode = 7;
}

// The `choose` menu of the field scripts. The rows are
// 20 pixels high. When a row is picked, the script is searched from the
// `choose` line on for `case N` with N = row + 1, skipping nested
// choose ... endchoose blocks, and that case runs.
void CArcturusFrame::UpdateChoice()
{
    RECT rc;

    if (m_choiceCount != 0)
    {
        rc.left = m_choiceLeft;
        rc.right = m_choiceLeft + m_choiceWidth + 10;
        rc.top = m_choiceTop;
        rc.bottom = m_choiceCount * 20 + m_choiceTop + 8;

        if (g_mouse.GetX() > rc.left && g_mouse.GetX() < rc.right
            && g_mouse.GetY() > rc.top + 5 && g_mouse.GetY() < rc.bottom - 5)
        {
            m_choice = (g_mouse.GetY() - rc.top - 5) / 20;
            s_choiceHover = 1;
        }
        else
            s_choiceHover = 0;

        // Up and down wrap around.
        if (g_keyPad->GetButton(0) == KEY_PRESSED
            || g_keyPad->GetButton(0) == KEY_DOUBLE)
        {
            if (m_choice > 0)
                m_choice--;
            else
                m_choice = m_choiceCount - 1;
        }
        if (g_keyPad->GetButton(3) == KEY_PRESSED
            || g_keyPad->GetButton(3) == KEY_DOUBLE)
        {
            if (m_choice < m_choiceCount - 1)
                m_choice++;
            else
                m_choice = 0;
        }

        if (g_keyPad->GetButton(4) == KEY_PRESSED
            || g_keyPad->GetButton(5) == KEY_PRESSED
            || (g_mouse.GetLeftButton() == 1 && s_choiceHover))
        {
            // Reset forgets that the buttons are down, so a click still held
            // would read as a new press next frame and close the message.
            int leftDown = g_mouse.m_down[0];
            int rightDown = g_mouse.m_down[1];
            g_mouse.Reset();
            g_mouse.m_down[0] = leftDown;
            g_mouse.m_down[1] = rightDown;
            if (g_keyPad->GetButton(4) == KEY_PRESSED)
                g_keyPad->Consume(4);
            if (g_keyPad->GetButton(5) == KEY_PRESSED)
                g_keyPad->Consume(5);
            if (m_messageState == 0)
                GetWorld()->m_focus->Message(0, 0xD, 0, 0, 0);
            m_choiceCount = 0;

            int line;
            CTokenizer tok;
            CTextRes* script;

            script = (CTextRes*)GetWorld()->m_script;
            // m_choiceLine is file * 10000 + line.
            line = m_choiceLine % 10000;
            // BUG-FIELD-008: bound every inner line scan to script->m_lines.size()
            // and stop at the menu's own endchoose.
            int scriptSize = (int)script->m_lines.size();
            while (line + 1 < scriptSize)
            {
                ++line;
                std::string s = script->GetLine(line);
                tok.Split(s);
                while (tok.size() == 0 && line + 1 < scriptSize)
                {
                    ++line;
                    s = script->GetLine(line);
                    tok.Split(s);
                }
                if (tok.size() == 0)
                    break;
                tok.ToLower();

                if (tok[0] == "endchoose")
                    break;

                if (tok[0] == "choose")
                {
                    // A nested menu: skip to its endchoose.
                    int depth = 0;
                    while (line + 1 < scriptSize)
                    {
                        ++line;
                        tok.Split(script->GetLine(line));
                        while (tok.size() == 0 && line + 1 < scriptSize)
                        {
                            ++line;
                            tok.Split(script->GetLine(line));
                        }
                        if (tok.size() == 0)
                            break;
                        tok.ToLower();
                        if (tok[0] == "choose")
                            depth++;
                        else if (tok[0] == "endchoose")
                        {
                            if (depth == 0)
                                break;
                            depth--;
                        }
                    }
                    continue;
                }

                if (tok[0] == "case" && tok.size() > 1 && atoi(tok[1].c_str()) - 1 == m_choice)
                {
                    // Run the case in the script of whoever is speaking.
                    if (m_speaker)
                        RunScript(line + m_choiceLine / 10000 * 10000,
                                  m_speakerName, &m_speaker->m_lines);
                    else if (m_speakerZone)
                        RunScript(line + m_choiceLine / 10000 * 10000,
                                  m_speakerName, &m_speakerZone->m_lines);
                    else if (m_speakerModel)
                        RunScript(line + m_choiceLine / 10000 * 10000,
                                  m_speakerName, &m_speakerModel->m_lines);
                    else
                        ShowError("No Saying Actor");
                    break;
                }
            }
        }
    }
}

void CArcturusFrame::TakeSnapshot()
{
    g_session.m_snapshotMap = g_gameFrame->GetScript();
    g_session.m_snapshotPos.x = GetWorld()->GetFocus()->m_pos.x;
    g_session.m_snapshotPos.z = GetWorld()->GetFocus()->m_pos.z;
    g_session.m_snapshotYaw = (int)((CArcturusView*)GetView())->GetYaw();
    g_session.m_playTime = g_session.GetClock() - g_session.m_playBase;
}

void CArcturusFrame::UpdateField()
{
    int mouseX;
    int mouseY;
    int oldF3;
    int oldF4;
    int labelLine;
    CTextRes* scriptRes;
    CSprRes* sprSet;
    CActRes* actObj;

    mouseX = g_mouse.GetX();
    mouseY = g_mouse.GetY();
    if (!noah::settings::redrawingBackground)
    {
    ++s_frames;
    m_turning = 0;

    if (s_request == 1)
    {
        s_request = 0;
        ChangeState(1);
        return;
    }
    if (s_request == 8)
    {
        s_request = 0;
        ChangeState(8);
        return;
    }

    if (IsActionDown(ACTION_CANCEL) && ConfirmQuit() == IDYES)
    {
        if (g_fogEnabled)
            m_rc->SetFog(0);
        g_sceneManager.ChangeScene("title");
        return;
    }

    // F2: the menu (ignore if F1 is held simultaneously so F1+F2 doesn't ping-pong).
    if (IsActionDown(ACTION_DIARY) && !IsActionDown(ACTION_GAME_MODE) && m_playLock == 0 && m_menuAllowed
        && m_messageState == 0 && m_choiceCount == 0)
    {
        s_request = 1;
        return;
    }

    // F5: the overview camera.
    if (IsActionDown(ACTION_OVERVIEW) && ((CArcturusView*)GetView())->m_noMap == 0
        && ((CArcturusView*)GetView())->m_keyLock == 0 && m_compassOn
        && m_playLock == 0)
    {
        s_request = 0;
        ChangeState(8);
        return;
    }

    // F3 and F4 step the compass mark forwards and backwards.
    if (s_f3Down && !IsActionDown(ACTION_COMPASS_NEXT))
        s_f3Down = false;
    if (IsActionDown(ACTION_COMPASS_NEXT) && ((CArcturusView*)GetView())->m_noMap == 0
        && m_compassOn && m_playLock == 0 && !s_f3Down)
    {
        oldF3 = m_compassChoice;
        s_f3Down = true;
        m_compassChoice++;
        if (m_compassChoice >= m_compassCount)
            m_compassChoice = -1;
        if (m_compassChoice != oldF3)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            // China and the 2001 family play the Korean file name.
            PlayWave("\xb4\xeb\xbb\xe7\xb3\xd1\xb1\xe6\xb6\xa7\xb3\xaa\xbf\xc0\xb4\xc2\xbc\xd2\xb8\xae.wav");
#else
            PlayWave("desanmwydenaohnncwri.wav");
#endif
    }
    if (s_f4Down && !IsActionDown(ACTION_COMPASS_PREV))
        s_f4Down = false;
    if (IsActionDown(ACTION_COMPASS_PREV) && ((CArcturusView*)GetView())->m_noMap == 0
        && m_compassOn && m_playLock == 0 && !s_f4Down)
    {
        oldF4 = m_compassChoice;
        s_f4Down = true;
        m_compassChoice--;
        if (m_compassChoice < -1)
            m_compassChoice = m_compassCount - 1;
        if (m_compassChoice != oldF4)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            // China and the 2001 family play the Korean file name.
            PlayWave("\xb4\xeb\xbb\xe7\xb3\xd1\xb1\xe6\xb6\xa7\xb3\xaa\xbf\xc0\xb4\xc2\xbc\xd2\xb8\xae.wav");
#else
            PlayWave("desanmwydenaohnncwri.wav");
#endif
    }

    // The time attack ran out: run the map script's label.
    if (g_timeAttackOn && g_timeAttackStart >= g_timeAttackEnd)
    {
        scriptRes = (CTextRes*)GetWorld()->m_script;
        labelLine = scriptRes->FindLabel("Frame::TimeAttack") + 1;
        if (labelLine != 0)
            RunScript(labelLine, s_noName, &m_mapIfStack);
        g_timeAttackOn = 0;
        return;
    }

    UpdateChoice();

    // A key or click closes a waiting message window.
    if (m_messageState == 5
        && (g_keyPad->GetButton(4) == KEY_PRESSED
            || g_keyPad->GetButton(5) == KEY_PRESSED
            || g_mouse.GetLeftButton() == 1
            || g_mouse.GetRightButton() == 1))
    {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        // China and the 2001 family play the Korean file name.
        PlayWave("\xb4\xeb\xbb\xe7\xb3\xd1\xb1\xe6\xb6\xa7\xb3\xaa\xbf\xc0\xb4\xc2\xbc\xd2\xb8\xae.wav");
#else
        PlayWave("desanmwydenaohnncwri.wav");
#endif
        m_980 = -1;
        if (g_keyPad->GetButton(4) == KEY_PRESSED)
            g_keyPad->Consume(4);
        if (g_keyPad->GetButton(5) == KEY_PRESSED)
            g_keyPad->Consume(5);
        if (m_message.empty())
        {
            m_messageState = 2;
            m_messageLine--;
            while (!m_messageFlow.empty() && m_messageFlow.back() == '\0')
                m_messageFlow.pop_back();
            m_messageTimer = 0;
        }
        else
        {
            // All text shown: close the window and let the speakers'
            // scripts go on.
            m_messageState = 0;
            m_messageTimer = 0;
            m_message.erase();
            if (m_speaker)
                m_speaker->Message(0, 0xD, 0, 0, 0);
            if (m_speakerModel)
                m_speakerModel->Message(0, 0xD, 0, 0, 0);
            if (m_speakerZone)
                m_speakerZone->Resume();
            GetWorld()->m_focus->Message(0, 0xD, 0, 0, 0);
        }
    }

    if (m_game.m_fade == 0 || m_game.m_fade == 3 || m_game.m_fade == 10 || m_game.m_fade == 11)
    {
        GetWorld()->Update();
        GetWorld()->UpdateAfterimages();
        GetWorld()->TickModels();
        GetWorld()->TestZones();
        UpdateMessage();
        TickCaption();
        UpdateEffects();
        ((CArcturusView*)GetView())->UpdateBattle();
    }
    if (m_game.m_fade == 1 || m_game.m_fade == 2)
        ((CArcturusView*)GetView())->UpdateBattle();

    UpdateWeather();
    UpdateCursorMode();

#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA)
    // China and RotP update the ground cursor here, into two floats that
    // only this site uses, then wait for the frame.
    static float s_fieldCursorX;
    static float s_fieldCursorZ;
    GroundCursor(&s_fieldCursorX, &s_fieldCursorZ);
#else
    m_groundCursor = noah::settings::current().fieldCursor;
    if (m_groundCursor)
    {
        static float s_fieldCursorX;
        static float s_fieldCursorZ;
        GroundCursor(&s_fieldCursorX, &s_fieldCursorZ);
    }
#endif
    }
    if (noah::settings::redrawingBackground || WaitFrame())
    {
        if (m_dispBmpOn)
            g_dispBmp.Draw();
        else
        {
            if (m_pictures[0])
            {
                m_rc->Clear(1);
                if (m_rc->BeginScene())
                {
                    for (int i = 0; i < 4; i++)
                        m_rc->DrawPicture(m_pictures[i], i);
                    m_rc->EndScene();
                }
            }
            else if (m_pictures[4])
            {
                m_rc->Clear(1);
                if (m_rc->BeginScene())
                {
                    m_rc->DrawPicture(m_pictures[4], 4);
                    m_rc->EndScene();
                }
            }
            else
                m_rc->Clear(1);

            if (m_rc->BeginScene())
            {
                g_pickList.Clear();
                if (m_moviePlaying)
                {
                    if (!noah::settings::redrawingBackground && m_avi.IsFinished())
                    {
                        m_moviePlaying = 0;
                        m_avi.Stop();
                    }
                    else
                    {
                        if (!noah::settings::redrawingBackground)
                            m_avi.DecodeFrame();
                        RECT rc;
                        rc.top = 0;
                        rc.bottom = m_rc->m_height;
                        rc.left = 0;
                        rc.right = m_rc->m_width;
                        m_rc->DrawMovie(&rc, m_avi.m_left.GetTexture(),
                                        m_avi.m_right.GetTexture(), 1.0f, 0xFFFFFF);
                    }
                }
                else
                {
                    if (((CArcturusView*)GetView())->m_keyLock == 0
                        || ((CArcturusView*)GetView())->m_noMap == 0)
                    {
                        if (((CArcturusView*)GetView())->m_skyName != s_noSky)
                        {
                            m_rc->DrawSky(((CArcturusView*)GetView())->GetYaw(),
                                ((CArcturusView*)GetView())->GetPitch(),
                                g_textures.GetOrLoad(
                                    ((CArcturusView*)GetView())->m_skyName.c_str(), 0));
                        }
                    }
                    ((CArcturusView*)GetView())->Draw(m_rc);
                    DrawWeather(m_rc);
                }
                UpdateFade();
                m_rc->EndScene();
            }
        }

        if (m_rc->BeginScene())
        {
            DrawCompass();
            DrawCaptions();
            m_rc->EndScene();
        }

        if (IsScreenBusy() && m_rc->Lock())
        {
            DrawBattleCaption();
            DrawCrowdText();
            m_rc->Unlock();
        }

        actObj = (CActRes*)GetResMgr()->Get("system\\cursors.act");
        sprSet = (CSprRes*)GetResMgr()->Get("system\\cursors.spr");

        if (m_rc->BeginScene())
        {
            DrawActionMode();
            DrawTimeAttack();
            if ((m_messageState == 5 || m_messageState == 7) && !noah::dialogue::hideMessageBox())
                DrawMoreMark(m_rc, m_rc->m_width - 40, m_rc->m_height - 30);

            // BUG-UI-006: draw the field cursor with zWrite=0 so a rotated cursor does not stamp z=1e-6 into the depth buffer.
            if (m_choiceCount == 0 && (m_game.m_fade == 0 || m_game.m_fade == 10 || m_game.m_fade == 11))
            {
                if (m_cursorMode == 0 || m_cursorMode == 3)
                {
                    // The walk cursor points away from the leader.
                    int angle = (int)RadToDeg((float)atan2(
                        (double)(mouseX - g_leaderScreenX),
                        (double)(g_leaderScreenY - mouseY)));
                    if (m_cursorMode == 6)
                        m_rc->DrawAct(mouseX, mouseY, actObj, sprSet, 1, 0, 1.0f,
                                      angle, 0xFFFFFFFF, 0);
                    else if (m_cursorMode == 7)
                        m_rc->DrawAct(mouseX, mouseY, actObj, sprSet, 2, 0, 1.0f,
                                      angle, 0xFFFFFFFF, 0);
                    else
                        m_rc->DrawAct(mouseX, mouseY, actObj, sprSet, m_cursorMode, 0,
                                      1.0f, angle, 0xFFFFFFFF, 0);
                }
                else
                {
                    if (m_cursorMode == 6)
                        m_rc->DrawAct(mouseX, mouseY, actObj, sprSet, 1, 0, 1.0f, 0,
                                      0xFFFFFFFF, 0);
                    else if (m_cursorMode == 7)
                        m_rc->DrawAct(mouseX, mouseY, actObj, sprSet, 2, 0, 1.0f, 0,
                                      0xFFFFFFFF, 0);
                    else
                        m_rc->DrawAct(mouseX, mouseY, actObj, sprSet, m_cursorMode, 0,
                                      1.0f, 0, 0xFFFFFFFF, 0);
                }
            }
            else
                m_rc->DrawAct(mouseX, mouseY, actObj, sprSet, 0, 0, 1.0f, 0,
                              0xFFFFFFFF, 0);
            m_rc->EndScene();
        }

        if (!noah::settings::redrawingBackground)
        {
            CheckScreenshot();
            noah::settings::noteBackgroundScreen(noah::settings::BackgroundScreen::Field);
            m_rc->Present();
        }
    }
}
