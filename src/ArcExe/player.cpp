// player.cpp - the party on a field map. CPlayer is the leader: it reads
// the keypad and the mouse, turns smoothly towards the steering
// direction, walks, jumps, talks to the actor in front of it and records
// every frame of its movement in a trail list. CPartyPlayer is a member
// that follows: each tick it takes the oldest record of the actor in
// front of it and moves to a point a little behind that record, so the
// party walks in a line along the leader's path.

#include "Common.h"
#include <stdlib.h>
#include <math.h>
#include "Player.h"
#include "ActRes.h"
#include "ResMgr.h"
#include "Attr.h"
#include "3dContext.h"
#include "3dView.h"
#include "Arcturus3dActor.h"
#include "ArcturusFrame.h"
#include "ArcturusView.h"
#include "Controller.h"
#include "Input.h"
#include "RC.h"
#include "Session.h"
#include "platform/settings.h"
#include "platform/actions.h"

// The leader's point on the screen, written by
// AddPickRect each frame; the mouse steering measures from it.
int g_leaderScreenX = 320;
int g_leaderScreenY = 240;

int g_talking;            // 00E2D808
int g_partyDirty;             // 00E2D804

IMPLEMENT_FACTORY_NAMED(CPlayer, "player")

// ---------------------------------------------------------------------
// CPlayer
// ---------------------------------------------------------------------

CPlayer::CPlayer()
{
    m_hitStun = 0;
    m_blink = 0;
    m_scripted = 0;
    m_follower = 0;
    SetState(0);
    m_inputAngle = 0;
    m_facing = 0;
    m_targetFacing = 0;
    m_char = 0;
}

CPlayer::~CPlayer()
{
    std::list<CTrail*>::iterator it = m_trail.begin();
    while (it != m_trail.end())
    {
        delete *it;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *it = 0;
#endif
        it++;
    }
    m_trail.erase(m_trail.begin(), m_trail.end());
}

