// battle_base.cpp - the base classes of the 3D monsters.
//
// The three base classes of the monsters that are drawn as animated 3D
// models (.rsm with an .rma action table) instead of sprites:
// CBattleEnemy3d holds what both kinds share (model animation, drawing,
// fading, a set of AI helpers), CBattleFlyingEnemy3d and
// CBattleGroundEnemy3d add the per-frame update and a few AI states.
// Every 3D monster class derives from one of the last two and calls
// the helpers from its own AI (slot 7).
//


#include "Common.h"
#include "BattleEnemy.h"
#include "Session.h"
#include "ArcturusFrame.h"
#include "3dContext.h"
#include "Ground.h"
#include "ResMgr.h"
#include "ActRes.h"
#include "RmaRes.h"
#include "AnimModel.h"
#include "Math3d.h"
#include "RC.h"
#include "App.h"
#include <math.h>

// The battle states (ENEMY_*) are in BattleEnemy.h.

CBattleEnemy3d::CBattleEnemy3d()
{
    m_modelFrame = 0;
    m_rma = NULL;
    m_model = NULL;
    m_rot.Set(0.0f, 0.0f, 0.0f);
    m_200.Set(0.0f, 0.0f, 0.0f);
    m_action = -1;
    m_ticksPerFrame = 1;
    m_flashMode = 0;
    m_flashOn = 0;
    m_flashAlpha = 0xFF;
    m_fade = 0xFF;
    m_fadeStep = 3;
    m_228 = 0;
}

CBattleEnemy3d::~CBattleEnemy3d()
{
}

// Turn to face the point (x, z): m_rot.y in degrees, 0 to 360.
void CBattleEnemy3d::FaceTo(float x, float z)
{
    float dx;
    float dz;

    dx = x - m_pos.x;
    m_rot.y = RadToDeg((float)atan2(dx, -(dz = z - m_pos.z)));
    if (m_rot.y >= 360.0f)
        m_rot.y -= 360.0f;
    if (m_rot.y < 0.0f)
        m_rot.y += 360.0f;
}

// Slot 19: does the current model frame land an attack? The .rma marks
// the hit frames; m_attackWait keeps one hit frame from counting on
// every tick it is shown.
int CBattleEnemy3d::PollAttackFrame()
{
    int hit;

    if (m_attackWait)
        m_attackWait--;
    if (m_attackWait)
        return 0;
    hit = m_rma->IsHitFrame(m_action, m_modelFrame);
    if (hit && m_attackWait == 0) {
        m_attackWait = m_ticksPerFrame;
        return hit;
    }
    return 0;
}

// Start .rma action `action`: its model, from its first frame.
void CBattleEnemy3d::SetAnim(int action, int ticksPerFrame, int endRule)
{
    m_model = (C3dAnimModelRes*)GetResMgr()->Get(m_rma->GetModelName(action).c_str());
    m_baseAction = action;
    if (m_rma->IsDefined(action)) {
        m_action = action;
        m_modelFrame = m_rma->GetStart(m_action);
    } else {
        ShowError("\xbe\xf8\xb4\xc2 \xbe\xd7\xbc\xc7\xc0\xd3!!");    // "없는 액션임!!" ("no such action!!")
        m_action = -1;
        m_modelFrame = 0;
    }
    m_frame = 0;
    m_frameTick = 0;
    m_ticksPerFrame = ticksPerFrame;
    m_backwards = 0;
    if (m_ticksPerFrame < 1)
        m_ticksPerFrame = 1;
    m_endRule = endRule;
    m_animDone = 0;
    m_doneTicks = 0;
    m_tick = 0;
    m_attackWait = 0;
}

// Slot 15. The monster classes pick their animations themselves; here
// only the states with a shared meaning.
void CBattleEnemy3d::ChangeState(int state)
{
    m_shakeTimer = 0;
    m_inHitReaction = 0;
    switch (state) {
    case ENEMY_GONE:
        CBattleEnemy::ChangeState(state);
        break;
    case BATTLE_STATE_DOWN:
        CBattleEnemy::ChangeState(state);
        break;
    case ENEMY_DYING:
        CBattleEnemy::ChangeState(state);
        break;
    case ENEMY_STUNNED:
        m_animDone = 1;
        m_endRule = 0;
        m_shakeTimer = 1200;
        break;
    case ENEMY_274D:
        m_endRule = 0;
        m_shakeTimer = 1200;
        break;
    case ENEMY_FROZEN:
        m_animDone = 1;
        m_endRule = 0;
        m_tint = 0xEE0033FF;
        m_shakeTimer = 1200;
        break;
    }
    SetState(state);
}

