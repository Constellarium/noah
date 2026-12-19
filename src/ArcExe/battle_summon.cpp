// battle_summon.cpp - CBattleRecall is a summoned helper in battle: the
// skills 0xB0-0xB5 and the spell 0x3D put one on the field
// (CSession::SpawnRecall, small_88.cpp, through
// CArcturusContext::MakeRecall). A summon fights for its caster's side
// on its own: it waits until its gauge is full, walks to a target, hits
// everything of the other side around it, and steps away again. The
// guardian spirit (kind 5) heals instead. Six kinds are sprites; Tiamas
// (kind 2) is an animated 3D model with an .rma action table, so the
// animation, the attack frames and the drawing have a second code path
// for it.

#include "Common.h"
#include "BattleActor.h"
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

// The battle states a summon uses.
#define RECALL_IDLE     0x2710      // wait for the gauge
#define RECALL_APPROACH 0x2711      // walk to the target
#define RECALL_ATTACK   0x2712
#define RECALL_STEPAWAY 0x2713      // walk to a random point near by
#define RECALL_HIT      0x2714      // knocked back
#define RECALL_DYING    0x2718

CBattleRecall::CBattleRecall()
{
    m_tick = 0;
    m_screenX = 320;
    m_screenY = 240;
    m_arg = 0;
    m_1EC = 10000;
    m_1E8 = 0;
    m_1F0 = 2300;
    m_otherIllusion = 0;
    m_1F8.Set(0.0f, 0.0f, 0.0f);
    m_rot.Set(0.0f, 0.0f, 0.0f);
    m_kind = 0;
    m_model = NULL;
    m_rma = NULL;
    m_modelFrame = 0;
    m_1BC = 1;
    m_hp = 100;
    m_gauge = 0;
    m_hitStop = 0;
    m_slot = 0;
    m_isParty = 1;
}

CBattleRecall::~CBattleRecall()
{
}

// Enter a state and pick its animation: SetAnim(action, ticks per
// frame, end rule). The sprite actions come in sets of four directions
// (0 idle, 4 walk, 8 attack, 12 hit); Tiamas uses its .rma action
// numbers.
void CBattleRecall::ChangeState(int state)
{
    switch (m_kind) {
    case 0:
        switch (state) {
        case RECALL_IDLE:     SetAnim(0, 5, 2); break;
        case RECALL_APPROACH: SetAnim(4, 5, 2); break;
        case RECALL_ATTACK:   SetAnim(8, 5, 0); break;
        case RECALL_HIT:      SetAnim(12, 5, 0); break;
        // BUG-BATTLE-022: the Juggler keeps its attack pose while it steps away.
        case RECALL_STEPAWAY: SetAnim(4, 5, 2); break;
        }
        break;
    case 1:
        switch (state) {
        case RECALL_IDLE:     SetAnim(0, 5, 2); break;
        case RECALL_STEPAWAY: SetAnim(0, 5, 2); break;
        case RECALL_APPROACH: SetAnim(0, 5, 2); break;
        case RECALL_ATTACK:   SetAnim(4, 5, 0); break;
        case RECALL_HIT:      SetAnim(8, 5, 0); break;
        }
        break;
    case 2:
        switch (state) {
        case RECALL_IDLE:     SetAnim(0, 3, 2); break;
        case RECALL_APPROACH: SetAnim(0, 3, 2); break;
        case RECALL_STEPAWAY: SetAnim(0, 3, 2); break;
        case RECALL_ATTACK:   SetAnim(2, 3, 0); break;
        case RECALL_HIT:      SetAnim(3, 3, 0); break;
        case RECALL_DYING:    SetAnim(4, 3, 0); break;
        }
        break;
    case 3:
        switch (state) {
        case RECALL_IDLE:     SetAnim(0, 5, 2); break;
        case RECALL_APPROACH: SetAnim(4, 5, 2); break;
        case RECALL_STEPAWAY: SetAnim(4, 5, 2); break;
        case RECALL_ATTACK:   SetAnim(8, 5, 0); break;
        case RECALL_HIT:      SetAnim(12, 5, 0); break;
        }
        break;
    case 4:
        switch (state) {
        case RECALL_IDLE:     SetAnim(0, 5, 2); break;
        case RECALL_APPROACH: SetAnim(4, 5, 2); break;
        case RECALL_STEPAWAY: SetAnim(4, 5, 2); break;
        case RECALL_ATTACK:   SetAnim(8, 5, 0); break;
        case RECALL_HIT:      SetAnim(12, 5, 0); break;
        }
        break;
    case 5:
    case 6:
        // One action for everything.
        switch (state) {
        case RECALL_IDLE:
        case RECALL_APPROACH:
        case RECALL_ATTACK:
        case RECALL_STEPAWAY:
        case RECALL_HIT:
            SetAnim(0, 5, 2);
            break;
        }
        break;
    default:
        ShowError("Invalid Recall Id");
        Trace(m_kind);
        break;
    }

    switch (state) {
    case BATTLE_STATE_DOWN:
        m_visible = 0;
        break;
    }
    m_state = state;
    m_tick = 0;
}