// One tick of the leader. Returns false when a script changed the party
// during an interaction (the actor may be gone), else true.
bool CPlayer::Update()
{
    // (The names keep the binary's stack order.)
    int result;
#if !defined(ARC_FAMILY_2001)
    CActor* clickActor;             // the actor under a talk click
#endif
    CArcturus3dActor* device;       // the model in front
    CActor* partner;                // the actor in front
#if !defined(ARC_FAMILY_2001)
    CActor* foundModel;             // (unused) model under a talk click
#endif
    int touchedKind;                // what a talk click hit
#if !defined(ARC_FAMILY_2001)
    CActor* foundActor2;            // (unused) actor under a use click
#endif
    int curKind;                    // what a use click hit
#if !defined(ARC_FAMILY_2001)
    CActor* foundModel2;            // the model under a use click
#endif
    CTrail* rec;

    // A hit freezes the leader for m_hitStun ticks.
    if (m_hitStun)
    {
        if (m_hitStun == 1)
            m_68 = 0;
        m_hitStun--;
        return true;
    }

    // After a hit it blinks: shown every other pair of ticks.
    if (m_blink)
    {
        if ((m_blink / 2) % 2 == 0)
            m_visible = 0;
        else
            m_visible = 1;
        if (m_blink == 1)
            m_visible = 1;
        m_blink--;
    }

    // Every 480 ticks one point of MP and of each skill pool comes back.
    if (m_tick % 480 == 0)
    {
        m_char->m_mp++;
        if (m_char->m_mp > m_char->m_maxMp)
            m_char->m_mp = m_char->m_maxMp;
        m_char->m_sp1++;
        if (m_char->m_sp1 > m_char->m_maxSp1)
            m_char->m_sp1 = m_char->m_maxSp1;
        m_char->m_sp2++;
        if (m_char->m_sp2 > m_char->m_maxSp2)
            m_char->m_sp2 = m_char->m_maxSp2;
        m_char->m_sp3++;
        if (m_char->m_sp3 > m_char->m_maxSp3)
            m_char->m_sp3 = m_char->m_maxSp3;
    }

    if (GetFrame()->m_messageState == 0 && GetFrame()->m_playLock == 0)
    {
        // The action key: partner to the actor in front, else use the
        // model in front.
        if (g_keyPad->GetButton(5) == 1 || g_keyPad->GetButton(5) == 4)
        {
            partner = GetFrame()->GetWorld()->FindTalkTarget(this);
            if (partner)
            {
                Message(partner, 0x18, 0, 0, 0);
                g_talking = 1;
                partner->Message(this, 0, 0, 0, 0);
                g_talking = 0;
                if (g_partyDirty)
                {
                    g_partyDirty = 0;
                    return false;
                }
            }
            device = GetFrame()->GetWorld()->FindActionModel(this);
            if (device)
            {
                if (device->m_actionLine != 0)
                {
                    g_talking = 1;
                    Message(device, 0x18, 0, 0, 0);
                    g_talking = 0;
                    device->Message(this, 0, 0, 0, 0);
                }
                if (g_partyDirty)
                {
                    g_partyDirty = 0;
                    return false;
                }
            }
        }

        // A left click on an actor (partner cursor).
        if (g_mouse.GetLeftButton() == 1 && GetFrame()->m_cursorMode == 1)
        {
#if defined(ARC_FAMILY_2001)
            // In the 2001 family the HitTest out-pointers are
            // declared in this block and the next one, so the two pairs share stack
            // slots (frame 8; with function-scope pointers the frame is 0x10).
            CActor* clickActor;
            CActor* foundModel;
#endif
            touchedKind = g_pickList.HitTest(g_mouse.GetX(), g_mouse.GetY(), &clickActor, &foundModel);
            if (touchedKind == 2)
            {
                if (clickActor)
                {
                    Message(clickActor, 0x18, 0, 0, 0);
                    clickActor->Message(this, 0, 0, 0, 0);
                }
                if (g_partyDirty)
                {
                    g_partyDirty = 0;
                    return false;
                }
            }
        }

        // A left click on a device (use cursor).
        if (g_mouse.GetLeftButton() == 1 && GetFrame()->m_cursorMode == 2)
        {
#if defined(ARC_FAMILY_2001)
            CActor* foundActor2;
            CActor* foundModel2;
#endif
            curKind = g_pickList.HitTest(g_mouse.GetX(), g_mouse.GetY(), &foundActor2, &foundModel2);
            if (curKind == 3)
            {
                if (foundModel2)
                {
                    Message(foundModel2, 0x18, 0, 0, 0);
                    foundModel2->Message(this, 0, 0, 0, 0);
                }
                if (g_partyDirty)
                {
                    g_partyDirty = 0;
                    return false;
                }
            }
        }
    }

    FloorDamage();
    Gravity();
    Animate();
    MoveWithCollision();

    if (m_scripted)
        return true;

    // Record the frame for the follower.
    if (m_inAir || m_state)
    {
        rec = new CTrail;
        rec->pos = m_pos;
        rec->rot = m_rot;
        rec->vel = m_vel;
        rec->tick = m_tick;
        rec->state = m_state;
        rec->inAir = m_inAir;
        rec->groundY = m_groundY;
        rec->facing = m_facing;
        rec->targetFacing = m_targetFacing;
        m_trail.push_front(rec);
    }

    result = StateStep(m_state);
    if (result == 0)
        return false;
    return true;
}