// Slot 8: step the model frame inside the .rma action's range.
void CBattleEnemy3d::Animate()
{
    m_tick++;
    if (m_animDone) {
        m_doneTicks++;
    } else {
        // BUG-RSA-029: m_ticksPerFrame can be 0 (setactspeed 0), which divides by zero.
        if (m_ticksPerFrame > 0 && m_tick % m_ticksPerFrame == 0) {
            if (m_backwards == 0)
                m_modelFrame++;
            else
                m_modelFrame--;
        }
        if (m_action == -1) {
            if (m_modelFrame >= m_model->m_frameCount) {
                if (m_endRule == 0) {
                    m_modelFrame = m_model->m_frameCount - 1;
                    m_animDone = 1;
                } else
                    m_modelFrame = 0;
            }
        } else if (m_modelFrame > m_rma->GetEnd(m_action) ||
                   m_modelFrame < m_rma->GetStart(m_action)) {
            if (m_endRule == 0) {
                m_modelFrame = m_rma->GetEnd(m_action);
                m_animDone = 1;
            } else if (m_endRule == 2) {
                m_modelFrame = m_rma->GetStart(m_action);
            } else if (m_endRule == 3) {
                if (m_backwards == 0) {
                    m_modelFrame = m_rma->GetEnd(m_action);
                    m_backwards = 1;
                } else {
                    m_modelFrame = m_rma->GetStart(m_action);
                    m_backwards = 0;
                }
            } else {
                if (m_backwards == 0) {
                    m_modelFrame = m_rma->GetEnd(m_action);
                    m_backwards = 1;
                } else {
                    m_modelFrame = m_rma->GetStart(m_action);
                    m_backwards = 0;
                    m_animDone = 1;
                }
            }
        }
    }
}

// Slot 10: count m_68 down to 0.
void CBattleEnemy3d::Slot10()
{
    if (m_68 > 0)
        m_68--;
}

// Slot 7, the shared part of the AI: idle faces the target; a fallen
// monster fades out and is gone after 120 ticks.
int CBattleEnemy3d::StateStep(int state)
{
    switch (state) {
    case ENEMY_IDLE:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        break;
    case ENEMY_WARPED:
        if (m_tick > 120)
            ChangeState(ENEMY_GONE);
        Fade(2);
        m_tint = (m_fade << 24) + 0xFFFF00;
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

// Slot 5: everything goes to the enemy handler. The unused copy and
// the empty switch are what is left of a message switch.
void CBattleEnemy3d::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    default:
        CBattleEnemy::Message(sender, msg, a, b, c);
    }
}

// Fade out by `step` (never above the model's own alpha); at 0 the
// monster is switched off.
void CBattleEnemy3d::Fade(int step)
{
    if (!m_visible)
        return;
    if (m_fade > m_model->m_alpha)
        m_fade = m_model->m_alpha;
    m_fade -= step;
    if (m_fade < 0)
        m_fade = 0;
    if (m_fade == 0)
        m_visible = 0;
}

// Idle targeting: face the nearest party member; with gauge 20 or
// more, a 1 in 8 chance per tick to counter-attack (10 gauge).
void CBattleEnemy3d::IdleTargeting()
{
    CBattleActor* t;

    m_target = g_session.NearestPartyFighter(m_slot, m_isParty);
    if (m_target)
        FaceTo(m_target->m_pos.x, m_target->m_pos.z);
    if (m_gauge >= 20.0f && Rand(8) == 4) {
        t = g_session.EnemyCounterTarget(m_slot);
        if (t) {
            m_target = t;
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            ChangeState(ENEMY_ATTACK);
            m_gauge -= 10.0f;
        }
    }
}

// A melee attack: swing on the attack frame; true once the animation
// has ended.
bool CBattleEnemy3d::MeleeState()
{
    if (!m_target) {
        ChangeState(ENEMY_IDLE);
        return false;
    }
    if (PollAttackFrame())
        g_session.Swing(m_slot, m_isParty, 1.0f);
    if (m_animDone)
        return true;
    return false;
}