// Start an animation. Sprites: the action set, restarted. Tiamas: the
// model of the .rma action, from its first frame.
void CBattleRecall::SetAnim(int action, int ticksPerFrame, int endRule)
{
    switch (m_kind) {
    case 0:
    case 1:
    case 3:
    case 4:
    case 5:
    case 6:
        m_baseAction = action;
        m_action = action;
        m_frame = 0;
        m_frameTick = 0;
        m_ticksPerFrame = ticksPerFrame;
        m_endRule = endRule;
        m_animDone = 0;
        m_doneTicks = 0;
        m_attackWait = 0;
        break;
    case 2:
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
        m_attackWait = 0;
        break;
    }
}

// Called once after creation (CArcturusContext::MakeRecall): take the
// caster's place and side, remember the other fighter, load the
// graphics of the kind and start idle with a full gauge.
void CBattleRecall::Setup(CBattleActor* caster, CBattleActor* other, int kind, int arg)
{
    m_pos = caster->m_pos;
    m_casterSlot = caster->m_slot;
    m_slot = m_casterSlot;
    m_casterIsParty = caster->m_isParty;
    m_isParty = m_casterIsParty;
    if (m_casterIsParty)
        m_ownerSlot = caster->m_slot;
    m_otherSlot = other->m_slot;
    m_otherIsParty = other->m_isParty;
    m_kind = kind;
    m_arg = arg;
    m_otherIllusion = other->m_hasIllusion;
    m_hp = 100;
    m_gauge = 100.0f;
    m_target = NULL;

    switch (m_kind) {
    case 0:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        // China and the 2001 family use the Korean file names.
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc0\xfa\xb1\xdb\xb8\xb5_\xb1\xe2\xba\xbb.spr";
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc0\xfa\xb1\xdb\xb8\xb5_\xb1\xe2\xba\xbb.act";
#else
        m_sprName = "monstr\\unwtbr\\jutu\\juglrg_base.spr";
        m_resName = "monstr\\unwtbr\\jutu\\juglrg_base.act";
#endif
        ChangeState(RECALL_IDLE);
        break;
    case 1:
        m_action = 0;
        m_frame = 0;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        // China and the 2001 family use the Korean file names.
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc0\xcc\xc7\xc1\xb8\xae\xc6\xae_\xb1\xe2\xba\xbb.spr";
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc0\xcc\xc7\xc1\xb8\xae\xc6\xae_\xb1\xe2\xba\xbb.act";
#else
        m_sprName = "monstr\\unwtbr\\jutu\\effreete_base.spr";
        m_resName = "monstr\\unwtbr\\jutu\\effreete_base.act";
#endif
        ChangeState(RECALL_IDLE);
        break;
    case 2:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        // China and the 2001 family use the Korean file name.
        m_rma = (CRmaRes*)GetResMgr()->Get("\xc4\xb3\xb8\xaf\xc5\xcd\\\xc6\xbc\xbe\xc6\xb8\xb6\xbd\xba.rma");
#else
        m_rma = (CRmaRes*)GetResMgr()->Get("charic\\tiaamass.rma");
#endif
        ChangeState(RECALL_IDLE);
        break;
    case 3:
        m_action = 0;
        m_frame = 0;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        // China and the 2001 family use the Korean file names.
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbd\xba\xc4\xdd\xc1\xe3_\xb1\xe2\xba\xbb.spr";
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbd\xba\xc4\xdd\xc1\xe3_\xb1\xe2\xba\xbb.act";
#else
        m_sprName = "monstr\\unwtbr\\jutu\\sscuge_base.spr";
        m_resName = "monstr\\unwtbr\\jutu\\sscuge_base.act";
#endif
        ChangeState(RECALL_IDLE);
        break;
    case 4:
        m_action = 0;
        m_frame = 0;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        // China and the 2001 family use the Korean file names.
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc5\xa9\xbd\xba\xb7\xe7_\xb1\xe2\xba\xbb.spr";
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc5\xa9\xbd\xba\xb7\xe7_\xb1\xe2\xba\xbb.act";
#else
        m_sprName = "monstr\\unwtbr\\jutu\\kusuru_base.spr";
        m_resName = "monstr\\unwtbr\\jutu\\kusuru_base.act";
#endif
        ChangeState(RECALL_IDLE);
        break;
    case 5:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        // China and the 2001 family use the Korean file names.
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc0\xaa\xbf\xc0\xba\xea\xc0\xa7\xbd\xba\xc6\xdb_\xb1\xe2\xba\xbb.spr";
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc0\xaa\xbf\xc0\xba\xea\xc0\xa7\xbd\xba\xc6\xdb_\xb1\xe2\xba\xbb.act";
#else
        m_sprName = "monstr\\unwtbr\\jutu\\willowhisper_base.spr";
        m_resName = "monstr\\unwtbr\\jutu\\willowhisper_base.act";
#endif
        ChangeState(RECALL_IDLE);
        m_94 = 0;
        break;
    case 6:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        // China and the 2001 family use the Korean file names.
        m_sprName = "effect\\EF_\xb9\xd9\xc1\xa6\xb6\xf6\xb5\xe5.spr";
        m_resName = "effect\\EF_\xb9\xd9\xc1\xa6\xb6\xf6\xb5\xe5.act";
#else
        m_sprName = "effect\\ef_bazerald.spr";
        m_resName = "effect\\ef_bazerald.act";
#endif
        ChangeState(RECALL_IDLE);
        m_94 = 0;
        break;
    default:
        ShowError("Invalid Recall Id");
        break;
    }
}

