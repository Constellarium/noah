// villager.cpp - villagers and birds on the field maps.
//
// Every sprite placed on a field map becomes one of the three classes
// of this file, chosen by the sprite name: "dove.spr" a CDove,
// "crow.spr" a CCrow, anything else a CVillager. A villager stands,
// wanders inside a leash box (kind 2) or runs its ::Walk label, and
// answers the script messages of the field interpreter. The two birds
// sit until the player comes near and then fly away.
//
// A label is run by handing a line number of the actor's own script to
// the field interpreter (CArcturusFrame::RunScript).
//


#include "Common.h"
#include <stdlib.h>
#include <math.h>
#include "Villager.h"
#include "ActRes.h"
#include "ResMgr.h"
#include "3dContext.h"
#include "3dView.h"
#include "ArcturusFrame.h"
#include "Wave.h"
#include "PlaneConsts.h"

// ---------------------------------------------------------------------
// CVillager
// ---------------------------------------------------------------------

// The static registrar instance.
IMPLEMENT_FACTORY_NAMED(CVillager, "villager")

CVillager::CVillager()
{
    m_ticksPerFrame = 9;
    m_talking = 0;
    m_interrupted = 0;
    m_faceTalker = 1;
    m_13C = 0.0f;
    m_leashZ = 0.0f;
    m_134 = 0.0f;
    m_leashX = 0.0f;
    m_msgLine = -1;
    m_walkLine = -1;
    m_talkLine = -1;
    m_msgDLine = -1;
    m_nextLine = -1;
    m_destZ = 0.0f;
    m_destX = 0.0f;
    m_homeZ = 0.0f;
    m_homeX = 0.0f;
    m_delay = 0;
    m_loopLine = 0;
}

CVillager::~CVillager()
{
}

// Slot 7: the state logic. Returns 1 (keep the object) except where the
// base handler decides.
int CVillager::StateStep(int state)
{
    CActRes* res = (CActRes*)GetResMgr()->Get(m_resName.c_str());
    float xdiff;
    float zdiff;

    switch (state)
    {
    case 10:
        break;
    case 3:
        break;
    case 4:
        // Wait for m_delay ticks, then run the stored label.
        if (m_tick > m_delay)
            GetFrame()->RunScript(m_nextLine, m_name, &m_lines);
        break;
    case 0:
        // With a ::Walk label the label runs again every tick.
        if (m_walkLine != -1)
        {
            GetFrame()->RunScript(m_loopLine, m_name, &m_lines);
            break;
        }
        // Kind 2 wanders: a random tick of 0..199 starts a short walk in
        // a random direction.
        if (m_kind == 2)
        {
            if (m_tick == Rand(200))
            {
                m_blocked = 0;
                SetState(1);
                m_rot.y = (float)Rand(360);
            }
            if (m_tick > 200)
                m_tick = 0;
        }
        break;
    case 1:
        // The random walk: 150 ticks or until the leash stops it.
        Walk(0.15f * m_speed);
        if (m_tick > 150 || m_blocked != 0)
            SetState(0);
        break;
    case 12:
        // Walk to the target (message 4), then run the stored label.
        xdiff = m_destX - m_pos.x;
        zdiff = m_destZ - m_pos.z;
        FaceTo(m_destX, m_destZ);
        Walk(0.15f * m_speed);
        if (abs((int)xdiff) + abs((int)zdiff) < 1)
        {
            SetState(0);
            GetFrame()->RunScript(m_nextLine, m_name, &m_lines);
        }
        break;
    case 13:
        // Message 0x2F: "wait", 10000 ticks.
        if (m_tick > 10000)
        {
            SetState(0);
            GetFrame()->RunScript(m_nextLine, m_name, &m_lines);
        }
        break;
    case 5:
        // A jump: wait for the landing.
        if (m_inAir == 0)
        {
            m_pos.y = m_groundY;
            SetState(0);
        }
        break;
    case 14:
        // Play the action once.
        if (m_frame >= res->GetFrameCount(m_action) - 1)
            SetState(0);
        break;
    case 15:
        break;
    default:
        return CArcturusActor::StateStep(state);
    }
    return 1;
}