// Set-up of a hit reaction: gain gauge, slow the knock-back, land.
void CBattleEnemy3d::HitReaction(float gain, float div)
{
    m_gauge = gain + m_gauge;
    if (m_gauge > 100.0f)
        m_gauge = 100.0f;
    m_knockSpeed /= div;
    m_vel.y = 0.0f;
    m_inAir = 0;
}

// The first tick of a skill state: effect, battle message 10 and the
// skill countdown.
void CBattleEnemy3d::SkillStart(int ticks)
{
    if (m_tick == 1) {
        SpawnEffect(0x3F3);
        g_gameFrame->Message(this, 10, 30, 0, 0);
        m_hitImmuneTicks = ticks;
    }
}

// The cast state: cast on the cast frame, idle at the end.
void CBattleEnemy3d::CastState()
{
    if (!m_target) {
        ChangeState(ENEMY_IDLE);
        return;
    }
    if (m_target)
        FaceTo(m_target->m_pos.x, m_target->m_pos.z);
    if (PollAttackFrame()) {
        if (m_useSkill)
            g_session.CastSkill(m_slot, m_isParty);
        else
            g_session.CastMagic(m_slot, m_isParty);
    }
    if (m_animDone)
        ChangeState(ENEMY_IDLE);
}

// Slot 20: 3D monsters draw no target marker.
void CBattleEnemy3d::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
}

// Slot 6: draw the model, its shadow and (debug views 2 and 3) its pick
// box, and store the screen point of the root's first vertex.
void CBattleEnemy3d::Draw(CRC* rc, CMatrix* view)
{
    if (!m_visible)
        return;

    float   sc = m_model->m_scale;      // model scale
    int     blinkArg;   // -1 / 1 while m_shakeTimer runs, else 0
    CVector ofs = m_model->m_offset;    // model offset
    CMatrix mat;        // object matrix
    int     semi;       // 1 = semi-transparent
    CMatrix world;      // object matrix times view
    int     col;        // vertex colour, -1 = unchanged

    mat.SetScale(sc, sc, sc);
    mat.Translate(ofs);
    mat.RotateY(DegToRad(m_rot.y));
    mat.RotateX(DegToRad(m_rot.x));
    mat.RotateZ(DegToRad(m_rot.z));
    mat.Translate(m_pos);
    world.Multiply(mat, *view);
    // Light the model once (the result is kept in the model).
    if (m_model->m_lit == 0) {
        CVector lightDir;
        CVector color;
        CVector ambient;
        lightDir.Set(1.0f, 1.0f, 0.0f);
        lightDir.Normalize();
        color.Set(1.0f, 1.0f, 1.0f);
        ambient.Set(0.45f, 0.45f, 0.45f);
        int shade = m_model->m_shadeType;
        int alpha = m_model->m_alpha;
        m_model->GetRoot()->Light(world, m_modelFrame, lightDir, color, ambient,
                                  shade, alpha);
        m_model->m_lit = 1;
    }

    if (m_modelFrame >= m_model->m_frameCount || m_modelFrame < 0)
        ShowError(m_name.c_str());
    blinkArg = 0;
    if (m_shakeTimer) {
        blinkArg = m_shakeSide ? 1 : -1;
        if (m_tick % 2 == 0)
            m_shakeSide = 1 - m_shakeSide;
    }
    semi = 0;
    col = -1;
    if (m_model->m_alpha != 0xFF)
        semi = 1;
    if (m_flashMode == 1 || m_flashMode == 2) {
        m_flashOn = 1 - m_flashOn;
        if (m_flashOn) {
            semi = 0;
            if (m_flashAlpha != 0xFF) {
                semi = 1;
                col = m_flashAlpha << 24;
            }
        }
    }
    if (m_tint != 0xFFFFFFFF) {
        semi = 1;
        col = m_tint;
    }
    if (m_fade != 0xFF) {
        semi = 1;
        col = (m_fade << 24) + (m_tint & 0xFFFFFF);
    }
    DrawAnimNode(rc, world, m_modelFrame, m_model->GetRoot(), semi, col,
                 m_68, blinkArg, m_flashMode, 0, 0, 1.0f, 1.0f);
    CBattleObject::DrawShadow(rc, view, m_shadowScale);
    if (GetFrame()->m_game.m_battleView == 2 || GetFrame()->m_game.m_battleView == 3)
        DrawPickBox(rc, world);

    // The screen point of the monster (battle messages and numbers).
    {
        C3dAnimNode* root;
        D3DTLVERTEX v;      // only sx and sy are used
        int         i;
        CVector     pt;
        float       inverseZ;
        std::list<C3dAnimNode*>::iterator it = m_model->m_nodes.begin();

        root = *it;
        for (i = 0; i < 1; i++) {
            pt.Transform(root->m_frames[m_modelFrame].m_verts[i], world);
            if (pt.z < CLIP_NEAR)
                pt.z = CLIP_NEAR;
            inverseZ = 1.0f / pt.z;
            m_screenX = (int)(v.sx = pt.x * inverseZ * rc->m_projScaleX + rc->m_centerX);
            m_screenY = (int)(v.sy = pt.y * inverseZ * rc->m_proj08 + rc->m_centerY);
        }
    }
}

