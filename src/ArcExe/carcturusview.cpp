// carcturusview.cpp - the game camera.
//
// CArcturusView is the camera the game itself uses (C3dView is the
// engine's). See ArcturusView.h for the members.
//


#include "Common.h"
#include <math.h>
#include "ArcturusView.h"
#include "ArcturusFrame.h"
#include "3dContext.h"
#include "Actor.h"
#include "AnimModel.h"
#include "Controller.h"
#include "platform/actions.h"
#include "platform/bindings.h"
#include "Ground.h"
#include "RC.h"
#include "Actor2d.h"
#include "MacroActor.h"

// The static registrar instance.
IMPLEMENT_FACTORY(CArcturusView)

// Four bytes of zeroed data, used once as an empty name.
// Explicit zero-init keeps it in .bss but after the registrar; a plain
// uninitialized object goes first and costs 8 bytes of alignment pad.
static char s_noName[4] = { 0, 0, 0, 0 };

CArcturusView::CArcturusView()
{
    m_speed        = 2.0f;
    m_yawStep      = 5.0f;
    m_pitchStep    = 2.0f;
    m_distanceStep = 1.0f;
    m_keyLock      = 0;
    m_noMap          = 0;
    m_follow       = 0;
    m_10C          = 0;
    m_skyName = s_noName;

    // Two fixed views of the origin: from 35 degrees above, 15 units
    // away, and from 71.565 degrees (atan 3), 20 units away. DrawModel
    // uses the first; the second is not read in this file.
    CVector pos;
    CVector eye;
    CMatrix mat;
    mat.SetRotationX(DegToRad(35.0f));
    mat.RotateY(DegToRad(0.0f));
    pos.Set(0.0f, 0.0f, 15.0f);
    eye.Transform(pos, mat);
    m_modelView.LookAt(eye, CVector(0.0f, 0.0f, 0.0f), CVector(0.0f, 1.0f, 0.0f));

    mat.SetRotationX(DegToRad(71.565f));
    mat.RotateY(DegToRad(0.0f));
    pos.Set(0.0f, 0.0f, 20.0f);
    eye.Transform(pos, mat);
    m_modelView2.LookAt(eye, CVector(0.0f, 0.0f, 0.0f), CVector(0.0f, 1.0f, 0.0f));
}

CArcturusView::~CArcturusView()
{
}

// Draw a model at screen position (x, y), turned by `angle` (degrees,
// x y z) and seen through m_modelView. The battle HUD uses it for a
// 3D monster's portrait. The light is baked into the model the first
// time only (m_lit).
void CArcturusView::DrawModel(CRC* rc, int x, int y, C3dAnimModelRes* res,
                              float scale, CVector angle, int mode, int frame)
{
    float factor = 0.025f;
    int transFlag = 0;
    float magnify = factor * res->m_scale * scale;
    CVector offset = res->m_offset;
    offset *= factor * scale;

    CMatrix m;
    m.SetScale(magnify, magnify, magnify);
    m.Translate(offset);
    m.RotateY(DegToRad(angle.y));
    m.RotateX(DegToRad(angle.x));
    m.RotateZ(DegToRad(angle.z));
    m.Translate(CVector(0.0f, 0.0f, 0.0f));

    CMatrix world;
    world.Multiply(m, m_modelView);

    if (res->m_lit == 0)
    {
        CVector lightDir;
        CVector color;
        CVector ambient;
        lightDir.Set(1.0f, 1.0f, 0.0f);
        lightDir.Normalize();
        color.Set(1.0f, 1.0f, 1.0f);
        ambient.Set(0.45f, 0.45f, 0.45f);
        int shade = res->m_shadeType;
        int alpha = res->m_alpha;
        res->GetRoot()->Light(world, frame, lightDir, color, ambient, shade, alpha);
        res->m_lit = 1;
    }

    if (res->m_alpha != 0xFF)
        transFlag = 1;

    DrawAnimNode(rc, world, frame, res->GetRoot(), transFlag, mode, 0, 0, 0,
                 x - rc->m_centerX, y - rc->m_centerY,
                 640.0f / rc->m_width, 480.0f / rc->m_height);
    rc->DrawCutoutFaces();
    rc->DrawTranslucentFaces();
}