// Slot 5: the script messages.
void CVillager::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    C2dActor* partner = (C2dActor*)sender;

    switch (msg)
    {
    case 0x1E:
        m_faceTalker = 0;
        break;
    case 0xD:
        GetFrame()->RunScript(m_msgDLine, m_name, &m_lines);
        break;
    case 0x12:
        // Interrupt a standing villager.
        if (m_state == 0)
            SetState(12);
        m_talking = 0;
        m_interrupted = 1;
        break;
    case 0xC:
        m_msgDLine = a;
        if (m_state != 5 && m_state != 14 && m_state != 16 && m_state != 15)
            SetState(3);
        break;
    case 0x11:
        m_delay = a;
        m_nextLine = b;
        SetState(4);
        break;
    case 0xE:
        // The end of a talk.
        if (m_interrupted)
        {
            m_interrupted = 0;
            break;
        }
        if (m_talking == 0)
        {
            m_nextLine = m_walkLine;
            m_loopLine = m_nextLine;
        }
        else
        {
            m_talking = 0;
        }
        if (m_state != 5 && m_state != 14 && m_state != 16 && m_state != 15)
            SetState(0);
        break;
    case 0x2F:
        m_nextLine = a;
        if (m_talking == 0)
            m_loopLine = m_nextLine - 1;
        SetState(13);
        break;
    case 4:
        m_destX = (float)a;
        m_destZ = (float)b;
        m_nextLine = c;
        if (m_talking == 0)
            m_loopLine = m_nextLine - 1;
        SetState(12);
        break;
    case 0:
        // Talked to.
        if (!m_visible)
            break;
        if (m_talkLine != -1)
        {
            m_talking = 1;
            if (m_faceTalker)
            {
                FaceTo(partner->m_pos.x, partner->m_pos.z);
                Animate();
            }
            if (GetFrame()->m_messageState == 0 && GetFrame()->m_choiceCount == 0)
            {
                g_zone = m_name;
                GetFrame()->RunScript(m_talkLine, m_name, &m_lines);
            }
        }
        break;
    case 0x1C:
        m_kind = a;
        break;
    default:
        CArcturusActor::Message(sender, msg, a, b, c);
    }
}

// Slot 3.
void CVillager::Reset()
{
    C3dContext* ctx;

    m_action = 0;
    m_frame = 0;
    m_inAir = 1;
    SetState(0);
    m_rot.Set(0.0f, 0.0f, 0.0f);
    m_vel.Set(0.0f, 0.0f, 0.0f);
    m_speed = 2.0f;
    if (m_walkLine != -1)
    {
        m_nextLine = m_walkLine;
        m_loopLine = m_nextLine;
    }
    switch (m_kind)
    {
    case 0:
    case 1:
        // Kinds 0 and 1 stand on the ground.
        ctx = (C3dContext*)g_gameFrame->GetContext();
        m_pos.y = ctx->GetGroundHeight(&m_pos);
        m_groundY = m_pos.y;
        break;
    }
    if (m_kind == 4)
        SetState(10);
    else
        SetState(0);
}

// Slot 4. A standing villager does its work only on every 128th call.
bool CVillager::Update()
{
    int result;

    if (m_state != 0)
    {
        ApplyGravity(1.0f);
        if (m_state == 1 || m_state == 12 || m_state == 5)
            MoveInLeash();
    }
    else if (m_idleCount++ & 0x7F)
    {
        return true;
    }
    Animate();
    result = StateStep(m_state);
    if (result == 0)
        return false;
    return true;
}

void CVillager::MoveInLeash()
{
    // Neither local is used; the binary still sets both.
    CVector oldPos = m_pos;
    C3dContext* context = (C3dContext*)g_gameFrame->GetContext();

    m_pos.x += m_vel.x;
    m_pos.z += m_vel.z;
    if (m_state == 1)
    {
        // At an edge of the box: stop there and turn towards home.
        if (m_pos.x < m_homeX - m_leashX)
        {
            m_pos.x = m_homeX - m_leashX;
            m_blocked = 1;
            FaceTo(m_homeX, m_homeZ);
        }
        if (m_homeX + m_leashX < m_pos.x)
        {
            m_pos.x = m_homeX + m_leashX;
            m_blocked = 1;
            FaceTo(m_homeX, m_homeZ);
        }
        if (m_homeZ - m_leashZ > m_pos.z)
        {
            m_pos.z = m_homeZ - m_leashZ;
            m_blocked = 1;
            FaceTo(m_homeX, m_homeZ);
        }
        if (m_homeZ + m_leashZ < m_pos.z)
        {
            m_pos.z = m_homeZ + m_leashZ;
            m_blocked = 1;
            FaceTo(m_homeX, m_homeZ);
        }
    }
    if (m_state != 5)
    {
        m_vel.x = 0.0f;
        m_vel.z = 0.0f;
    }
}