// Register the screen rectangle around all vertices of the model as a
// mouse pick box of kind 5. Note that it starts from
// the inverted full screen, so the box only grows from the vertices.
void CBattleEnemy3d::DrawPickBox(CRC* rc, CMatrix& world)
{
    // (The mixed names only steer the stack slots.)
    int         vCur;       // vertex index
    C3dAnimNode* nodePtr;
    int         min_x;
    float       inverseZ;
    CVector     pt;
    int         minY;
    D3DTLVERTEX v;          // only sx and sy are used
    int         max_x;
    int         maxSy;

    minY = rc->m_halfHeight * 2;
    maxSy = 0;
    min_x = rc->m_halfWidth * 2;
    max_x = 0;
    std::list<C3dAnimNode*>::iterator it = m_model->m_nodes.begin();
    while (it != m_model->m_nodes.end()) {
        nodePtr = *it;
        for (vCur = 0; vCur < nodePtr->m_vertCount; vCur++) {
            pt.Transform(nodePtr->m_frames[m_modelFrame].m_verts[vCur], world);
            if (pt.z < CLIP_NEAR)
                pt.z = CLIP_NEAR;
            inverseZ = 1.0f / pt.z;
            v.sx = pt.x * inverseZ * rc->m_projScaleX + rc->m_centerX;
            v.sy = pt.y * inverseZ * rc->m_proj08 + rc->m_centerY;
            if (minY > v.sy)
                minY = (int)v.sy;
            if (maxSy < v.sy)
                maxSy = (int)v.sy;
            if (min_x > v.sx)
                min_x = (int)v.sx;
            if (max_x < v.sx)
                max_x = (int)v.sx;
        }
        it++;
    }
    g_pickList.Add(min_x, max_x, minY, maxSy, 5, this);
}

CBattleFlyingEnemy3d::CBattleFlyingEnemy3d()
{
    m_1E8 = 1;
}

CBattleFlyingEnemy3d::~CBattleFlyingEnemy3d()
{
}

// Slot 4: one battle tick. Returns false once the monster is gone.
bool CBattleFlyingEnemy3d::Update()
{
    int result;

    if (m_state == BATTLE_STATE_DOWN)
        return true;
    if (m_shakeTimer > 0)
        m_shakeTimer--;
    if (m_68 > 0)
        m_68--;
    if (m_hitStop > 0) {
        m_hitStop--;
        return true;
    }
    if (m_hitImmuneTicks > 0)
        m_hitImmuneTicks--;
    g_session.ProcessException(m_slot, m_isParty);
    if (m_battleOn && m_state == ENEMY_IDLE) {
        m_gauge += g_session.ScaleSpeed(0.35f, m_slot, m_isParty);
        if (g_session.ScaleSpeed(0.35f, m_slot, m_isParty) + m_gauge >= 100.0f &&
            m_gauge < 100.0f) {
            m_turns++;
            g_session.SetTurnFlag(m_data->m_name.c_str(), m_turns);
        }
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
        if (m_gauge >= 100.0f && m_state == ENEMY_IDLE)
            g_gameFrame->Message(this, 9, m_slot, m_isParty, 0);
    }
    Fall(0.5f);
    Animate();
    Integrate();
    result = StateStep(m_state);
    if (result == 0)
        return false;
    return true;
}