void CArcturusView::SetTarget(CVector pos)
{
    m_cur.target  = pos;
    m_goal.target = pos;
}

// The battle camera: no smoothing for the look-at point, which jumps to
// the follow target (kept 50 units inside the map bounds). The turn keys
// change the goal yaw by 45 degrees; the zoom keys change the current
// distance by 5 while they are down.
static float s_stickZoom = 0.0f;
static bool s_stickZoomSaved = false;
static float s_stickZoomGoal = 300.0f;

void CArcturusView::UpdateBattle()
{
    C2dActor* follow = m_follow;
    CVector pos = follow->m_pos;
    CArcturusFrame* frame = g_gameFrame;

    pos.x = max(pos.x, frame->m_minX + 50.0f);
    pos.x = min(pos.x, frame->m_maxX - 50.0f);
    pos.z = max(pos.z, frame->m_minZ + 50.0f);
    pos.z = min(pos.z, frame->m_maxZ - 50.0f);
    m_cur.target.Set(pos.x, pos.y, pos.z);
    m_goal.target.Set(pos.x, pos.y, pos.z);

    if (!m_keyLock)
    {
        bool swapCam = noah::bindings::swapCameraControls();
        static int s_stickTurnSide = 0;
        static int s_stickZoomSide = 0;
        float stickTurn = PadRightX();
        float stickZoom = PadRightY();
        if (swapCam)
        {
            if (PadShoulderLeft())
                m_goal.yaw += 1.5f;
            if (PadShoulderRight())
                m_goal.yaw -= 1.5f;
            int side = stickTurn < -0.5f ? -1 : (stickTurn > 0.5f ? 1 : 0);
            if (side != 0 && side != s_stickTurnSide)
                m_goal.yaw -= side * 45.0f;
            s_stickTurnSide = side;
        }
        else
        {
            if (g_keyPad->GetButton(BUTTON_TURN_CCW) == KEY_PRESSED
                || g_keyPad->GetButton(BUTTON_TURN_CCW) == KEY_DOUBLE)
                m_goal.yaw += 45.0f;
            if (g_keyPad->GetButton(BUTTON_TURN_CW) == KEY_PRESSED
                || g_keyPad->GetButton(BUTTON_TURN_CW) == KEY_DOUBLE)
                m_goal.yaw -= 45.0f;
            if (stickTurn != 0.0f)
                m_goal.yaw -= stickTurn * 3.0f;
        }
        bool zoomOut = g_keyPad->GetButton(BUTTON_ZOOM_OUT) != 0;
        bool zoomIn = g_keyPad->GetButton(BUTTON_ZOOM_IN) != 0;
        float start = m_cur.distance;
        bool stickZoomHeld = false;
        if (swapCam)
        {
            if (PadTriggerOut())
            {
                m_cur.distance += 5.0f;
                zoomOut = true;
            }
            if (PadTriggerIn())
            {
                m_cur.distance -= 5.0f;
                zoomIn = true;
            }
            int zside = stickZoom < -0.5f ? -1 : (stickZoom > 0.5f ? 1 : 0);
            if (zside != 0 && zside != s_stickZoomSide)
                m_cur.distance += zside * 15.0f;
            s_stickZoomSide = zside;
            stickZoom = 0.0f;
        }
        else
        {
            if (zoomOut)
                m_cur.distance += 5.0f;
            if (zoomIn)
                m_cur.distance -= 5.0f;
            if (stickZoom != 0.0f)
                m_cur.distance += stickZoom * 5.0f;
            stickZoomHeld = stickZoom != 0.0f;
        }
        if (swapCam && (zoomOut || zoomIn))
            stickZoomHeld = true;

        if (s_stickZoomSaved && m_goal.distance != s_stickZoomGoal)
            s_stickZoomSaved = false;

        // Halfway between 250-320 and 150-450.
        const float minD = 200.0f;
        const float maxD = 385.0f;
        if (zoomOut || zoomIn || stickZoom != 0.0f)
        {
            if (m_cur.distance < minD && (start >= minD || m_cur.distance < start))
                m_cur.distance = start < minD ? start : minD;
            if (m_cur.distance > maxD && (start <= maxD || m_cur.distance > start))
                m_cur.distance = start > maxD ? start : maxD;
        }
        if (stickZoomHeld)
        {
            if (m_cur.distance < minD)
                m_cur.distance = minD;
            if (m_cur.distance > maxD)
                m_cur.distance = maxD;
            m_goal.distance = m_cur.distance;
            s_stickZoomSaved = true;
            s_stickZoomGoal = m_goal.distance;
        }
        else if (s_stickZoomSaved || ((zoomOut || zoomIn) && noah::bindings::keyboardZoomHold()))
        {
            if (zoomOut || zoomIn)
            {
                if (m_cur.distance < minD)
                    m_cur.distance = minD;
                if (m_cur.distance > maxD)
                    m_cur.distance = maxD;
                m_goal.distance = m_cur.distance;
                s_stickZoomSaved = true;
            }
            if (m_goal.distance < minD)
                m_goal.distance = minD;
            if (m_goal.distance > maxD)
                m_goal.distance = maxD;
            s_stickZoomGoal = m_goal.distance;
            // Keep held button zoom inside the limit once the stick has saved a zoom.
            if (zoomOut || zoomIn)
            {
                if (m_cur.distance < minD)
                    m_cur.distance = minD;
                if (m_cur.distance > maxD)
                    m_cur.distance = maxD;
            }
        }
    }

    Ease();
    BuildMatrix();
}