// The leader's messages; anything else goes to the shared handler.
void CPlayer::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    // (The names keep the binary's stack order.)
    float dz;
    C2dActor* peer;
    CView* cam;                     // fetched, not used
    float delta;
    float dx;

    cam = g_gameFrame->CFrame::GetView();
    peer = (C2dActor*)sender;

    switch (msg)
    {
    case 0x18:
        // Someone talks to the leader (or the leader to someone): turn
        // towards the other actor, by at most 90 degrees away from it.
        dx = peer->m_pos.x - m_pos.x;
        m_targetFacing = RadToDeg((float)atan2(dx, -(dz = peer->m_pos.z - m_pos.z)));
        delta = m_facing - m_targetFacing;
        if (delta >= 180.0f)
            delta -= 360.0f;
        if (delta < -180.0f)
            delta += 360.0f;
        if (delta > 112.5f)
            m_facing = m_targetFacing + 90.0f;
        else if (delta < -112.5f)
            m_facing = m_targetFacing - 90.0f;
        if (m_facing < 0.0f)
            m_facing += 360.0f;
        if (m_facing >= 360.0f)
            m_facing -= 360.0f;
        if (m_follower)
            m_follower->Message(sender, 0x18, a, b, c);
        break;

    case 0x1B:
        ShowError("Player cannot Jump!!!");
        break;

    case 5:
    case 6:
        // 6: face the sender; 5: face the angle a.
        if (msg == 6)
        {
            dx = peer->m_pos.x - m_pos.x;
            m_targetFacing = RadToDeg((float)atan2(dx, -(dz = peer->m_pos.z - m_pos.z)));
        }
        else if (msg == 5)
        {
            m_targetFacing = (float)a;
        }
        delta = m_facing - m_targetFacing;
        if (delta >= 180.0f)
            delta -= 360.0f;
        if (delta < -180.0f)
            delta += 360.0f;
        if (delta > 112.5f)
            m_facing = m_targetFacing + 90.0f;
        else if (delta < -112.5f)
            m_facing = m_targetFacing - 90.0f;
        if (m_facing < 0.0f)
            m_facing += 360.0f;
        if (m_facing >= 360.0f)
            m_facing -= 360.0f;
        break;

    case 0xC:
        // A script takes over the leader.
        SetState(0);
        m_scripted = 1;
        break;

    case 0xD:
        m_scripted = 0;
        break;

    case 0x1F:
        // Forget the trail.
        {
            std::list<CTrail*>::iterator it = m_trail.begin();
            while (it != m_trail.end())
            {
                delete *it;
#if !defined(ARC_FAMILY_2001)
                // The 2001 family does not store NULL after the delete.
                *it = 0;
#endif
                it++;
            }
            m_trail.erase(m_trail.begin(), m_trail.end());
        }
        break;

    case 0x20:
        // A damage floor (type 2): lose half the HP, at least 1 left.
        if (m_blink == 0)
        {
            m_char->m_hp = m_char->m_hp / 2;
            if (m_char->m_hp <= 0)
                m_char->m_hp = 1;
            m_68 = 15;
            m_hitStun = 15;
            m_blink = 40;
        }
        break;

    case 0x21:
        // A damage floor (type 3): lose three quarters of the HP.
        if (m_blink == 0)
        {
            m_char->m_hp = m_char->m_hp / 4;
            if (m_char->m_hp <= 0)
                m_char->m_hp = 1;
            m_68 = 15;
            m_hitStun = 15;
            m_blink = 40;
        }
        break;

    case 3:
        // Place the leader at (a, c, b); c == -1 puts it on the ground.
        m_pos.x = (float)a;
        m_pos.z = (float)b;
        if (c != -1)
        {
            m_pos.y = (float)c;
        }
        else
        {
            // BUG-FIELD-004: place on the highest surface within a jump of the terrain.
            m_groundY = GetWorld()->GetPlacementHeight(&m_pos);
            m_pos.y = m_groundY;
        }
        // BUG-FIELD-009: delete trail records before clearing the list.
        {
            std::list<CTrail*>::iterator it = m_trail.begin();
            while (it != m_trail.end())
            {
                delete *it;
                it++;
            }
            m_trail.erase(m_trail.begin(), m_trail.end());
        }
        if (m_follower)
            m_follower->Message(sender, 3, a, b, c);
        break;

    default:
        CArcturusActor::Message(sender, msg, a, b, c);
    }
}