// Slot 7: the flyer's death (once the battle runs): skill 0xB8 on
// itself, the death effects, fade, and gone at the end.
int CBattleFlyingEnemy3d::StateStep(int state)
{
    switch (state) {
    case ENEMY_DYING:
        m_hitImmuneTicks = 5;
        if (!m_battleOn) {
            m_tick = 0;
            return 1;
        }
        if (m_tick <= 1) {
            m_skillId = 0xB8;
            m_target = g_session.m_enemies[m_slot].m_battleObj;
            SpawnEffect(0x3F9);
            SpawnEffect(0xD5);
            g_session.CastSkill(m_slot, m_isParty);
        }
        Fade(m_fadeStep);
        if (m_animDone) {
            g_gameFrame->Message(NULL, 4, 5, 1, 2);
            ChangeState(ENEMY_GONE);
        }
        if (m_dyingCount > 3)
            ChangeState(ENEMY_GONE);
        break;
    default:
        return CBattleEnemy3d::StateStep(state);
    }
    return 1;
}

CBattleGroundEnemy3d::CBattleGroundEnemy3d()
{
}

CBattleGroundEnemy3d::~CBattleGroundEnemy3d()
{
}

// Slot 4: as the flyer's, but with the monster's own gravity, and the
// tick that asks for an action ends there.
bool CBattleGroundEnemy3d::Update()
{
    int result;

    if (m_state == BATTLE_STATE_DOWN)
        return true;
    if (m_shakeTimer > 0)
        m_shakeTimer--;
    if (m_68 > 0)
        m_68--;
    if (m_hitStop > 0) {
        m_hitStop--;
        return true;
    }
    if (m_hitImmuneTicks > 0)
        m_hitImmuneTicks--;
    g_session.ProcessException(m_slot, m_isParty);
    if (m_battleOn && m_state == ENEMY_IDLE) {
        m_gauge += g_session.ScaleSpeed(0.35f, m_slot, m_isParty);
        if (g_session.ScaleSpeed(0.35f, m_slot, m_isParty) + m_gauge >= 100.0f &&
            m_gauge < 100.0f) {
            m_turns++;
            g_session.SetTurnFlag(m_data->m_name.c_str(), m_turns);
        }
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
        if (m_gauge >= 100.0f && m_state == ENEMY_IDLE) {
            g_gameFrame->Message(this, 9, m_slot, m_isParty, 0);
            return true;
        }
    }
    Fall(m_gravity);
    Animate();
    Integrate();
    result = StateStep(m_state);
    if (result == 0)
        return false;
    return true;
}

// Slot 7: the walking monster's shared states.
int CBattleGroundEnemy3d::StateStep(int state)
{
    float step;     // walk distance per tick
    float reach;
    float dist;

    switch (state) {
    case ENEMY_IDLE:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        break;
    case ENEMY_APPROACH:
        step = g_session.ScaleSpeed(1.0f, m_slot, m_isParty);
        reach = g_session.AttackReach(m_slot, m_isParty);
        dist = 0.0f;
        if (m_target) {
            dist = m_target->Distance2d(m_pos.x, m_pos.z);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        Walk(step);
        if (reach / 2.5f > dist)
            ChangeState(ENEMY_ATTACK);
        if (m_stuckTicks > 55 || m_tick > 600) {
            m_gauge = 50.0f;
            ChangeState(ENEMY_IDLE);
        }
        break;
    case ENEMY_ATTACK:
        if (PollAttackFrame())
            g_session.Swing(m_slot, m_isParty, 1.0f);
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_DYING:
        m_hitImmuneTicks = 5;
        if (!m_battleOn) {
            m_tick = 0;
            return 1;
        }
        if (m_tick == 1) {
            m_skillId = 0xB8;
            m_target = g_session.m_enemies[m_slot].m_battleObj;
            g_session.CastSkill(m_slot, m_isParty);
            SpawnEffect(0x3F9);
            SpawnEffect(0xD5);
        }
        Fade(m_fadeStep);
        if (m_animDone) {
            g_gameFrame->Message(NULL, 4, 5, 1, 2);
            ChangeState(ENEMY_GONE);
        }
        if (m_dyingCount > 3)
            ChangeState(ENEMY_GONE);
        break;
    case ENEMY_STEP_BACK:
        FaceTo(m_walkTo.x, m_walkTo.z);
        Walk(g_session.ScaleSpeed(m_speed, m_slot, m_isParty));
        if (m_tick > 35 || Distance2d(m_walkTo.x, m_walkTo.z) < 5.0f) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        break;
    case ENEMY_HIT:
    case ENEMY_HIT2:
        Walk(m_knockSpeed);
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    default:
        return CBattleEnemy3d::StateStep(state);
    }
    return 1;
}