// One step of the cutscene camera. Each value moves towards its goal by
// at most one step a frame, so the camera pans at a constant speed.
void CArcturusView::UpdateCutscene()
{
    CVector diff;
    float move;
    CArcturusFrame* frame = g_gameFrame;

    if (m_follow)
    {
        C2dActor* actor = m_follow;
        CVector target = actor->m_pos;
        m_goal.target.Set(target.x, target.y, target.z);
    }

    diff = m_goal.target - m_cur.target;
    if (diff.Length() > 1.0f)
    {
        diff.Normalize();
        diff *= m_speed;
        m_cur.target += diff;
    }
    else
        m_cur.target = m_goal.target;

    m_cur.target.x = max(m_cur.target.x, frame->m_minX + 50.0f);
    m_cur.target.x = min(m_cur.target.x, frame->m_maxX - 50.0f);
    m_cur.target.z = max(m_cur.target.z, frame->m_minZ + 50.0f);
    m_cur.target.z = min(m_cur.target.z, frame->m_maxZ - 50.0f);

    // Yaw: the gap, wrapped to 0..360, decides the shorter way round.
    float step = m_goal.yaw - m_cur.yaw;
    if (step < 0.0f)
        step += 360.0f;
    if (step > 360.0f)
        step -= 360.0f;
    if (step > m_yawStep && step < 360.0f - m_yawStep)
    {
        if (step > 0.0f && step < 180.0f)
            step = m_yawStep;
        else
            step = -m_yawStep;
        m_cur.yaw += step;
    }

    // BUG-CAM-002: use floating-point fabs() instead of integer abs() for distance and pitch steps.
    if (fabs(m_goal.distance - m_cur.distance) > m_distanceStep)
    {
        if (m_goal.distance > m_cur.distance)
            move = m_distanceStep;
        else
            move = -m_distanceStep;
        m_cur.distance += move;
    }

    if (fabs(m_goal.pitch - m_cur.pitch) > m_pitchStep)
    {
        if (m_goal.pitch > m_cur.pitch)
            step = m_pitchStep;
        else
            step = -m_pitchStep;
        m_cur.pitch += step;
    }

    BuildMatrix();
}

