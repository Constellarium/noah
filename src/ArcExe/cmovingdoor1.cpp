// cmovingdoor1.cpp - CMovingDoor1, the map model that scripts create by
// the name "movingdoor1": a door that slides open along -x.
//
// State 9 has no case in StateStep, so a "close" message only stops the
// slide; the door does not move back. This is how the shipped code behaves.

#include "Common.h"
#include "MovingDoor1.h"
#include "PlaneConsts.h"

IMPLEMENT_FACTORY_NAMED(CMovingDoor1, "movingdoor1")

CMovingDoor1::CMovingDoor1()
{
}

CMovingDoor1::~CMovingDoor1()
{
}

void CMovingDoor1::Reset()
{
    CArcturus3dActor::Reset();
    SetState(8);
}

bool CMovingDoor1::Update()
{
    // A script line queued with a delay (RSM command 0x11) runs once
    // the state timer passes the delay.
    if (m_delayPending && m_timer > m_delay) {
        GetFrame()->RunScript(m_delayLine, m_name, &m_lines);
        m_delayPending = 0;
    }
    m_timer++;
    return StateStep(m_state) ? true : false;
}

void CMovingDoor1::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    switch (msg) {
    case 7:     // open
        SetState(7);
        break;
    case 8:     // close
        SetState(9);
        break;
    default:
        CArcturus3dActor::Message(sender, msg, a, b, c);
        break;
    }
}

int CMovingDoor1::StateStep(int state)
{
    switch (state) {
    case 7:
        if (m_timer > 48)
            SetState(6);
        m_pos.x -= 0.5f;

        // Rebuild the placement matrix, as the C3dActor setup does.
        m_matrix.SetRotationY(DegToRad(m_rot.y));
        m_matrix.RotateX(DegToRad(m_rot.x));
        m_matrix.RotateZ(DegToRad(m_rot.z));
        m_matrix.Translate(m_pos);
        m_matrix.Scale(m_scale.x, m_scale.y, m_scale.z);
        m_inverse.SetInverse3x3(m_matrix);
        SetAnimFrame(0);
        break;
    }
    return 1;
}