// Slot 19: does the current frame land an attack?
int CBattleRecall::PollAttackFrame()
{
    int hit;

    switch (m_kind) {
    case 0:
    case 1:
    case 3:
    case 4:
        return CBattleActor::PollAttackFrame();
    case 2:
        // The .rma marks the hit frames; m_attackWait keeps one hit
        // frame from counting on every tick it is shown.
        if (m_attackWait)
            m_attackWait--;
        if (m_attackWait)
            return 0;
        hit = m_rma->IsHitFrame(m_action, m_modelFrame);
        if (hit && m_attackWait == 0) {
            m_attackWait = m_ticksPerFrame;
            return 1;
        }
        return 0;
    case 5:
    case 6:
        // Every fifth tick.
        if (m_tick % 5 == 0)
            return 1;
        return 0;
    }
    return 0;
}

// Slot 4: one battle tick. Returns false once the summon is gone.
bool CBattleRecall::Update()
{
    if (m_state == BATTLE_STATE_DOWN)
        return true;
    if (m_hitStop) {
        m_hitStop--;
        return true;
    }

    if (m_state == RECALL_IDLE) {
        m_gauge += g_session.ScaleSpeed(0.35f, m_slot, m_isParty);
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
    }
    m_groundY = g_gameFrame->GetWorld()->m_ground->GetHeight(m_pos.x, m_pos.z);
    Animate();
    Integrate();
    // The bird and Bazerald float 12 units above the ground (y grows
    // downwards); the others fall to it.
    if (m_kind == 3 || m_kind == 6)
        m_pos.y = m_groundY - 12.0f;
    else
        Fall(1.0f);

    switch (m_kind) {
    case 3:
        // The human-faced bird attacks once and leaves.
        switch (m_state) {
        case RECALL_IDLE:
            if (!m_target)
                m_target = g_session.HealthiestEnemy();
            if (m_target) {
                if (m_target->m_state == BATTLE_STATE_DOWN)
                    m_target = g_session.HealthiestEnemy();
                if (m_target)
                    FaceTo(m_target->m_pos.x, m_target->m_pos.z);
                if (m_gauge == 100.0f)
                    ChangeState(RECALL_APPROACH);
            }
            break;
        case RECALL_APPROACH:
            if (m_target) {
                FaceTo(m_target->m_pos.x, m_target->m_pos.z);
                Walk(g_session.ScaleSpeed(0.75f, m_slot, m_isParty));
                if (m_target->Distance2d(m_pos.x, m_pos.z) < 15.0f)
                    ChangeState(RECALL_ATTACK);
            } else
                ChangeState(RECALL_IDLE);
            break;
        case RECALL_STEPAWAY:
            FaceTo(m_walkTo.x, m_walkTo.z);
            Walk(g_session.ScaleSpeed(1.0f, m_slot, m_isParty));
            if (m_tick > 120 || Distance2d(m_walkTo.x, m_walkTo.z) < 10.0f)
                ChangeState(RECALL_IDLE);
            break;
        case RECALL_ATTACK:
            if (m_target)
                FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            if (PollAttackFrame())
                Splash(25.0f, m_casterIsParty == 0, NULL);
            if (m_animDone) {
                SpawnEffect(0xD8);
                ChangeState(RECALL_DYING);
                m_walkTo = m_pos;
            }
            break;
        case RECALL_HIT:
            Walk(m_knockSpeed);
            if (m_tick > 120)
                ChangeState(RECALL_IDLE);
            break;
        case RECALL_DYING:
            if (m_tick > 180) {
                ChangeState(BATTLE_STATE_DOWN);
                return false;
            }
            break;
        }
        break;
    case 0:
    case 1:
    case 2:
    case 4:
        // The fighters: wait, approach, hit, step away, repeat.
        switch (m_state) {
        case RECALL_IDLE:
            if (!m_target)
                m_target = g_session.HealthiestEnemy();
            if (m_target) {
                if (m_target->m_state == BATTLE_STATE_DOWN)
                    m_target = g_session.HealthiestEnemy();
                if (m_target)
                    FaceTo(m_target->m_pos.x, m_target->m_pos.z);
                if (m_gauge == 100.0f) {
                    ChangeState(RECALL_APPROACH);
                    m_gauge = 0;
                }
            }
            break;
        case RECALL_APPROACH:
            if (m_target) {
                FaceTo(m_target->m_pos.x, m_target->m_pos.z);
                Walk(g_session.ScaleSpeed(0.75f, m_slot, m_isParty));
                if (m_target->Distance2d(m_pos.x, m_pos.z) < 15.0f)
                    ChangeState(RECALL_ATTACK);
            } else
                ChangeState(RECALL_IDLE);
            break;
        case RECALL_STEPAWAY:
            FaceTo(m_walkTo.x, m_walkTo.z);
            Walk(g_session.ScaleSpeed(1.0f, m_slot, m_isParty));
            if (m_tick > 120 || Distance2d(m_walkTo.x, m_walkTo.z) < 10.0f)
                ChangeState(RECALL_IDLE);
            break;
        case RECALL_ATTACK:
            if (m_target)
                FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            if (PollAttackFrame()) {
                // Both branches are the same call.
                if (m_kind == 0)
                    Splash(25.0f, m_casterIsParty == 0, NULL);
                else
                    Splash(25.0f, m_casterIsParty == 0, NULL);
            }
            if (m_animDone) {
                ChangeState(RECALL_STEPAWAY);
                m_walkTo.x = Rand(80) + m_pos.x - 40.0f;
                m_walkTo.z = Rand(80) + m_pos.z - 40.0f;
            }
            break;
        case RECALL_HIT:
            Walk(m_knockSpeed);
            if (m_tick > 120)
                ChangeState(RECALL_IDLE);
            break;
        case RECALL_DYING:
            if (m_tick > 180) {
                ChangeState(BATTLE_STATE_DOWN);
                return false;
            }
            break;
        }
        break;
    case 6:
        // Bazerald already hits while it approaches, then keeps hitting
        // for 60 ticks.
        switch (m_state) {
        case RECALL_IDLE:
            if (!m_target)
                m_target = g_session.HealthiestEnemy();
            if (m_target) {
                if (m_target->m_state == BATTLE_STATE_DOWN)
                    m_target = g_session.HealthiestEnemy();
                if (m_target)
                    FaceTo(m_target->m_pos.x, m_target->m_pos.z);
                if (m_gauge == 100.0f) {
                    ChangeState(RECALL_APPROACH);
                    m_gauge = 0;
                }
            }
            break;
        case RECALL_APPROACH:
            if (m_target) {
                FaceTo(m_target->m_pos.x, m_target->m_pos.z);
                Walk(g_session.ScaleSpeed(0.75f, m_slot, m_isParty));
                if (m_target->Distance2d(m_pos.x, m_pos.z) < 2.0f || m_tick > 200)
                    ChangeState(RECALL_ATTACK);
            } else
                ChangeState(RECALL_IDLE);
            if (PollAttackFrame())
                Splash(25.0f, m_casterIsParty == 0, NULL);
            break;
        case RECALL_STEPAWAY:
            FaceTo(m_walkTo.x, m_walkTo.z);
            Walk(g_session.ScaleSpeed(1.0f, m_slot, m_isParty));
            if (m_tick > 120 || Distance2d(m_walkTo.x, m_walkTo.z) < 10.0f)
                ChangeState(RECALL_IDLE);
            break;
        case RECALL_ATTACK:
            if (m_target)
                FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            if (PollAttackFrame())
                Splash(25.0f, m_casterIsParty == 0, NULL);
            if (m_tick > 60) {
                ChangeState(RECALL_STEPAWAY);
                m_walkTo.x = Rand(80) + m_pos.x - 40.0f;
                m_walkTo.z = Rand(80) + m_pos.z - 40.0f;
            }
            break;
        case RECALL_HIT:
            Walk(m_knockSpeed);
            if (m_tick > 120)
                ChangeState(RECALL_IDLE);
            break;
        case RECALL_DYING:
            if (m_tick > 180) {
                ChangeState(BATTLE_STATE_DOWN);
                return false;
            }
            break;
        }
        break;
    case 5:
        // The guardian spirit follows the party member who needs it
        // most and heals 5 HP every 23 ticks.
        switch (m_state) {
        case RECALL_IDLE:
            m_target = g_session.MostDrainedPartyFighter();
            if (m_target) {
                FaceTo(m_target->m_pos.x, m_target->m_pos.z);
                if (m_tick % 23 == 0)
                    m_target->Message(this, 0x274F, 5, 0, 0);
                if (m_target->Distance2d(m_pos.x, m_pos.z) > 12.0f)
                    ChangeState(RECALL_APPROACH);
            }
            break;
        case RECALL_APPROACH:
            if (m_target) {
                FaceTo(m_target->m_pos.x, m_target->m_pos.z);
                Walk(g_session.ScaleSpeed(0.6f, m_slot, m_isParty));
                if (m_target->Distance2d(m_pos.x, m_pos.z) < 6.0f)
                    ChangeState(RECALL_IDLE);
            } else
                ChangeState(RECALL_IDLE);
            break;
        case RECALL_HIT:
            Walk(m_knockSpeed);
            if (m_tick > 120)
                ChangeState(RECALL_IDLE);
            break;
        case RECALL_DYING:
            if (m_tick > 180) {
                ChangeState(BATTLE_STATE_DOWN);
                return false;
            }
            break;
        }
        break;
    }
    m_tick++;
    return true;
}