// The field camera: UpdateCutscene with a 150-unit margin, and the ease
// step of C3dView on top.
void CArcturusView::UpdateField(float edgeMargin)
{
    CVector diff;
    float move;
    CArcturusFrame* frame = g_gameFrame;

    if (m_follow)
    {
        C2dActor* actor = m_follow;
        CVector target = actor->m_pos;
        // BUG-CAM-003: when gliding back to the field (edgeMargin != 150),
        // clamp the goal target too so Ease() settles on the exact field clamp.
        if (edgeMargin != 150.0f)
        {
            target.x = max(target.x, frame->m_minX + edgeMargin);
            target.x = min(target.x, frame->m_maxX - edgeMargin);
            target.z = max(target.z, frame->m_minZ + edgeMargin);
            target.z = min(target.z, frame->m_maxZ - edgeMargin);
        }
        m_goal.target.Set(target.x, target.y, target.z);
    }

    diff = m_goal.target - m_cur.target;
    if (diff.Length() > 1.0f)
    {
        diff.Normalize();
        diff *= m_speed;
        m_cur.target += diff;
    }
    else
        m_cur.target = m_goal.target;

    // BUG-CAM-003: use the caller-supplied edge margin (150 in overview, 50 while exiting).
    m_cur.target.x = max(m_cur.target.x, frame->m_minX + edgeMargin);
    m_cur.target.x = min(m_cur.target.x, frame->m_maxX - edgeMargin);
    m_cur.target.z = max(m_cur.target.z, frame->m_minZ + edgeMargin);
    m_cur.target.z = min(m_cur.target.z, frame->m_maxZ - edgeMargin);

    float step = m_goal.yaw - m_cur.yaw;
    if (step < 0.0f)
        step += 360.0f;
    if (step > 360.0f)
        step -= 360.0f;
    if (step > m_yawStep && step < 360.0f - m_yawStep)
    {
        if (step > 0.0f && step < 180.0f)
            step = m_yawStep;
        else
            step = -m_yawStep;
        m_cur.yaw += step;
    }

    // BUG-CAM-002: use floating-point fabs() instead of integer abs() for distance and pitch steps.
    if (fabs(m_goal.distance - m_cur.distance) > m_distanceStep)
    {
        if (m_goal.distance > m_cur.distance)
            move = m_distanceStep;
        else
            move = -m_distanceStep;
        m_cur.distance += move;
    }

    if (fabs(m_goal.pitch - m_cur.pitch) > m_pitchStep)
    {
        if (m_goal.pitch > m_cur.pitch)
            step = m_pitchStep;
        else
            step = -m_pitchStep;
        m_cur.pitch += step;
    }

    Ease();
    BuildMatrix();
}

void CArcturusView::SavePose()
{
    m_savedCur  = m_cur;
    m_savedGoal = m_goal;
}

void CArcturusView::RestorePose()
{
    m_cur  = m_savedCur;
    m_goal = m_savedGoal;
}

// The battle camera with a look-at point of its own, used when there is
// no follow target. It sets the goal, not the current pose, so Ease
// moves the camera there.