// Fall while in the air; on the ground follow the ground down by up to
// 3 units, else start falling.
void CPlayer::Gravity()
{
    CVector before = m_pos;       // copied, not used
    C3dContext* scene = (C3dContext*)g_gameFrame->GetContext();
    m_groundY = scene->GetGroundHeight(&m_pos);

    if (m_inAir)
    {
        m_pos.y += m_vel.y;
        CVector head = m_pos;
        head.y -= 1.5f;
        m_vel.y += 0.25f;
        if (m_vel.y < 0.0f)
        {
            // Rising: bounce back from a ceiling.
            if (scene->IsSolid(head))
            {
                m_pos.y -= m_vel.y * 2;
                m_vel.y = 0;
            }
        }
        else if (scene->IsSolid(m_pos))
        {
            // Falling into the ground: land and step up out of it.
            m_inAir = 0;
            while (scene->IsSolid(m_pos))
                m_pos.y -= 1.0f;
        }
    }
    else
    {
        if (m_groundY < m_pos.y + 3.0f)
        {
            m_pos.y = m_groundY;
        }
        else
        {
            m_inAir = 1;
            m_vel.y = 0.25f;
        }
    }
}

// Cell types 2 and 3 hurt the leader while it stands on them.
void CPlayer::FloorDamage()
{
    switch (GetFrame()->GetWorld()->m_attr->GetCellType(m_pos.x, m_pos.z))
    {
    case 2:
        if (m_inAir == 0)
            Message(0, 0x20, 0, 0, 0);
        break;
    case 3:
        if (m_inAir == 0)
            Message(0, 0x21, 0, 0, 0);
        break;
    }
}

