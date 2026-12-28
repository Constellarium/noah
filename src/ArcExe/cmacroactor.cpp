// cmacroactor.cpp - CMacroActor, the 2D actor a cutscene creates.
//
// A cutscene (an RSA script channel)
// creates it by the name "macroactor". The script moves it only through
// Message(); this file adds the cutscene states on top of the shared
// CArcturusActor behaviour:
//   state 0         stand (and, in look mode 1, turn the head)
//   state 3         hold the last frame of the action
//   state 5         jump (moves with collision, like state 0xC)
//   state 0xC       walk to (m_destX, m_destZ), then stand
//   state 0xD       stand for 10000 ticks, then state 0
//   state 0xE       play the action once, then state 3
//   state 0x10      play the action in a loop
//


#include "Common.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "MacroActor.h"
#include "ActRes.h"
// PlaneConsts.h is not included: the DVD has no plane triple before
// CMacroActor's vtable; the triple after its floats belongs to
// macro_frame, as its 5.0 double follows it.
#include "ResMgr.h"
#include "3dContext.h"

// The data-error text, in Korean (EUC-KR): "Bad action number: name %s,
// action count %d, requested action number %d". The binary keeps four
// copies, one per use, because
// string pooling was off.
#define ACTION_ERROR_TEXT \
    "\xbe\xd7\xbc\xc7 \xb9\xf8\xc8\xa3 \xc1\xf6\xc1\xa4 \xc0\xdf\xb8\xf8 : " \
    "\xc0\xcc\xb8\xa7 %s \xbe\xd7\xbc\xc7 \xb0\xb9\xbc\xf6 %d " \
    "\xc1\xf6\xc1\xa4\xc7\xcf\xb7\xc1\xc7\xd1 \xbe\xd7\xbc\xc7 \xb9\xf8\xc8\xa3 %d"

IMPLEMENT_FACTORY_NAMED(CMacroActor, "macroactor")

CMacroActor::CMacroActor()
{
    m_state = 0;
    m_tick = 0;
    m_speed = 1.0f;
    m_ticksPerFrame = 5;
    m_visible = 1;
    m_94 = 1;
}

CMacroActor::~CMacroActor()
{
}

void CMacroActor::Reset()
{
    CArcturusActor::Reset();
}

// Slot 8: choose the action and frame. The base action is the first
// action of a direction set (0 standing, 4 walking, 8 walking in look
// mode 1); the facing direction is added to it.
void CMacroActor::Animate()
{
    CActRes* res = (CActRes*)GetResMgr()->Get(m_resName.c_str());
    int dir;

    switch (m_state)
    {
    case 0:
    case 12:
    case 13:
        switch (m_lookMode)
        {
        case 0:
        case 2:
            dir = PickDirection(m_rot.y);
            switch (m_state)
            {
            case 0:
                m_baseAction = 0;
                m_action = m_baseAction + dir;
                if (m_action >= res->GetActionCount())
                {
                    char text[256];
                    sprintf(text, ACTION_ERROR_TEXT, m_name.c_str(),
                            res->GetActionCount(), m_action);
                    ShowError(text);
                    m_frame = 0;
                }
                else
                {
                    // Bug: m_ticksPerFrame can be 0 here.
                    m_frame = m_tick / m_ticksPerFrame % res->GetFrameCount(m_action);
                }
                break;
            case 12:
            case 13:
                m_baseAction = 4;
                m_action = m_baseAction + dir;
                if (m_action >= res->GetActionCount())
                {
                    char text[256];
                    sprintf(text, ACTION_ERROR_TEXT, m_name.c_str(),
                            res->GetActionCount(), m_action);
                    ShowError(text);
                    m_frame = 0;
                }
                else
                {
                    m_frame = m_tick / m_ticksPerFrame % res->GetFrameCount(m_action);
                }
                break;
            }
            break;
        case 1:
        case 3:
            dir = PickDirectionB(m_rot.y);
            if (m_state == 0)
            {
                // Standing: the frame shows how far the head is turned
                // away from the body (frames 0, 2, 3 and 4).
                m_baseAction = 0;
                m_action = m_baseAction + dir;
                int diff = (int)(m_lookAngle - m_bodyAngle);
                // BUG-MACRO-001: the wrap subtracts 180, not 360.
                if (diff >= 180)
                    diff -= 360;
                if (diff < -180)
                    diff += 360;
                if (diff > 45)
                    m_frame = 4;
                else if (diff > 22)
                    m_frame = 3;
                else if (diff > -22)
                    m_frame = 0;
                else if (diff > -45)
                    m_frame = 3;
                else
                    m_frame = 2;
            }
            else if (m_state == 12 || m_state == 13)
            {
                m_baseAction = 8;
                m_action = m_baseAction + dir;
                if (m_action >= res->GetActionCount())
                {
                    char text[256];
                    sprintf(text, ACTION_ERROR_TEXT, m_name.c_str(),
                            res->GetActionCount(), m_action);
                    ShowError(text);
                    m_frame = 0;
                }
                else
                {
                    m_frame = m_tick / m_ticksPerFrame % res->GetFrameCount(m_action);
                }
            }
            break;
        case 4:
            m_frame = m_tick / m_ticksPerFrame % res->GetFrameCount(m_action);
            break;
        }
        break;
    case 14:
        // Play once: when the last frame is reached, hold it (state 3).
        m_frame = m_tick / m_ticksPerFrame;
        if (m_action >= res->GetActionCount())
        {
            char text[256];
            sprintf(text, ACTION_ERROR_TEXT, m_name.c_str(),
                    res->GetActionCount(), m_action);
            ShowError(text);
            m_frame = 0;
        }
        if (m_frame >= res->GetFrameCount(m_action) - 1)
        {
            m_frame = res->GetFrameCount(m_action) - 1;
            SetState(3);
        }
        break;
    case 16:
        m_frame = m_tick / m_ticksPerFrame % res->GetFrameCount(m_action);
        break;
    case 3:
        m_frame = res->GetFrameCount(m_action) - 1;
        break;
    }

    m_tick++;
    if (m_frame >= res->GetFrameCount(m_action))
        m_frame = res->GetFrameCount(m_action) - 1;
    if (m_state == 16)
    {
        // The modulo keeps the frame below the count, so the restart
        // below never happens; the tick simply keeps growing.
        m_frame = m_tick / m_ticksPerFrame % res->GetFrameCount(m_action);
        if (m_frame >= res->GetFrameCount(m_action))
            m_tick = 0;
    }

    // Footsteps compare the previous base action, not the action.
    PlayFootstep(m_prevAction, m_prevFrame);
    m_prevAction = m_baseAction;
    m_prevFrame = m_frame;
}