void CArcturusView::UpdateBattleAt(float x, float y, float z, float distance)
{
    CArcturusFrame* frame = g_gameFrame;
    CVector lookAt;

    float stickZoom = PadRightY();
    float base = distance;
    int view = frame->m_game.m_battleView;
    bool swapZoom = noah::bindings::swapCameraControls();
    if (swapZoom)
    {
        static float s_triggerZoom = 0.0f;
        if (!m_keyLock && PadTriggerOut())
            s_triggerZoom -= 6.0f;
        if (!m_keyLock && PadTriggerIn())
            s_triggerZoom += 6.0f;
        float spanNow = (150.0f + base * 0.5f) * 0.5f;
        if (s_triggerZoom < -spanNow) s_triggerZoom = -spanNow;
        if (s_triggerZoom > spanNow) s_triggerZoom = spanNow;
        base += s_triggerZoom;
        if (view == 2 || view == 3 || view == 4)
        {
            if (stickZoom < -0.5f)
                base = distance - 150.0f;
            else if (stickZoom > 0.5f)
                base = distance + 150.0f;
        }
    }
    else
    {
        if (stickZoom != 0.0f && !m_keyLock)
            s_stickZoom += stickZoom * 6.0f;
        if (view == 2 || view == 3 || view == 4)
        {
            if (g_keyPad->GetButton(BUTTON_ZOOM_OUT))
                base = distance - 150.0f;
            else if (g_keyPad->GetButton(BUTTON_ZOOM_IN))
                base = distance + 150.0f;
        }
    }
    float span = (150.0f + base * 0.5f) * 0.5f;
    if (s_stickZoom < -span) s_stickZoom = -span;
    if (s_stickZoom > span) s_stickZoom = span;
    distance += s_stickZoom;
    if (distance < 40.0f)
        distance = 40.0f;

    if (m_follow)
    {
        C2dActor* actor = m_follow;
        lookAt = actor->m_pos;
        lookAt.x = max(lookAt.x, frame->m_minX + 50.0f);
        lookAt.x = min(lookAt.x, frame->m_maxX - 50.0f);
        lookAt.y = lookAt.y;
        lookAt.z = max(lookAt.z, frame->m_minZ + 50.0f);
        lookAt.z = min(lookAt.z, frame->m_maxZ - 50.0f);
        m_goal.target.Set(lookAt.x, lookAt.y, lookAt.z);
        m_goal.distance = distance;
    }
    else
    {
        // BUG-CAM-001: clamp the upper bound from the lower-clamped lookAt.x / lookAt.z, not raw x / z.
        lookAt.x = max(x, frame->m_minX + 50.0f);
        lookAt.x = min(lookAt.x, frame->m_maxX - 50.0f);
        lookAt.y = y;
        lookAt.z = max(z, frame->m_minZ + 50.0f);
        lookAt.z = min(lookAt.z, frame->m_maxZ - 50.0f);
        m_goal.target.Set(lookAt.x, lookAt.y, lookAt.z);
        m_goal.distance = distance;
    }

    if (!m_keyLock)
    {
        float stickTurn = PadRightX();
        if (noah::bindings::swapCameraControls())
        {
            static int s_battleStickTurnSide = 0;
            if (PadShoulderLeft())
                m_goal.yaw += 1.5f;
            if (PadShoulderRight())
                m_goal.yaw -= 1.5f;
            int side = stickTurn < -0.5f ? -1 : (stickTurn > 0.5f ? 1 : 0);
            if (side != 0 && side != s_battleStickTurnSide)
                m_goal.yaw -= side * 45.0f;
            s_battleStickTurnSide = side;
        }
        else
        {
            if (g_keyPad->GetButton(BUTTON_TURN_CCW) == KEY_PRESSED
                || g_keyPad->GetButton(BUTTON_TURN_CCW) == KEY_DOUBLE)
                m_goal.yaw += 45.0f;
            if (g_keyPad->GetButton(BUTTON_TURN_CW) == KEY_PRESSED
                || g_keyPad->GetButton(BUTTON_TURN_CW) == KEY_DOUBLE)
                m_goal.yaw -= 45.0f;
            if (stickTurn != 0.0f)
                m_goal.yaw -= stickTurn * 3.0f;
        }
    }

    Ease();
    BuildMatrix();
}