// The leader's state machine: 0 stand, 1 walk, 0xC walk to the script
// target. First the steering direction and speed are read from the
// mouse (held left button) or the keypad, then the shown facing turns
// a step towards it.
int CPlayer::StateStep(int state)
{
    // (The names keep the binary's stack order.)
    float dz;
    int keyDir;                     // read, not used
    float speed = 0;
    float diff;
    C3dView* theView;
    int ptrX;
    int ptrY;
    float dist;
    float inc;
    float toX;

    theView = (C3dView*)g_gameFrame->CFrame::GetView();
    keyDir = g_keyPad->GetDirection();

    if (GetFrame()->m_messageState == 0 && GetFrame()->m_playLock == 0)
    {
        if (g_mouse.GetLeftButton() == 2 && GetFrame()->m_cursorMode != 2
            && GetFrame()->m_cursorMode != 1)
        {
            // Mouse steering: walk towards the cursor, measured from
            // the leader's point on the screen.
            ptrX = g_mouse.GetX();
            ptrY = g_mouse.GetY();
            m_inputAngle = RadToDeg((float)atan2((double)(g_leaderScreenX - ptrX),
                                                 (double)(ptrY - g_leaderScreenY)));
            dist = (float)sqrt((double)((g_leaderScreenX - ptrX) * (g_leaderScreenX - ptrX)
                                      + (ptrY - g_leaderScreenY) * (ptrY - g_leaderScreenY)));
            // The distance also sets the camera distance.
            if (dist > 200.0f)
            {
                speed = 1.0f;
                ((C3dView*)GetFrame()->GetView())->SetGoalDistance(320.0f);
            }
            else if (dist < 50.0f)
            {
                speed = 0;
                ((C3dView*)GetFrame()->GetView())->SetGoalDistance(250.0f);
            }
            else if (dist < 100.0f)
            {
                speed = 0.5f;
                ((C3dView*)GetFrame()->GetView())->SetGoalDistance(270.0f);
            }
            else
            {
                ((C3dView*)GetFrame()->GetView())->SetGoalDistance(300.0f);
                speed = 1.0f;
            }
            // With the cursor on a screen edge it walks slowly that way.
            if (speed == 0)
            {
                if (GetFrame()->GetRC()->m_width - 1 == ptrX)
                {
                    speed = 0.5f;
                    m_inputAngle = 270.0f;
                }
                else if (ptrX == 0)
                {
                    speed = 0.5f;
                    m_inputAngle = 90.0f;
                }
                else if (GetFrame()->GetRC()->m_height - 1 == ptrY)
                {
                    speed = 0.5f;
                    m_inputAngle = 0;
                }
                else if (ptrY == 0)
                {
                    speed = 0.5f;
                    m_inputAngle = 180.0f;
                }
            }
            // Holding the button over the compass does not walk.
            if (ptrX > 20 && ptrX < 105 && ptrY > 120 && ptrY < 165 && g_gameFrame->m_compassOn
                && ((CArcturusView*)g_gameFrame->GetView())->m_keyLock == 0)
                speed = 0;
        }
        else
        {
            // Keypad steering: eight directions, numbered clockwise.
            speed = 1.0f;
            switch (g_keyPad->GetDirection())
            {
            case 5: m_inputAngle = 0;      break;
            case 6: m_inputAngle = 45.0f;  break;
            case 7: m_inputAngle = 90.0f;  break;
            case 8: m_inputAngle = 135.0f; break;
            case 1: m_inputAngle = 180.0f; break;
            case 2: m_inputAngle = 225.0f; break;
            case 3: m_inputAngle = 270.0f; break;
            case 4: m_inputAngle = 315.0f; break;
            case 0: speed = 0;             break;
            }

            bool keyMove = false;
            const int moveActions[4] = { ACTION_UP, ACTION_LEFT, ACTION_RIGHT, ACTION_DOWN };
            for (int i = 0; i < 4; ++i)
            {
                int vk = ActionKey(moveActions[i]);
                if (vk && IsKeyDown(vk))
                    keyMove = true;
            }
            float ax = 0.0f;
            float ay = 0.0f;
            if (!keyMove && PadAnalogMove(&ax, &ay))
            {
                m_inputAngle = RadToDeg((float)atan2((double)-ax, (double)ay));
                speed = (float)sqrt((double)(ax * ax + ay * ay));
            }
        }
    }

    // The steering direction is relative to the camera.
    if (speed != 0)
        m_targetFacing = (float)ceil(theView->GetYaw() - m_inputAngle);
    if (m_targetFacing >= 360.0f)
        m_targetFacing -= 360.0f;
    if (m_targetFacing < 0.0f)
        m_targetFacing += 360.0f;

    // Turn the shown facing a inc towards it; the inc grows with the
    // difference.
    m_facing = (float)ceil(m_rot.y);
    diff = m_facing - m_targetFacing;
    if (diff < -180.0f)
        diff += 360.0f;
    if (diff > 180.0f)
        diff -= 360.0f;
    if (diff > 100.0f)
        inc = -15.0f;
    else if (diff > 45.0f)
        inc = -7.0f;
    else if (diff > 22.0f)
        inc = -3.0f;
    else if (diff > 0.0f)
        inc = -1.0f;
    else if (diff > -22.0f)
        inc = 1.0f;
    else if (diff > -45.0f)
        inc = 3.0f;
    // BUG-FIELD-001: the player turns faster one way than the other.
    else if (diff > -100.0f)
        inc = 7.0f;
    else
        inc = 15.0f;
    if (diff < 2.0f && diff > -2.0f)
        m_facing = m_targetFacing;
    else
        m_facing += inc;
    if (m_facing >= 360.0f)
        m_facing -= 360.0f;
    if (m_facing < 0.0f)
        m_facing += 360.0f;

    if (speed > 0)
    {
        bool shift = IsActionDown(ACTION_RUN) != 0;
        bool running = noah::settings::current().autoRun ? !shift : shift;
        if (running)
            speed *= 1.2f;
    }

    // Carrying too much slows the walk to a third.
    if (g_session.IsOverweight())
        speed *= 0.33f;

    const bool noJumpCheck = false;
    switch (state)
    {
    case 0:
        m_vel.x = 0;
        m_vel.z = 0;
        if (speed > 0)
        {
            SetState(1);
            m_rot.Set(0, m_facing, 0);
            m_vel.x = sin(DegToRad(m_targetFacing)) * speed;
            m_vel.z = -cos(DegToRad(m_targetFacing)) * speed;
        }
        // The jump key, or both mouse buttons.
        if (GetFrame()->m_playLock == 0
            && (g_keyPad->GetButton(4) == 1 || g_keyPad->GetButton(4) == 4
                || (g_mouse.GetLeftButton() && (bool)(g_mouse.GetRightButton() == 1))))
        {
            if (noJumpCheck || (m_inAir == 0
                && GetFrame()->GetWorld()->m_attr->GetCellType(m_pos.x, m_pos.z) != 5))
            {
                m_vel.y = -3.0f;
                m_inAir = 1;
            }
        }
        break;

    case 1:
        if (speed == 0)
            SetState(0);
        else
            m_rot.Set(0, m_facing, 0);
        m_vel.x = sin(DegToRad(m_targetFacing)) * speed;
        m_vel.z = -cos(DegToRad(m_targetFacing)) * speed;
        if (GetFrame()->m_playLock == 0
            && (g_keyPad->GetButton(4) == 1 || g_keyPad->GetButton(4) == 4
                || (g_mouse.GetLeftButton() && (bool)(g_mouse.GetRightButton() == 1))))
        {
            if (noJumpCheck || (m_inAir == 0
                && GetFrame()->GetWorld()->m_attr->GetCellType(m_pos.x, m_pos.z) != 5))
            {
                m_vel.y = -3.0f;
                m_inAir = 1;
            }
        }
        break;

    case 0xC:
        // Walk to the target a script set (messages 0xC and 0x16).
        toX = m_destX - m_pos.x;
        dz = m_destZ - m_pos.z;
        FaceTo(m_destX, m_destZ);
        Walk(1.2f);
        if (abs((int)toX) + abs((int)dz) < 1)
            SetState(0);
        break;
    }
    return 1;
}