// Slot 8: choose the action and frame. The direction is the facing seen
// from the camera; m_kind says how many directions the sprite has.
void CVillager::Animate()
{
    CActRes* res = (CActRes*)GetResMgr()->Get(m_resName.c_str());
    float relAngle = ((C3dView*)g_gameFrame->CFrame::GetView())->GetYaw() - m_rot.y;
    int dir;

    if (relAngle < 0.0f)
        relAngle += 360.0f;

    if (m_state == 14 || m_state == 16 || m_state == 15)
    {
        // Actions chosen by a script.
        switch (m_state)
        {
        case 14:
            // Play once and hold the last frame.
            m_frame = m_tick / m_ticksPerFrame;
            if (m_frame >= res->GetFrameCount(m_action) - 1)
                m_frame = res->GetFrameCount(m_action) - 1;
            break;
        case 16:
            m_frame = m_tick / m_ticksPerFrame % res->GetFrameCount(m_action);
            break;
        }
    }
    else
    {
        // Bug: m_ticksPerFrame can be 0 here (setactspeed 0).
        switch (m_kind)
        {
        case 0:
        case 2:
            // Four directions: actions 0-3 stand, 4-7 walk.
            dir = (int)relAngle / 90;
            while (dir > 3)
                dir -= 4;
            while (dir < 0)
                dir += 4;
            switch (m_state)
            {
            case 0:
            case 3:
            case 4:
                m_baseAction = 0;
                m_action = m_baseAction + dir;
                m_frame = m_tick / m_ticksPerFrame % res->GetFrameCount(m_action);
                break;
            case 1:
            case 12:
            case 13:
                m_baseAction = 4;
                m_action = m_baseAction + dir;
                m_frame = m_tick / m_ticksPerFrame % res->GetFrameCount(m_action);
                break;
            }
            break;
        case 1:
        case 3:
            // Eight directions: actions 0-7 stand, 8-15 walk.
            dir = (int)((relAngle - 22.5f) / 45.0f);
            while (dir > 7)
                dir -= 8;
            while (dir < 0)
                dir += 8;
            switch (m_state)
            {
            case 0:
            case 3:
            case 4:
                m_baseAction = 0;
                m_action = m_baseAction + dir;
                m_frame = m_tick / m_ticksPerFrame % res->GetFrameCount(m_action);
                break;
            case 1:
            case 12:
            case 13:
                m_baseAction = 8;
                m_action = m_baseAction + dir;
                m_frame = m_tick / m_ticksPerFrame % res->GetFrameCount(m_action);
                break;
            }
            break;
        case 4:
            // One fixed action.
            m_action = 0;
            m_frame = m_tick / m_ticksPerFrame % res->GetFrameCount(m_action);
            break;
        case 5:
            // Eight directions, standing still on frame 0.
            dir = (int)((relAngle - 22.5f) / 45.0f);
            while (dir > 7)
                dir -= 8;
            while (dir < 0)
                dir += 8;
            switch (m_state)
            {
            case 0:
            case 3:
            case 4:
                m_baseAction = 0;
                m_action = m_baseAction + dir;
                m_frame = 0;
                break;
            case 1:
            case 12:
            case 13:
                m_baseAction = 8;
                m_action = m_baseAction + dir;
                m_frame = m_tick / m_ticksPerFrame % res->GetFrameCount(m_action);
                break;
            }
            break;
        }
        if (m_frame >= res->GetFrameCount(m_action))
            m_frame = res->GetFrameCount(m_action) - 1;
    }

    m_tick++;
    PlayFootstep(m_prevAction, m_prevFrame);
    m_prevAction = m_baseAction;
    m_prevFrame = m_frame;
}

// ---------------------------------------------------------------------
// CDove
// ---------------------------------------------------------------------

// The static registrar instance.
IMPLEMENT_FACTORY_NAMED(CDove, "dove")

CDove::CDove()
{
}

CDove::~CDove()
{
}

// No gravity and no leash: a dove sits or flies.
bool CDove::Update()
{
    Animate();
    if (StateStep(m_state))
        return true;
    return false;
}

// A bird cannot be talked to: message 0 is dropped, the others go to
// the villager handler.
void CDove::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    C2dActor* partner = (C2dActor*)sender;

    switch (msg)
    {
    case 0:
        break;
    default:
        CVillager::Message(sender, msg, a, b, c);
    }
}

// Four directions: actions 0-3 sitting, 4-7 flying.
void CDove::Animate()
{
    CActRes* res = (CActRes*)GetResMgr()->Get(m_resName.c_str());
    int dir = PickDirection(m_rot.y);

    switch (m_state)
    {
    case 0:
        m_baseAction = 0;
        m_action = m_baseAction + dir;
        m_frame = m_tick / m_ticksPerFrame % res->GetFrameCount(m_action);
        break;
    case 1:
        m_baseAction = 4;
        m_action = m_baseAction + dir;
        m_frame = m_tick / m_ticksPerFrame % res->GetFrameCount(m_action);
        break;
    }
    m_tick++;
    PlayFootstep(m_prevAction, m_prevFrame);
    m_prevAction = m_baseAction;
    m_prevFrame = m_frame;
}