// Draw the field. The order is: the visible quadtree models (opaque
// pass), the ground, the queued triangles, every actor, every effect,
// the deferred passes of the renderer, the translucent models, the rest
// of the passes.
void CArcturusView::Draw(CRC* rc)
{
    CArcturusContext* context = (CArcturusContext*)g_gameFrame->GetContext();
    CollectVisible(rc, &context->m_quadRoot);
    rc->ApplyFog();
    DrawVisible(rc, 0);

#if defined(ARC_FAMILY_2001)
    // The 2001 family draws the ground without a tile cursor, always
    // passing the "no cursor" pick (0, 0, 0).
    context->m_ground->Draw(rc, &m_view, m_cur.target.y, context->m_34,
                            m_waterSet, m_waveWater, m_extendClip, 0, -1, -1);
#else
    if (g_gameFrame->m_groundCursor)
    {
#if defined(ARC_RELEASE_CHINA)
        // BUG-GFX-019: pass -1 for both as the "no cursor" sentinel.
        int px = -1;
        int pz = -1;
#else
        int px = g_gameFrame->m_cursorX;
        int pz = g_gameFrame->m_cursorZ;
#endif
        context->m_ground->Draw(rc, &m_view, m_cur.target.y, context->m_34,
                                m_waterSet, m_waveWater, m_extendClip, &g_groundPick, px, pz);
    }
    else
        context->m_ground->Draw(rc, &m_view, m_cur.target.y, context->m_34,
                                m_waterSet, m_waveWater, m_extendClip, 0, -1, -1);

#endif

    rc->FlushPass0();
    rc->FlushPass1();
    rc->FlushQueued(1);

    std::list<CUnkActorPlaceholder*>::iterator actorIt = context->m_actors.begin();
    while (actorIt != context->m_actors.end())
    {
        CActor* actor = (CActor*)*actorIt;
        ((C2dActor*)actor)->Draw(rc, &m_view);
        actorIt++;
    }

    std::list<CArcturusActor*>::iterator effectIt = context->m_effects.begin();
    while (effectIt != context->m_effects.end())
    {
        CActor* effect = *effectIt;
        ((C2dActor*)effect)->Draw(rc, &m_view);
        effectIt++;
    }

    rc->DrawShadows();
    rc->DrawWhiteModels();
    rc->DrawDepthSprites();
    rc->DrawCutoutFaces();
    rc->DrawRotatedQuads();
    rc->DrawRotatedQuads2();
    rc->DrawRotatedSprites();
    DrawVisible(rc, 1);
    rc->DrawBlended();
    rc->DrawTranslucentFaces();
    rc->DrawHighlights();
    rc->DrawSortedParticles();
    rc->DrawSortedEffects();
    rc->DrawOverlay();

    C3dView::Draw(rc);
    m_visible.erase(m_visible.begin(), m_visible.end());
}

// A cutscene: the macro actors instead of the map actors, and no tile
// cursor.
void CArcturusView::DrawCutscene(CRC* rc)
{
    CArcturusContext* context = (CArcturusContext*)g_gameFrame->GetContext();
    CollectVisible(rc, &context->m_quadRoot);
    rc->ApplyFog();
    DrawVisible(rc, 0);

    context->m_ground->Draw(rc, &m_view, m_cur.target.y, context->m_34,
                            m_waterSet, m_waveWater, m_extendClip, 0, -1, -1);

    rc->FlushPass0();
    rc->FlushPass1();
    rc->FlushQueued(1);

    std::list<CMacroActor*>::iterator actorIt = context->m_macroActors.begin();
    while (actorIt != context->m_macroActors.end())
    {
        CActor* actor = *actorIt;
        ((C2dActor*)actor)->Draw(rc, &m_view);
        actorIt++;
    }

    std::list<CArcturusActor*>::iterator effectIt = context->m_effects.begin();
    while (effectIt != context->m_effects.end())
    {
        CActor* effect = *effectIt;
        ((C2dActor*)effect)->Draw(rc, &m_view);
        effectIt++;
    }

    rc->DrawShadows();
    rc->DrawWhiteModels();
    rc->DrawDepthSprites();
    rc->DrawCutoutFaces();
    rc->DrawRotatedQuads();
    rc->DrawRotatedQuads2();
    rc->DrawRotatedSprites();
    DrawVisible(rc, 1);
    rc->DrawBlended();
    rc->DrawTranslucentFaces();
    rc->DrawHighlights();
    rc->DrawSortedParticles();
    rc->DrawSortedEffects();
    rc->DrawOverlay();

    C3dView::Draw(rc);
    m_visible.erase(m_visible.begin(), m_visible.end());
}