// Pick the action and frame from the state and the facing. The action
// sets have eight directions: base 0 stand, 8 walk, 0x10 and 0x18 walk
// while turning, 0x20 in the air.
void CPlayer::Animate()
{
    CActRes* res = (CActRes*)GetResMgr()->Get(m_resName.c_str());
    int dir;

    if (m_state == 0xE || m_state == 0x10 || m_state == 0xF)
    {
        // Script-driven poses: 0xE plays once, 0x10 loops.
        switch (m_state)
        {
        case 0xE:
            m_frame = m_tick / m_ticksPerFrame;
            if (m_frame >= res->GetFrameCount(m_action) - 1)
                m_frame = res->GetFrameCount(m_action) - 1;
            break;
        case 0x10:
            m_frame = m_tick / m_ticksPerFrame % res->GetFrameCount(m_action);
            break;
        }
    }
    else
    {
        dir = PickDirectionB(m_facing);
        if (m_inAir)
        {
            m_baseAction = 0x20;
            m_action = m_baseAction + dir;
            if (m_vel.y < -0.5f)
                m_frame = 0;
            else if (m_vel.y > 1.0f)
                m_frame = 2;
            else
                m_frame = 1;
        }
        else if (m_state == 0)
        {
            // Standing: the frame leans towards the side it turns to.
            m_baseAction = 0;
            m_action = m_baseAction + dir;
            int d = (int)(m_targetFacing - m_facing);
            if (d >= 180)
                d -= 360;
            if (d < -180)
                d += 360;
            if (d > 45)
                m_frame = 4;
            else if (d > 22)
                m_frame = 3;
            else if (d > -22)
                m_frame = 0;
            else if (d > -45)
                m_frame = 1;
            else
                m_frame = 2;
        }
        else if (m_state == 1 || m_state == 0xC)
        {
            int d = (int)(m_targetFacing - m_facing);
            if (d >= 180)
                d -= 360;
            if (d < -180)
                d += 360;
            if (d < -22)
            {
                m_baseAction = 0x10;
                m_action = m_baseAction + dir;
            }
            else if (d > 22)
            {
                m_baseAction = 0x18;
                m_action = m_baseAction + dir;
            }
            else
            {
                m_baseAction = 8;
                m_action = m_baseAction + dir;
            }
            m_frame = m_tick / 4 % 8;
        }
        if (m_frame >= res->GetFrameCount(m_action))
            m_frame = res->GetFrameCount(m_action) - 1;
    }

    m_tick++;
    PlayFootstep(m_prevAction, m_prevFrame);
    m_prevAction = m_baseAction;
    m_prevFrame = m_frame;
}