// Slot 7: the state logic. Always returns 1.
int CMacroActor::StateStep(int state)
{
    CActRes* res = (CActRes*)GetResMgr()->Get(m_resName.c_str());
    float xdiff;
    float zdiff;

    switch (state)
    {
    case 12:
        // Walk toward the target and stand once closer than one unit.
        xdiff = m_destX - m_pos.x;
        zdiff = m_destZ - m_pos.z;
        FaceTo(m_destX, m_destZ);
        Walk(0.15f * m_speed);
        if (abs((int)xdiff) + abs((int)zdiff) < 1)
            SetState(0);
        m_lookAngle = m_rot.y;
        m_bodyAngle = m_lookAngle;
        break;
    case 13:
        if (m_tick > 10000)
            SetState(0);
        break;
    case 14:
        if (m_frame >= res->GetFrameCount(m_action))
            SetState(3);
        break;
    case 16:
        if (m_frame >= res->GetFrameCount(m_action))
            m_tick = 0;
        break;
    }
    return 1;
}

bool CMacroActor::Update()
{
    if (m_state != 0)
    {
        if (m_state == 12 || m_state == 5)
            MoveWithCollision();
        ApplyGravity(1.0f);
    }
    Animate();
    StateStep(m_state);
    return true;
}

// Slot 5. Only message 6 (face an actor) is handled here; everything
// else goes to the shared handler.
void CMacroActor::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    C2dActor* partner = (C2dActor*)sender;
    float dz;
    float diff;
    float dx;

    switch (msg)
    {
    case 3:
        // A cutscene warp without a height uses the ground under the actor,
        // not the placement lift onto nearby model tops.
        if (c == -1)
        {
            m_pos.x = (float)a;
            m_pos.z = (float)b;
            m_groundY = GetWorld()->GetGroundHeight(&m_pos);
            m_pos.y = m_groundY;
            break;
        }
        CArcturusActor::Message(sender, msg, a, b, c);
        break;
    case 6:
        if (m_lookMode == 1)
        {
            // Look at the partner with the head; turn the body only when
            // the head would turn more than 112.5 degrees.
            m_bodyAngle = m_rot.y;
            dx = partner->m_pos.x - m_pos.x;
            dz = partner->m_pos.z - m_pos.z;
            m_lookAngle = RadToDeg(atan2(dx, -dz));
            diff = m_bodyAngle - m_lookAngle;
            if (diff >= 180.0f)
                diff -= 360.0f;
            if (diff < -180.0f)
                diff += 360.0f;
            if (diff > 112.5f)
                m_bodyAngle = m_lookAngle + 90.0f;
            else if (diff < -112.5f)
                m_bodyAngle = m_lookAngle - 90.0f;
            if (m_bodyAngle < 0.0f)
                m_bodyAngle += 360.0f;
            if (m_bodyAngle >= 360.0f)
                m_bodyAngle -= 360.0f;
            m_rot.y = m_bodyAngle;
        }
        else
        {
            FaceTo(partner->m_pos.x, partner->m_pos.z);
        }
        SetState(0);
        break;
    default:
        CArcturusActor::Message(sender, msg, a, b, c);
    }
}

// A cutscene actor cannot be clicked, so it registers no mouse pick
// rectangle.
void CMacroActor::AddPickRect(float x0, float x1, float y0, float y1, int flag)
{
}