// The map actors only: no effects and no tile cursor.
void CArcturusView::DrawPlain(CRC* rc)
{
    CArcturusContext* context = (CArcturusContext*)g_gameFrame->GetContext();
    CollectVisible(rc, &context->m_quadRoot);
    rc->ApplyFog();
    DrawVisible(rc, 0);

    context->m_ground->Draw(rc, &m_view, m_cur.target.y, context->m_34,
                            m_waterSet, m_waveWater, m_extendClip, 0, -1, -1);

    rc->FlushPass0();
    rc->FlushPass1();
    rc->FlushQueued(1);

    std::list<CUnkActorPlaceholder*>::iterator actorIt = context->m_actors.begin();
    while (actorIt != context->m_actors.end())
    {
        CActor* actor = (CActor*)*actorIt;
        ((C2dActor*)actor)->Draw(rc, &m_view);
        actorIt++;
    }

    rc->DrawShadows();
    rc->DrawWhiteModels();
    rc->DrawDepthSprites();
    rc->DrawCutoutFaces();
    rc->DrawRotatedQuads();
    rc->DrawRotatedQuads2();
    rc->DrawRotatedSprites();
    DrawVisible(rc, 1);
    rc->DrawBlended();
    rc->DrawTranslucentFaces();
    rc->DrawHighlights();
    rc->DrawSortedParticles();
    rc->DrawSortedEffects();
    rc->DrawOverlay();

    C3dView::Draw(rc);
    m_visible.erase(m_visible.begin(), m_visible.end());
}

// A battle: the battle objects instead of the map actors, and no fog.
void CArcturusView::DrawBattle(CRC* rc)
{
    CArcturusContext* context = (CArcturusContext*)g_gameFrame->GetContext();
    CollectVisible(rc, &context->m_quadRoot);
    DrawVisible(rc, 0);

    if (g_gameFrame->m_groundCursor)
    {
#if defined(ARC_RELEASE_CHINA)
        // BUG-GFX-019: pass -1 for both as the "no cursor" sentinel.
        int px = -1;
        int pz = -1;
#else
        int px = g_gameFrame->m_cursorX;
        int pz = g_gameFrame->m_cursorZ;
#endif
        context->m_ground->Draw(rc, &m_view, m_cur.target.y, context->m_34,
                                m_waterSet, m_waveWater, m_extendClip, &g_groundPick, px, pz);
    }
    else
        context->m_ground->Draw(rc, &m_view, m_cur.target.y, context->m_34,
                                m_waterSet, m_waveWater, m_extendClip, 0, -1, -1);

    rc->FlushPass0();
    rc->FlushPass1();
    rc->FlushQueued(1);

    std::list<CBattleObject*>::iterator actorIt = context->m_battle.begin();
    while (actorIt != context->m_battle.end())
    {
        CBattleObject* actor = *actorIt;
        ((C2dActor*)actor)->Draw(rc, &m_view);
        actorIt++;
    }

    std::list<CArcturusActor*>::iterator effectIt = context->m_effects.begin();
    while (effectIt != context->m_effects.end())
    {
        CActor* effect = *effectIt;
        ((C2dActor*)effect)->Draw(rc, &m_view);
        effectIt++;
    }

    rc->DrawShadows();
    rc->DrawWhiteModels();
    rc->DrawDepthSprites();
    rc->DrawCutoutFaces();
    rc->DrawRotatedQuads();
    rc->DrawRotatedQuads2();
    rc->DrawRotatedSprites();
    DrawVisible(rc, 1);
    rc->DrawBlended();
    rc->DrawTranslucentFaces();
    rc->DrawHighlights();
    rc->DrawSortedParticles();
    rc->DrawSortedEffects();
    rc->DrawOverlay();

    C3dView::Draw(rc);
    m_visible.erase(m_visible.begin(), m_visible.end());
}