// Slot 10: the shared hit-stop countdown, except for Tiamas.
void CBattleRecall::Slot10()
{
    switch (m_kind) {
    case 0:
    case 1:
    case 3:
    case 4:
    case 5:
    case 6:
        CBattleActor::Slot10();
        break;
    }
}

// Slot 5: 0x2E goes to the shared handler; a hit (0x2712) or an area
// hit (0x2742) knocks the summon back and takes `a` hit points.
void CBattleRecall::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    switch (msg) {
    case 0x2E:
        CBattleObject::Message(sender, msg, a, b, c);
        break;
    case 0x2712:
    case 0x2742:
        ChangeState(RECALL_HIT);
        m_knockSpeed = -1.2f;
        m_hp -= a;
        if (m_hp < 0)
            m_hp = 0;
        if (m_hp == 0)
            ChangeState(RECALL_DYING);
        break;
    }
}

// Slot 8: advance the animation.
void CBattleRecall::Animate()
{
    int dir;
    CActRes* act;

    switch (m_kind) {
    case 0:
    case 1:
    case 3:
    case 4:
    case 5:
    case 6:
        // Sprites: the shared frame step, turned to the facing.
        dir = PickDirection(m_rot.y);
        AdvanceFrame();
        m_action = m_baseAction + dir;
        act = (CActRes*)GetResMgr()->Get(m_resName.c_str());
        if (m_frame >= act->GetFrameCount(m_action))
            m_frame = act->GetFrameCount(m_action) - 1;
        PlayFootstep(m_prevAction, m_prevFrame);
        m_prevAction = m_baseAction;
        m_prevFrame = m_frame;
        break;
    case 2:
        // Tiamas: step the model frame inside the .rma action's range.
        m_tick++;
        if (m_animDone) {
            m_doneTicks++;
        } else {
            if (m_tick % m_ticksPerFrame == 0) {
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
        break;
    }
}

// Slot 6: sprites use the shared draw; Tiamas draws its model.
void CBattleRecall::Draw(CRC* rc, CMatrix* view)
{
    if (!m_visible)
        return;

    // The sprite kinds come first in the source; kind 2 is the 3D model.
    switch (m_kind) {
    case 0:
    case 1:
    case 3:
    case 4:
    case 5:
    case 6:
        CArcturusActor::Draw(rc, view);
        break;
    case 2:
        {
            float   sc = m_model->m_scale;      // model scale
            int     unknown2;   // always 0 here
            CVector ofs = m_model->m_offset;    // model offset
            CMatrix mat;        // object matrix
            int     semi;       // 1 = semi-transparent
            CMatrix world;      // object matrix times view
            int     flags;      // always -1 here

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
            unknown2 = 0;
            semi = 0;
            flags = -1;
            if (m_model->m_alpha != 0xFF)
                semi = 1;
            DrawAnimNode(rc, world, m_modelFrame, m_model->GetRoot(), semi, flags,
                         m_68, unknown2, 0, 0, 0, 1.0f, 1.0f);
        }
        break;
    }
}

// Not called: Splash around `pos` instead of the summon. Unlike Splash,
// both loops send the fixed 10.
bool CBattleRecall::SplashAt(float radius, int toParty, CVector pos, CBattleActor* except)
{
    bool          hit;
    int           idx;
    int           i;
    int           damage;
    CBattleActor* ally;
    CBattleActor* enemy;

    hit = false;
    damage = 10;
    if (m_kind == 0)
        damage = 3;
    if (toParty) {
        for (i = 0; i < g_session.m_battlePartyCount; i++) {
            if (g_session.m_chars[g_session.m_party[i]].m_battleObj) {
                ally = g_session.m_chars[g_session.m_party[i]].m_battleObj;
                if (except != ally && ally->Distance3d(pos.x, pos.y, pos.z) < radius) {
                    ally->Message(this, 0x2742, 10, 0, 0);
                    if (ally->m_state != 0x2723 && ally->m_state != 0x2724)
                        ally->ShowDamage(damage, ally->m_isParty, 0, 0, 0, 0, 0);
                    hit = true;
                }
            }
        }
    } else {
        for (idx = 0; idx < 6; idx++) {
            if (g_session.m_enemies[idx].m_battleObj) {
                enemy = g_session.m_enemies[idx].m_battleObj;
                if (except != enemy && enemy->Distance3d(pos.x, pos.y, pos.z) < radius) {
                    // BUG-BATTLE-004: the summoned Juggler hits enemies for 10 instead of 3.
                    enemy->Message(this, 0x2742, damage, 0, 0);
                    if (enemy->m_state != 0x2723 && enemy->m_state != 0x2724)
                        enemy->ShowDamage(damage, enemy->m_isParty, 0, 0, 0, 0, 0);
                    hit = true;
                }
            }
        }
    }
    return hit;
}

// Hit every fighter of one side (toParty != 0: the party) within
// `radius` of the summon, except `except`: message 0x2742 (area hit)
// and a damage number. The damage is 10, or 3 for the Juggler, which
// comes in five copies. True if anything was hit.
bool CBattleRecall::Splash(float radius, int toParty, CBattleActor* except)
{
    bool          hit;
    int           idx;
    int           i;
    int           damage;
    CBattleActor* ally;
    CBattleActor* enemy;

    hit = false;
    damage = 10;
    if (m_kind == 0)
        damage = 3;
    if (toParty) {
        for (i = 0; i < g_session.m_battlePartyCount; i++) {
            if (g_session.m_chars[g_session.m_party[i]].m_battleObj) {
                ally = g_session.m_chars[g_session.m_party[i]].m_battleObj;
                if (except != ally && ally->Distance3d(m_pos.x, m_pos.y, m_pos.z) < radius) {
                    ally->Message(this, 0x2742, damage, 0, 0);
                    if (ally->m_state != 0x2723 && ally->m_state != 0x2724)
                        ally->ShowDamage(damage, ally->m_isParty, 0, 0, 0, 0, 0);
                    hit = true;
                }
            }
        }
    } else {
        for (idx = 0; idx < 6; idx++) {
            if (g_session.m_enemies[idx].m_battleObj) {
                enemy = g_session.m_enemies[idx].m_battleObj;
                if (except != enemy && enemy->Distance3d(m_pos.x, m_pos.y, m_pos.z) < radius) {
                    // BUG-BATTLE-004: the summoned Juggler hits enemies for 10 instead of 3.
                    enemy->Message(this, 0x2742, damage, 0, 0);
                    if (enemy->m_state != 0x2723 && enemy->m_state != 0x2724)
                        enemy->ShowDamage(damage, enemy->m_isParty, 0, 0, 0, 0, 0);
                    hit = true;
                }
            }
        }
    }
    return hit;
}