// Register the leader's screen rectangle for mouse picks; flag 0 also
// stores the point the mouse steering measures from (bottom centre).
void CPlayer::AddPickRect(float x0, float x1, float y0, float y1, int flag)
{
    g_pickList.Add((int)x0, (int)x1, (int)y0, (int)y1, 1, this);
    if (flag == 0)
    {
        g_leaderScreenX = (int)((x0 + x1) / 2.0f);
        g_leaderScreenY = (int)y1;
    }
}

// ---------------------------------------------------------------------
// CPartyPlayer
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CPartyPlayer, "partyplayer")

CPartyPlayer::CPartyPlayer()
{
}

CPartyPlayer::~CPartyPlayer()
{
}

// One tick of a follower: replay the oldest record of the actor in
// front, from a point 0.8 units behind it.
bool CPartyPlayer::Update()
{
    // (The names keep the binary's stack order.)
    float dz;
    CTrail* trailHead;              // the oldest record of the one in front (its list's back)
    float dist;
    CTrail* newRec;
    float dx;

    // In action mode the followers hide inside the leader.
    if (g_actionMode)
    {
        m_visible = 0;
        m_pos = m_leader->m_pos;
        // BUG-FIELD-009: delete leader trail records before clearing the list.
        {
            std::list<CTrail*>::iterator it = m_leader->m_trail.begin();
            while (it != m_leader->m_trail.end())
            {
                delete *it;
                it++;
            }
            m_leader->m_trail.erase(m_leader->m_trail.begin(), m_leader->m_trail.end());
        }
        return true;
    }

    if (m_leader->m_trail.size())
    {
        trailHead = m_leader->m_trail.back();
        // Keep a gap of 18 - 2 * party size records; a jump is never
        // delayed.
        if (m_leader->m_trail.size() > 18 - g_session.m_partySize * 2 || trailHead->inAir)
        {
            m_inAir = trailHead->inAir;
            dx = trailHead->pos.x - sin(DegToRad(trailHead->rot.y)) * 0.8f - m_pos.x;
            dz = trailHead->pos.z + cos(DegToRad(trailHead->rot.y)) * 0.8f - m_pos.z;
            dist = (float)sqrt(dx * dx + dz * dz);
            if (dist >= 1.2f)
            {
                m_pos.x += dx / dist * 1.2f;
                m_pos.z += dz / dist * 1.2f;
            }
            else if (dist >= 1.0f)
            {
                m_pos.x += dx / dist;
                m_pos.z += dz / dist;
            }
            else if (dist >= 0.5f)
            {
                m_pos.x += dx / dist * 0.5f;
                m_pos.z += dz / dist * 0.5f;
            }
            m_pos.y = trailHead->pos.y;
            m_rot = trailHead->rot;
            m_vel = trailHead->vel;
            m_state = trailHead->state;
            m_tick = trailHead->tick;
            m_groundY = g_gameFrame->GetWorld()->GetGroundHeight(&m_pos);
            if (m_groundY < m_pos.y)
                m_groundY = m_pos.y;
            if (!m_inAir)
                m_pos.y = m_groundY;
            m_facing = trailHead->facing;
            m_targetFacing = trailHead->targetFacing;
            delete trailHead;
            trailHead = 0;
            m_leader->m_trail.pop_back();

            // Pass the frame on to the next member.
            if (m_follower && (m_inAir || m_state))
            {
                newRec = new CTrail;
                newRec->pos = m_pos;
                newRec->rot = m_rot;
                newRec->vel = m_vel;
                newRec->tick = m_tick;
                newRec->state = m_state;
                newRec->inAir = m_inAir;
                newRec->groundY = m_groundY;
                newRec->facing = m_facing;
                newRec->targetFacing = m_targetFacing;
                m_trail.push_front(newRec);
            }
        }
        else
        {
            m_inAir = 0;
            SetState(0);
        }
    }
    else
    {
        m_groundY = g_gameFrame->GetWorld()->GetGroundHeight(&m_pos);
        if (m_groundY < m_pos.y)
            m_groundY = m_pos.y;
        m_inAir = 0;
        m_pos.y = m_groundY;
        SetState(0);
    }

    if (m_blink)
    {
        if ((m_blink / 2) % 2 == 0)
            m_visible = 0;
        else
            m_visible = 1;
        if (m_blink == 1)
            m_visible = 1;
        m_blink--;
    }

    if (m_tick % 480 == 0)
    {
        m_char->m_mp++;
        if (m_char->m_mp > m_char->m_maxMp)
            m_char->m_mp = m_char->m_maxMp;
        m_char->m_sp1++;
        if (m_char->m_sp1 > m_char->m_maxSp1)
            m_char->m_sp1 = m_char->m_maxSp1;
        m_char->m_sp2++;
        if (m_char->m_sp2 > m_char->m_maxSp2)
            m_char->m_sp2 = m_char->m_maxSp2;
        m_char->m_sp3++;
        if (m_char->m_sp3 > m_char->m_maxSp3)
            m_char->m_sp3 = m_char->m_maxSp3;
    }

    Animate();
    m_vel.Set(0, 0, 0);
    return true;
}

