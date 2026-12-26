// camera_state.cpp - the overview camera (game state 8, key F5).
//
// F5 on the field enters state 8. EnterOverview saves the camera and sets
// new goals: north up, straight down (pitch -90), high above the leader.
// The view's own smoothing (CArcturusView::UpdateField) then flies the
// camera there. Once it has arrived, a cancel key or click starts the way
// back (LeaveOverview), and when the pitch is back within half a degree
// of the saved one, the game returns to the field (state 0).

#include "Common.h"
#include "platform/settings.h"
#include <math.h>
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

// Declared in reverse of the original's .bss order (precompiled-header layout).
// Compared with the sky texture name. Nothing writes it, so it is always
// the empty string, and the test means "the view has a sky".
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
// RotP and the 2001 family compare against the "" literal instead of a
// variable, so this has no storage of its own there.
#define s_noSky ""
#else
char s_noSky[4];
#endif

// The fog was on when the overview started (the overview turns
// it off and LeaveOverview puts it back).
bool s_fogWasOn;

void CArcturusFrame::UpdateOverview()
{
    int mouseX;
    int mouseY;

    if (!noah::settings::redrawingBackground)
    {

    if (IsActionDown(ACTION_CANCEL) && ConfirmQuit() == IDYES)
    {
        g_sceneManager.ChangeScene("title");
        return;
    }

    // Read but not used.
    mouseX = g_mouse.GetX();
    mouseY = g_mouse.GetY();

    // The cancel keys only work once the camera is high enough (within
    // one unit of the goal set by EnterOverview) and the way back has not
    // started yet.
    // (The compiler keeps the GetDistance result in a temporary while it
    // calls GetWorld for the right side.)
    if (((CArcturusView*)GetView())->GetDistance()
            >= 600.0f - GetWorld()->m_focus->m_pos.y - 1.0f
        && m_overviewTime == -1.0f)
    {
        if (g_mouse.GetRightButton() == KEY_PRESSED
            || g_mouse.GetLeftButton() == KEY_PRESSED
            || g_keyPad->GetButton(BUTTON_ACTION0) == KEY_PRESSED
            || g_keyPad->GetButton(BUTTON_ACTION0) == KEY_DOUBLE
            || g_keyPad->GetButton(BUTTON_ACTION1) == KEY_PRESSED
            || g_keyPad->GetButton(BUTTON_ACTION1) == KEY_DOUBLE
            || IsActionDown(ACTION_OVERVIEW)
#if defined(ARC_FAMILY_2001)
            // The 2001 family tests F1 and F2 in the same condition.
            || IsActionDown(ACTION_GAME_MODE) || IsActionDown(ACTION_DIARY))
        {
            ResetFrameTimer();
            LeaveOverview();
        }
#else
            )
        {
            ResetFrameTimer();
            LeaveOverview();
        }
        else if (IsActionDown(ACTION_GAME_MODE) || IsActionDown(ACTION_DIARY))
        {
            ResetFrameTimer();
            LeaveOverview();
        }
#endif
    }

    // BUG-CAM-003: return to the field only once both the pitch and the
    // look-at target have glided to the normal 50-unit field clamp.
    if (m_overviewTime != -1.0f)
    {
        CArcturusView* view = (CArcturusView*)GetView();
        m_overviewTime += 1.0f;
        if (view->GetPitch() - 0.5f < m_savedPitch
            && view->GetPitch() + 0.5f > m_savedPitch)
        {
            bool targetReached = true;
            if (view->m_follow)
            {
                CVector goal = view->m_follow->m_pos;
                goal.x = max(goal.x, m_minX + 50.0f);
                goal.x = min(goal.x, m_maxX - 50.0f);
                goal.z = max(goal.z, m_minZ + 50.0f);
                goal.z = min(goal.z, m_maxZ - 50.0f);
                CVector cur = view->GetTarget();
                if (fabs(cur.x - goal.x) >= 1.0f || fabs(cur.z - goal.z) >= 1.0f)
                    targetReached = false;
            }
            if (targetReached || m_overviewTime > 120.0f)
            {
                ChangeState(0);
                return;
            }
        }
    }

    // BUG-CAM-003: glide with the normal 50-unit field margin while exiting overview.
    ((CArcturusView*)GetView())->UpdateField(
        m_overviewTime != -1.0f ? 50.0f : 150.0f);
    UpdateEffects();

    }

    if (noah::settings::redrawingBackground || WaitFrame())
    {
        m_rc->Clear(1);
        if (m_rc->BeginScene())
        {
            g_pickList.Clear();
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
            ((CArcturusView*)GetView())->DrawPlain(m_rc);
            DrawCompass();
            DrawTimeAttack();
            m_rc->EndScene();
        }
        if (!noah::settings::redrawingBackground)
        {
            CheckScreenshot();
            noah::settings::noteBackgroundScreen(noah::settings::BackgroundScreen::Overview);
            m_rc->Present();
        }
    }
}

void CArcturusFrame::EnterOverview()
{
    int yaw;

    s_fogWasOn = false;

    m_savedYaw = ((CArcturusView*)GetView())->GetYaw();
    m_savedDistance = ((CArcturusView*)GetView())->GetGoalDistance();
    m_savedPitch = ((CArcturusView*)GetView())->GetPitch();
    m_savedDistanceStep = ((CArcturusView*)GetView())->m_distanceStep;
    ((CArcturusView*)GetView())->m_distanceStep = 20.0f;

    // Turn the camera so that the map's north is up.
    yaw = -m_compassAngle;
    while (yaw >= 360)
        yaw -= 360;
    while (yaw < 0)
        yaw += 360;
    ((CArcturusView*)GetView())->SetGoalYaw((float)yaw);
    ((CArcturusView*)GetView())->SetGoalDistance(
        600.0f - GetWorld()->m_focus->m_pos.y);
    ((CArcturusView*)GetView())->SetGoalPitch(-90.0f);

    m_overviewTime = -1.0f;

    if (g_fogEnabled)
    {
        s_fogWasOn = true;
        m_rc->SetFog(0);
    }
}

void CArcturusFrame::LeaveOverview()
{
    ((CArcturusView*)GetView())->SetGoalYaw(m_savedYaw);
    ((CArcturusView*)GetView())->SetGoalDistance(m_savedDistance);
    ((CArcturusView*)GetView())->SetGoalPitch(m_savedPitch);
    ((CArcturusView*)GetView())->m_distanceStep = m_savedDistanceStep;
    m_rc->SetFog(s_fogWasOn);
    m_overviewTime = 0;
}