// State 0 sits until the player is closer than 20, state 1 flies in a
// slow circle (one degree per tick) and returns 0 after 500 ticks, which
// deletes the bird. m_speed holds the vertical speed while flying.
int CDove::StateStep(int state)
{
    CArcturusContext* ctx;

    switch (m_state)
    {
    case 0:
        ctx = (CArcturusContext*)g_gameFrame->GetContext();
        if (ctx->DistanceToFocus(this) < 20.0f)
        {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            // China and the 2001 family play the Korean file name.
            PlayWave("\xc7\xaa\xb5\xe5\xb4\xf6.wav");
#else
            PlayWave("pudedd.wav");
#endif
            SetState(1);
            m_rot.y = (float)Rand(360);
            m_speed = -(float)(Rand(10) + 5) / 10.0f;
            m_vel.Set(sin(DegToRad(m_rot.y)), m_speed, -cos(DegToRad(m_rot.y)));
        }
        break;
    case 1:
        m_rot.y += 1.0f;
        m_vel.Set(sin(DegToRad(m_rot.y)), m_speed, -cos(DegToRad(m_rot.y)));
        m_pos += m_vel;
        if (m_tick > 500)
            return 0;
        break;
    }
    return 1;
}

// A bird registers no mouse pick rectangle.
void CDove::AddPickRect(float x0, float x1, float y0, float y1, int flag)
{
}

// ---------------------------------------------------------------------
// CCrow
// ---------------------------------------------------------------------

// The static registrar instance.
IMPLEMENT_FACTORY_NAMED(CCrow, "crow")

CCrow::CCrow()
{
}

CCrow::~CCrow()
{
}

bool CCrow::Update()
{
    int result;

    if (m_state != 0)
    {
        // In flight the crow also uses the villager's horizontal move,
        // so it moves twice per tick and stays in its leash box.
        if (m_state == 1)
            MoveInLeash();
    }
    Animate();
    result = StateStep(m_state);
    if (result == 0)
        return false;
    return true;
}

void CCrow::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    C2dActor* partner = (C2dActor*)sender;

    switch (msg)
    {
    case 0:
        break;
    default:
        CVillager::Message(sender, msg, a, b, c);
    }
}

// Four directions: actions 4-7 sitting, 8-11 flying.
void CCrow::Animate()
{
    CActRes* res = (CActRes*)GetResMgr()->Get(m_resName.c_str());
    int dir = PickDirection(m_rot.y);

    switch (m_state)
    {
    case 0:
        m_baseAction = 4;
        m_action = m_baseAction + dir;
        m_frame = m_tick / m_ticksPerFrame % res->GetFrameCount(m_action);
        break;
    case 1:
        m_baseAction = 8;
        m_action = m_baseAction + dir;
        m_frame = m_tick / m_ticksPerFrame % res->GetFrameCount(m_action);
        break;
    }
    m_tick++;
    PlayFootstep(m_prevAction, m_prevFrame);
    m_prevAction = m_baseAction;
    m_prevFrame = m_frame;
}

// State 0 looks around (a new facing every 50 ticks) until the player
// is closer than 30; then the crow takes off at a climb angle of 50 to
// 79 degrees and is deleted after 500 ticks of flight.
int CCrow::StateStep(int state)
{
    CArcturusContext* ctx = (CArcturusContext*)g_gameFrame->GetContext();
    float climb;

    switch (m_state)
    {
    case 0:
        if (m_tick % 50 == 0)
            m_rot.y = (float)Rand(360);
        if (ctx->DistanceToFocus(this) < 30.0f)
        {
            climb = (float)(Rand(30) + 50);
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            // China and the 2001 family play the Korean file name.
            PlayWave("\xc7\xaa\xb5\xe5\xb4\xf6.wav");
#else
            PlayWave("pudedd.wav");
#endif
            SetState(1);
            m_speed = 0.5f;
            m_vel.Set(sin(DegToRad(m_rot.y)), -tan(DegToRad(climb)),
                      -cos(DegToRad(m_rot.y)));
        }
        break;
    case 1:
        Walk(0.1f * m_speed);
        m_pos += m_vel;
        if (m_tick > 500)
            return 0;
        break;
    }
    return 1;
}

// Like CVillager::Reset without the ground snap; always state 0.
void CCrow::Reset()
{
    m_action = 0;
    m_frame = 0;
    m_inAir = 1;
    SetState(0);
    m_rot.Set(0.0f, 0.0f, 0.0f);
    m_vel.Set(0.0f, 0.0f, 0.0f);
    m_speed = 2.0f;
    if (m_walkLine != -1)
    {
        m_nextLine = m_walkLine;
        m_loopLine = m_nextLine;
    }
    SetState(0);
}