// Like CPlayer::Animate without the resource lookup and the poses.
void CPartyPlayer::Animate()
{
    int octant;                     // one of the eight directions
    int d;

    octant = PickDirectionB(m_facing);
    if (m_inAir)
    {
        m_baseAction = 0x20;
        m_action = m_baseAction + octant;
        if (m_vel.y < -0.5f)
            m_frame = 0;
        else if (m_vel.y > 1.0f)
            m_frame = 2;
        else
            m_frame = 1;
    }
    else if (m_state == 0)
    {
        m_baseAction = 0;
        m_action = m_baseAction + octant;
        d = (int)(m_targetFacing - m_facing);
        // BUG-FIELD-002: followers pick the wrong head-turn frame.
        if (d >= 180)
            d -= 360;
        if (d < -180)
            d += 360;
        if (d > 45)
            m_frame = 4;
        else if (d > 22)
            m_frame = 3;
        else if (d > -22)
            m_frame = 0;
        else if (d > -45)
            m_frame = 1;
        else
            m_frame = 2;
    }
    else if (m_state == 1 || m_state == 0xC)
    {
        m_baseAction = 8;
        m_action = m_baseAction + octant;
        m_frame = m_tick / 4 % 8;
    }

    m_tick++;
    PlayFootstep(m_prevAction, m_prevFrame);
    m_prevAction = m_baseAction;
    m_prevFrame = m_frame;
}

// Message 3 places the follower 0.8 units behind the leader and passes
// the placement on down the line.
void CPartyPlayer::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    switch (msg)
    {
    case 3:
        m_rot.y = m_leader->m_rot.y;
        a -= sin(DegToRad(m_rot.y)) * 0.8f;  // compound form: RotP 0x5AC836 (PP compiler); DVD/China code is the same either way
        b += cos(DegToRad(m_rot.y)) * 0.8f;
        m_pos.x = (float)a;
        m_pos.z = (float)b;
        // BUG-FIELD-009: delete trail records before clearing the list.
        {
            std::list<CTrail*>::iterator it = m_trail.begin();
            while (it != m_trail.end())
            {
                delete *it;
                it++;
            }
            m_trail.erase(m_trail.begin(), m_trail.end());
        }
        if (c != -1)
        {
            m_pos.y = (float)c;
        }
        else
        {
            // BUG-FIELD-004: place on the highest surface within a jump of the terrain.
            m_groundY = GetWorld()->GetPlacementHeight(&m_pos);
            m_pos.y = m_groundY;
        }
        if (m_follower)
            m_follower->Message(sender, 3, a, b, c);
        break;

    default:
        CPlayer::Message(sender, msg, a, b, c);
    }
}
