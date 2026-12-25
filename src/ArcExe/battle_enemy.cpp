// battle_enemy.cpp - the base of every battle monster (CBattleEnemy), the
// two bases of the sprite (2D) monsters (CBattleGroundEnemy,
// CBattleFlyingEnemy) and the 183 sprite monster classes.
//
// Each monster class is headed by its class name and the Korean name it is
// registered under.

#include "Common.h"
#include "BattleEnemy.h"
#include "BattleMonster.h"
#include "Session.h"
#include "ArcturusFrame.h"
#include "Effect.h"
#include "Wave.h"
#include "3dContext.h"
#include "BattleTotals.h"
#include "Skill.h"
#include "ResMgr.h"
#include <math.h>
#include "ActRes.h"
// Non-COMDAT 64.0f (a literal would fold into display's). It
// sits before the plane triple in the DVD's const section, so it is declared
// before RC.h (VC6 uses declaration order).
static const float kTick64 = 64.0f;
#include "RC.h"

CBattleEnemy::CBattleEnemy()
{
    m_data = NULL;
    m_wanderX = 0.0f;
    m_wanderZ = 0.0f;
    m_isParty = 0;
    m_captionZoom = 1.0f;
    m_apCaptionZoom = 1.0f;
    m_1E8 = 0;
    m_useSkill = 0;
    m_stunDeltaY = 0;
    m_shadowScale = 1.0f;
    m_dyingCount = 0;
}

CBattleEnemy::~CBattleEnemy()
{
}

bool CBattleEnemy::IsHpLow()
{
    if (m_data->m_hp < m_data->m_maxHp / 4)
        return true;
    return false;
}

bool CBattleEnemy::IsBpLow()
{
    if (m_data->m_bp < m_data->m_maxBp / 4)
        return true;
    return false;
}

// The saved state of a hit reaction is one that must not be resumed
// (the hit returns to idle instead).
bool CBattleEnemy::IsNoResumeState()
{
    if (m_savedState == ENEMY_HIT || m_savedState == ENEMY_APPROACH
        || m_savedState == ENEMY_FROZEN || m_savedState == ENEMY_STUNNED
        || m_savedState == ENEMY_274D || m_savedState == 0x274F
        || m_savedState == 0x275F)
        return true;
    return false;
}

void CBattleEnemy::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_gravity = 1.0f;
    m_inAir = 0;
    m_vel.y = 0.0f;
    m_shakeTimer = 0;
    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_272F:
        m_tint = 0x00FFFFFF;
        m_94 = 0;
        SetAnim(0, 8, 2);
        m_gauge = (float)Rand(50);
        break;
    case ENEMY_IDLE:
    case 0x2723:
    case 0x273F:
        m_inHitReaction = 0;
        SetAnim(0, 8, 2);
        break;
    case 0x2724:
        SetAnim(0, 8, 0);
        m_animDone = 1;
        break;
    case ENEMY_STUNNED:
        SetAnim(0, 6, 2);
        m_shakeTimer = 1200;
        break;
    case ENEMY_274D:
        SetAnim(4, 6, 0);
        m_shakeTimer = 1200;
        break;
    case ENEMY_APPROACH:
        SetAnim(8, 6, 2);
        break;
    case ENEMY_MOVE:
    case ENEMY_WALK_TO:
        SetAnim(8, 8, 2);
        break;
    case ENEMY_272C:
        SetAnim(8, 8, 2);
        break;
    case ENEMY_ATTACK:
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
    case 0x2717:
        m_inHitReaction = 1;
        if (m_state == ENEMY_ATTACK)
            m_state = ENEMY_IDLE;
        m_savedState = m_state;
        m_savedTick = m_tick;
        SetAnim(4, 6, 0);
        g_session.SetEnemyStatus(m_data, 8, 0);
        break;
    case 0x274F:
        m_animDone = 1;
        m_endRule = 0;
        break;
    case 0x275F:
        m_animDone = 1;
        m_endRule = 0;
        m_tint = 0xEE665051;
        break;
    case ENEMY_FROZEN:
        m_animDone = 1;
        m_endRule = 0;
        m_tint = 0xEE0033FF;
        m_shakeTimer = 1200;
        break;
    case ENEMY_STEP_BACK:
        if (m_target) {
            CVector back = m_pos - m_target->m_pos;
            back *= 2.0f;
            back += m_pos;
            m_walkTo.Set(back.x, back.y, back.z);
        } else
            m_walkTo.Set(m_pos.x, m_pos.y, m_pos.z);
        SetAnim(8, 6, 2);
        break;
    case ENEMY_DYING:
        m_scaleX = 1.0f;
        m_scaleY = 1.0f;
        if (m_dyingCount == 0)
            g_session.SetDeathFlag(m_data->m_name.c_str());
        m_dyingCount++;
        break;
    case ENEMY_GONE:
        g_battleTotals.m_exp += m_data->m_expGain;
        g_battleTotals.m_gold += m_data->m_goldGain;
        g_battleTotals.m_enemyLevel = m_data->m_level;
        m_visible = 0;
        break;
    case BATTLE_STATE_DOWN:
        g_session.m_enemyCount--;
        m_data->m_battleObj = NULL;
        m_data = NULL;
        g_session.UpdateBattleSpeeds();
        break;
    }
    SetState(state);
}

// Slot 7: the per-frame step of the states every monster shares. Returns
// 0 when the monster is to be removed.
int CBattleEnemy::StateStep(int state)
{
    switch (state) {
    case 0x2765:
        ChangeState(ENEMY_APPROACH);
        break;
    case ENEMY_272F: {
        if (m_tint < 0xFFFFFFFF)
            m_tint += 0x04000000;
        if (m_tick > kTick64) {
            m_tint = 0xFFFFFFFF;
            m_94 = 1;
            ChangeState(ENEMY_IDLE);
        }
        CBattleActor* nearest = g_session.NearestPartyFighter(m_slot, m_isParty);
        if (nearest) {
            m_target = nearest;
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        break;
    }
    case 0x2723: {
        CBattleActor* target = g_session.NearestPartyFighter(m_slot, m_isParty);
        if (target) {
            m_target = target;
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        if (m_gauge == 100.0f)
            ChangeState(ENEMY_IDLE);
        break;
    }
    case 0x2724:
        if (m_tick > 23)
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_WARPED:
        if (m_tick > 120)
            ChangeState(ENEMY_GONE);
        if (m_tick < 2) {
            m_68 = 0xFFFFFFFF;
            m_tint = 0xFFFFFF00;
        } else {
            m_scaleY += 0.019f * m_scaleY;
            AddTint(-6, 0, 0, 0);
        }
        break;
    case 0x274F:
        m_shakeTimer = 2;
        if (m_tick > 300) {
            ChangeState(ENEMY_IDLE);
            m_shakeTimer = 0;
        }
        break;
    case 0x275F:
        if (m_tick > 1200)
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_FROZEN:
        if (m_tick > 1200)
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_STUNNED:
        if (m_tick > 500)
            ChangeState(ENEMY_IDLE);
        m_gauge = 1.0f;
        break;
    case ENEMY_274D:
        if (m_tick > 60)
            ChangeState(ENEMY_STUNNED);
        m_gauge = 1.0f;
        break;
    case ENEMY_IDLE:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        break;
    case ENEMY_APPROACH: {
        float step = g_session.ScaleSpeed(0.7f, m_slot, m_isParty);
        float reach = g_session.AttackReach(m_slot, m_isParty);
        float dist = 0.0f;
        if (m_target) {
            dist = Distance2d(m_target->m_pos.x, m_target->m_pos.z);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        Walk(step);
        if (reach - reach / 5.0f > dist)
            ChangeState(ENEMY_ATTACK);
        if (m_stuckTicks > 55 || m_tick > 600) {
            m_gauge = 50.0f;
            ChangeState(ENEMY_IDLE);
        }
        break;
    }
    case ENEMY_MOVE:
        FaceTo(m_destX, m_destZ);
        Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
        if (Distance2d(m_destX, m_destZ) < 2.0f || m_stuckTicks > 55 || m_tick > 600)
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_WALK_TO:
        FaceTo(m_walkTarget->m_pos.x, m_walkTarget->m_pos.z);
        Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
        if (Distance2d(m_walkTarget->m_pos.x, m_walkTarget->m_pos.z) < 2.0f || m_stuckTicks > 55 || m_tick > 600)
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_272C:
        if (m_tick % 3 == 0) {
            m_wanderX = (float)(Rand(100) - 50);
            m_wanderZ = (float)(Rand(100) - 50);
            if (m_wanderX >= 0.0f)
                m_wanderX += 50.0f;
            else
                m_wanderX -= 50.0f;
            if (m_wanderZ >= 0.0f)
                m_wanderZ += 50.0f;
            else
                m_wanderZ -= 50.0f;
        }
        FaceTo(m_pos.x + m_wanderX, m_pos.z + m_wanderZ);
        Walk(g_session.ScaleSpeed(0.5f, m_slot, m_isParty));
        if (m_tick > 150) {
            m_gauge = 0.0f;
            ChangeState(ENEMY_IDLE);
        }
        break;
    case ENEMY_STEP_BACK:
        FaceTo(m_walkTo.x, m_walkTo.z);
        Walk(g_session.ScaleSpeed(0.8f, m_slot, m_isParty));
        if (m_tick > 35 || Distance2d(m_walkTo.x, m_walkTo.z) < 5.0f) {
            ChangeState(ENEMY_IDLE);
            if (m_target)
                FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        break;
    case ENEMY_ATTACK:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (PollAttackFrame())
            g_session.Swing(m_slot, m_isParty, 1.0f);
        if (m_animDone)
            ChangeState(ENEMY_STEP_BACK);
        break;
    case ENEMY_HIT:
    case 0x2717:
        m_knockSpeed /= 1.05f;
        Walk(m_knockSpeed);
        if (m_tick > 35) {
            if (IsNoResumeState())
                ChangeState(ENEMY_IDLE);
            else {
                ChangeState(m_savedState);
                m_tick = m_savedTick;
            }
            if (state == 0x2717)
                ChangeState(0x273F);
        }
        break;
    case 0x273F:
        if (m_tick == 1) {
            CArcturusEffect* effect = SpawnEffect(0x3FE);
            effect->m_relPos.y = (float)(m_stunDeltaY - 15);
        }
        if (m_tick > 300)
            ChangeState(ENEMY_IDLE);
        break;
    case 0x274E:
        AddTint(-6, 0, 0, 0);
        if (m_tick > 120) {
            m_state = BATTLE_STATE_DOWN;
            g_session.m_enemyCount--;
            m_visible = 0;
            m_data->m_battleObj = NULL;
            m_data = NULL;
            g_session.UpdateBattleSpeeds();
            return 0;
        }
        break;
    case ENEMY_DYING:
        if (!m_battleOn) {
            m_tick = 0;
            return 1;
        }
        if (m_tick < 6) {
        } else if (m_tick < 7) {
            m_68 = 0xFFFFFFFF;
            m_tint = 0xFFFF0000;
        } else if (m_tick < 55) {
            m_scaleX += 0.02f * m_scaleX;
            m_scaleY += 0.02f * m_scaleY;
            if (m_tick == 35)
                SpawnEffect(0xCD);
            AddTint(-6, 0, 0, 0);
        } else
            ChangeState(ENEMY_GONE);
        if (m_dyingCount > 3)
            ChangeState(ENEMY_GONE);
        break;
    case ENEMY_GONE:
        if (!m_battleOn)
            return 1;
        if (m_tick > 23) {
            ChangeState(BATTLE_STATE_DOWN);
            return 0;
        }
        break;
    }
    return 1;
}

void CBattleEnemy::Draw(CRC* rc, CMatrix* view)
{
    if (!m_visible)
        return;
    DrawSprite(rc, view);
    DrawShadow(rc, view, m_shadowScale);
    if (GetFrame()->m_game.m_battleView == 2 || GetFrame()->m_game.m_battleView == 3)
        DrawPickBox(rc, view);
}

// Slot 5: the hits (0x2712 melee, 0x2742, 0x2748, 0x274D split hit),
// the orders (0x2727) and the status messages. The damage comes off BP
// first; status bit 0x40 keeps the monster at 1 HP.
void CBattleEnemy::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CBattleActor* from = (CBattleActor*)sender;

    switch (msg) {
    case 0x2724:
        if (m_hitImmuneTicks)
            break;
        if (IsOutOfAction())
            break;
        if (m_state == ENEMY_DYING)
            break;
        ChangeState(ENEMY_272C);
        m_hitStop = 15;
        m_hitImmuneTicks = 1;
        break;
    case 0x2747:
        if (IsOutOfAction())
            break;
        ChangeState(0x274F);
        break;
    case 0x274A:
        if (IsOutOfAction())
            break;
        ChangeState(0x275F);
        break;
    case 0x2749:
        if (IsOutOfAction())
            break;
        ChangeState(ENEMY_WARPED);
        break;
    case MSG_SET_MAGIC_REFLECT:
        m_reflectMagic = 1;
        break;
    case MSG_SET_MAGIC_BLOCK:
        m_blockMagic = 1;
        break;
    case 0x2739:
        if (IsOutOfAction())
            break;
        // BUG-BATTLE-008: the knock-out message restarts a death already under way.
        if (m_state == ENEMY_DYING)
            break;
        m_data->m_bp = 0;
        m_data->m_hp = 0;
        ChangeState(ENEMY_DYING);
        break;
    case ENEMY_274D:
        if (m_hitImmuneTicks)
            break;
        if (IsOutOfAction())
            break;
        // BUG-BATTLE-008 / BUG-BATTLE-029: a hit on a dying enemy restarts its death
        // animation and can take the MVP.
        if (m_state == ENEMY_DYING || m_data->m_hp <= 0)
            break;
        if ((m_state == 0x2723 || m_state == 0x2724) && msg == MSG_MELEE_HIT) {
            if (from) {
                m_target = from;
                FaceTo(from->m_pos.x, from->m_pos.z);
            }
            m_rot.y += (float)(Rand(80) - 40);
            m_hitStop = 10;
            m_hitImmuneTicks = 1;
            ChangeState(0x2724);
            sender->Message(this, MSG_ATTACK_PARRIED, 0, 0, 0);
            SpawnEffect(0xCE);
        } else {
            g_session.SetEnemyStatus(m_data, 8, 0);
            m_scaleX = 1.0f;
            m_scaleY = 1.0f;
            int damage = a;
            int hpDamage = b;
            m_68 = 15;
            m_hitStop = 15;
            m_hitImmuneTicks = 1;
            g_gameFrame->Message(NULL, 5, 100, 0, 0);
            if (from)
                FaceTo(from->m_pos.x, from->m_pos.z);
                m_rot.y += (float)(Rand(80) - 40);
                if (m_rot.y >= 360.0f)
                    m_rot.y -= 360.0f;
                if (m_rot.y < 0.0f)
                    m_rot.y += 360.0f;
            m_inAir = 1;
            ChangeState(ENEMY_HIT);
            if (sender)
                sender->Message(this, MSG_HIT_LANDED, a + b, 0, 0);
            if (m_data->m_bp == 0) {
                m_data->m_hp -= damage + hpDamage;
                    if ((m_data->m_status & 0x40) && m_data->m_hp <= 0)
                        m_data->m_hp = 1;
                    if (m_data->m_hp <= 0) {
                        if (sender && m_state != ENEMY_DYING && ((CBattleObject*)sender)->m_ownerSlot != -1)
                            g_battleTotals.m_mvp = g_session.m_party[((CBattleObject*)sender)->m_ownerSlot];
                        m_data->m_hp = 0;
                        ChangeState(ENEMY_DYING);
                    }
            } else {
                m_data->m_bp -= damage;
                if (m_data->m_bp <= 0) {
                    // BUG-BATTLE-040: a split hit that empties BP exactly loses its second part.
                    if (m_data->m_bp < 0)
                        m_data->m_hp += m_data->m_bp;
                    m_data->m_hp -= hpDamage;
                    if ((m_data->m_status & 0x40) && m_data->m_hp <= 0)
                        m_data->m_hp = 1;
                    if (m_data->m_hp <= 0) {
                        if (sender && m_state != ENEMY_DYING && ((CBattleObject*)sender)->m_ownerSlot != -1)
                            g_battleTotals.m_mvp = g_session.m_party[((CBattleObject*)sender)->m_ownerSlot];
                        m_data->m_hp = 0;
                        ChangeState(ENEMY_DYING);
                    }
                    m_data->m_bp = 0;
                } else {
                    m_data->m_hp -= hpDamage;
                    if ((m_data->m_status & 0x40) && m_data->m_hp <= 0)
                        m_data->m_hp = 1;
                    if (m_data->m_hp <= 0) {
                        if (sender && m_state != ENEMY_DYING && ((CBattleObject*)sender)->m_ownerSlot != -1)
                            g_battleTotals.m_mvp = g_session.m_party[((CBattleObject*)sender)->m_ownerSlot];
                        m_data->m_hp = 0;
                        ChangeState(ENEMY_DYING);
                    }
                }
            }
        }
        break;
    case MSG_MELEE_HIT:
    case 0x2742:
    case 0x2748:
        if (m_hitImmuneTicks)
            break;
        if (IsOutOfAction())
            break;
        // BUG-BATTLE-008 / BUG-BATTLE-029: a hit on a dying enemy restarts its death
        // animation and can take the MVP.
        if (m_state == ENEMY_DYING || m_data->m_hp <= 0)
            break;
        if ((m_state == 0x2723 || m_state == 0x2724) && msg == MSG_MELEE_HIT && b != 3) {
            int damage = a;
            if (from) {
                m_target = from;
                FaceTo(from->m_pos.x, from->m_pos.z);
            }
            m_rot.y += (float)(Rand(80) - 40);
            m_hitStop = 10;
            m_hitImmuneTicks = 1;
            ChangeState(0x2724);
            if (msg == MSG_MELEE_HIT)
                sender->Message(this, MSG_ATTACK_PARRIED, 0, 0, 0);
            SpawnEffect(0xCE);
        } else {
            g_session.SetEnemyStatus(m_data, 8, 0);
            m_scaleX = 1.0f;
            m_scaleY = 1.0f;
            int damage = a;
            m_68 = 15;
            m_hitStop = 15;
            m_hitImmuneTicks = 1;
            g_gameFrame->Message(NULL, 5, 100, 0, 0);
            if (msg == 0x2742 || msg == 0x2748)
                ShowDamage(damage, 0, 0, 0, 0, 0, 0);
            if (from)
                FaceTo(from->m_pos.x, from->m_pos.z);
                m_rot.y += (float)(Rand(80) - 40);
                if (m_rot.y >= 360.0f)
                    m_rot.y -= 360.0f;
                if (m_rot.y < 0.0f)
                    m_rot.y += 360.0f;
            if (c == 1 && msg == MSG_MELEE_HIT)
                m_knockSpeed = 0.0f;
            else if (c == 2 && msg == MSG_MELEE_HIT) {
                m_knockSpeed = -5.0f;
                m_hitStop = 0;
            } else
                m_knockSpeed = -2.5f;
            m_inAir = 1;
            if (c != 0 && msg == 0x2742)
                m_vel.y = (float)c * -1.5f;
            else
                m_vel.y = -1.5f;
            if (c == 1 && msg == MSG_MELEE_HIT) {
                m_vel.y = 0.0f;
                m_inAir = 0;
            }
            ChangeState(ENEMY_HIT);
            if (sender)
                sender->Message(this, MSG_HIT_LANDED, a, 0, 0);
            if (m_data->m_bp == 0) {
                m_data->m_hp -= damage;
                    if ((m_data->m_status & 0x40) && m_data->m_hp <= 0)
                        m_data->m_hp = 1;
                    if (m_data->m_hp <= 0) {
                        if (sender && m_state != ENEMY_DYING && ((CBattleObject*)sender)->m_ownerSlot != -1)
                            g_battleTotals.m_mvp = g_session.m_party[((CBattleObject*)sender)->m_ownerSlot];
                        m_data->m_hp = 0;
                        ChangeState(ENEMY_DYING);
                    }
            } else {
                m_data->m_bp -= damage;
                if (m_data->m_bp <= 0) {
                    m_data->m_hp += m_data->m_bp;
                    if ((m_data->m_status & 0x40) && m_data->m_hp <= 0)
                        m_data->m_hp = 1;
                    if (m_data->m_hp <= 0) {
                        if (sender && m_state != ENEMY_DYING && ((CBattleObject*)sender)->m_ownerSlot != -1)
                            g_battleTotals.m_mvp = g_session.m_party[((CBattleObject*)sender)->m_ownerSlot];
                        m_data->m_hp = 0;
                        ChangeState(ENEMY_DYING);
                    }
                    m_data->m_bp = 0;
                }
            }
            if (msg == 0x2742) {
                m_shakeTimer = 30;
                m_hitStop = 30;
                m_hitImmuneTicks = 1;
            }
        }
        break;
    case MSG_ATTACK_PARRIED:
        if (m_hitImmuneTicks)
            break;
        if (IsOutOfAction())
            break;
        if (m_state == ENEMY_DYING)
            break;
        m_hitStop = 25;
        m_knockSpeed = -1.5f;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb9\xb0\xb8\xae\xb5\xa5\xb9\xcc\xc1\xf6" "1.wav");
#else
        PlayWave("wtridamage1.wav");
#endif
        break;
    case MSG_HIT_LANDED:
        m_hitStop = 15;
        g_session.HitEffect(m_slot, m_isParty, from);
        g_gameFrame->Message(NULL, 4, 3, 7, 1);
        break;
    case 0x271C:
        break;
    case MSG_FULL_HEAL:
        m_data->m_hp = m_data->m_maxHp;
        break;
    case 0x2740:
        ShowWord(6, 0, 0, 0);
        break;
    case 0x273F:
        ShowWord(3, 0, 0, 0);
        break;
    case 0x2728:
        m_destX = *(float*)a;
        m_destZ = *(float*)b;
        break;
    case 0x273E:
        m_skillId = a;
        break;
    case 0x2727: {
        m_gauge = 0.0f;
        if (a)
            m_target = (CBattleActor*)a;
        int order = b;
        if (order == 0)
            ChangeState(0x2765);
        else if (order == 2)
            ChangeState(ENEMY_MOVE);
        else if (order == 4)
            ChangeState(0x274E);
        else if (order == 10) {
            ChangeState(ENEMY_SKILL);
            m_useSkill = 1;
        } else if (order == 9) {
            ChangeState(ENEMY_MAGIC);
            m_useSkill = 0;
        } else if (order == 1) {
            ChangeState(0x2723);
            m_gauge = 50.0f;
        }
        break;
    }
    default:
        CBattleActor::Message(sender, msg, a, b, c);
    }
}

// ---- CBattleGroundEnemy -------------------------------------------------

CBattleGroundEnemy::CBattleGroundEnemy()
{
}

CBattleGroundEnemy::~CBattleGroundEnemy()
{
}

// Slot 4: the timers, the status tick, the turn gauge, then gravity,
// animation, integration and the AI tick.
bool CBattleGroundEnemy::Update()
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
        }
    }
    Fall(m_gravity);
    Animate();
    Integrate();
    result = StateStep(m_state);
    // BUG-BATTLE-010: an enemy walking into skill range never gives up when blocked or stuck.
    if ((m_state == ENEMY_RUSH1 || m_state == ENEMY_RUSH2 || m_state == ENEMY_RUSH3)
        && (m_stuckTicks > 55 || m_tick > 600)) {
        m_gauge = 50.0f;
        ChangeState(ENEMY_IDLE);
    }
    if (result == 0)
        return false;
    return true;
}

void CBattleGroundEnemy::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    switch (msg) {
    default:
        CBattleEnemy::Message(sender, msg, a, b, c);
    }
}

// ---- CBattleFlyingEnemy -------------------------------------------------

CBattleFlyingEnemy::CBattleFlyingEnemy()
{
    m_inAir = 1;
    m_downTimer = 0;
    m_hoverHeight = 15.5f;
    m_1E8 = 1;
}

CBattleFlyingEnemy::~CBattleFlyingEnemy()
{
}

// Slot 4: as the ground monster's, but it also counts down the
// knock-down timer and hovers instead of falling.
bool CBattleFlyingEnemy::Update()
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
    if (m_downTimer > 0)
        m_downTimer--;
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
        }
    }
    Hover();
    Animate();
    Integrate();
    result = StateStep(m_state);
    // BUG-BATTLE-010: an enemy walking into skill range never gives up when blocked or stuck.
    if ((m_state == ENEMY_RUSH1 || m_state == ENEMY_RUSH2 || m_state == ENEMY_RUSH3)
        && (m_stuckTicks > 55 || m_tick > 600)) {
        m_gauge = 50.0f;
        ChangeState(ENEMY_IDLE);
    }
    if (result == 0)
        return false;
    return true;
}

// Slot 15: a blocked spell knocks the flyer down for five seconds.
void CBattleFlyingEnemy::ChangeState(int state)
{
    switch (state) {
    case 0x274B:
    case 0x275F:
        m_downTimer = 300;
        CBattleEnemy::ChangeState(state);
        break;
    default:
        CBattleEnemy::ChangeState(state);
    }
}

// Slot 21: hold the hover height, or fall and bounce while knocked down.
void CBattleFlyingEnemy::Hover()
{
    CVector oldPos = m_pos;
    C3dContext* context = (C3dContext*)g_gameFrame->GetContext();

    m_groundY = context->GetGroundHeight(&m_pos);
    if (m_downTimer != 0) {
        m_vel.y += 0.1f;
        if (context->IsSolid(m_pos)) {
            SpawnEffect(0x3F1);
            while (context->IsSolid(m_pos))
                m_pos.y -= 1.0f;
            m_vel.y = -m_vel.y;
            if (m_vel.y > -0.6)
                m_vel.y = 0.0f;
        }
    } else {
        if (m_pos.y > m_groundY - m_hoverHeight + 0.2f)
            m_vel.y = -0.35f;
        else if (m_pos.y < m_groundY - m_hoverHeight - 0.2f)
            m_vel.y = 0.35f;
        else
            m_vel.y = 0.0f;
    }
    if (m_vel.y >= 2.0f)
        m_vel.y = 2.0f;
    if (m_vel.y <= -1.0f)
        m_vel.y = -1.0f;
    m_pos.y += m_vel.y;
}

// Slot 5: a hit knocks the flyer down for 50 ticks. The 274D case comes first: the DVD jump table sends 2712/2742/2748 to the second identical block.
void CBattleFlyingEnemy::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CBattleActor* from = (CBattleActor*)sender;

    switch (msg) {
    case 0x2724:
        if (IsOutOfAction())
            break;
        if (m_hitImmuneTicks)
            break;
        if (m_state == 0x2718)
            break;
        ChangeState(ENEMY_272C);
        m_hitStop = 15;
        m_hitImmuneTicks = 1;
        m_downTimer = 1;
        break;
    case ENEMY_274D:
        m_downTimer = 50;
        CBattleEnemy::Message(sender, msg, a, b, c);
        break;
    case MSG_MELEE_HIT:
    case 0x2742:
    case 0x2748:
        m_downTimer = 50;
        CBattleEnemy::Message(sender, msg, a, b, c);
        break;
    default:
        CBattleEnemy::Message(sender, msg, a, b, c);
    }
}

// ---------------------------------------------------------------------
// CBattleDragonFly (크리피모스), a flyer
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleDragonFly, "\xc5\xa9\xb8\xae\xc7\xc7\xb8\xf0\xbd\xba")

CBattleDragonFly::CBattleDragonFly()
{
}

CBattleDragonFly::~CBattleDragonFly()
{
}

void CBattleDragonFly::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    SetAfterimage(0, 10, 0x88FFFFFF);
    m_inHitReaction = 0;
    switch (state) {
    case ENEMY_HIT:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb9\xc2\xc5\xbb\xb8\xae\xbd\xba\xc5\xa9\xb5\xa5\xb9\xcc\xc1\xf6.wav");
#else
        PlayWave("mutlrisskudamage.wav");
#endif
        CBattleFlyingEnemy::ChangeState(state);
        break;
    case ENEMY_DYING:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb9\xc2\xc5\xbb\xb8\xae\xbd\xba\xc5\xa9\xc1\xd7\xc0\xbd.wav");
#else
        PlayWave("mutlrisskudeth.wav");
#endif
        CBattleFlyingEnemy::ChangeState(state);
        break;
    case ENEMY_ATTACK:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb9\xc2\xc5\xbb\xb8\xae\xbd\xba\xc5\xa9\xb0\xf8\xb0\xdd.wav");
#else
        PlayWave("mutlrisskuattk.wav");
#endif
        SetAnim(12, 8, 0);
        break;
    default:
        CBattleFlyingEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleDragonFly::StateStep(int state)
{
    switch (state) {
    case ENEMY_ATTACK:
        Walk(g_session.ScaleSpeed(0.5f, m_slot, m_isParty));
        if (PollAttackFrame())
            g_session.Swing(m_slot, m_isParty, 1.0f);
        if (m_animDone)
            ChangeState(ENEMY_STEP_BACK);
        break;
    case ENEMY_APPROACH:
        if (m_tick % 10 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb9\xc2\xc5\xbb\xb8\xae\xbd\xba\xc5\xa9\xc0\xcc\xb5\xbf.wav");
#else
            PlayWave("mutlrisskumove.wav");
#endif
        return CBattleEnemy::StateStep(state);
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleDragonFly::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get("\xb8\xf3\xbd\xba\xc5\xcd\\battleChar.act"),
                    (CSprRes*)GetResMgr()->Get("\xb8\xf3\xbd\xba\xc5\xcd\\battleChar.spr"),
#else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get("monstr\\battleChar.act"),
                    (CSprRes*)GetResMgr()->Get("monstr\\battleChar.spr"),
#endif
                    2, 0, 1.5f, 0, 0xFFFF0000, 1);
    else
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get("\xb8\xf3\xbd\xba\xc5\xcd\\battleChar.act"),
                    (CSprRes*)GetResMgr()->Get("\xb8\xf3\xbd\xba\xc5\xcd\\battleChar.spr"),
#else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get("monstr\\battleChar.act"),
                    (CSprRes*)GetResMgr()->Get("monstr\\battleChar.spr"),
#endif
                    2, 0, 1.0f, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleWildBoar (멧돼지)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleWildBoar, "\xb8\xe4\xb5\xc5\xc1\xf6")

CBattleWildBoar::CBattleWildBoar()
{
}

CBattleWildBoar::~CBattleWildBoar()
{
}

void CBattleWildBoar::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    SetAfterimage(0, 10, 0x88FFFFFF);
    m_inHitReaction = 0;
    switch (state) {
    case ENEMY_DYING:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb8\xe4\xb5\xc5\xc1\xf6\xc1\xd7\xc0\xbd.wav");
#else
        PlayWave("savagedeth.wav");
#endif
        CBattleEnemy::ChangeState(state);
        break;
    case ENEMY_HIT:
        CBattleEnemy::ChangeState(state);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(20, 8, 0);
        m_inAir = 1;
        m_vel.y = -1.7f;
        break;
    case 0x2766:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb8\xe4\xb5\xc5\xc1\xf6\xb6\xa5\xc6\xc4\xb1\xe2.wav");
#else
        PlayWave("savageetpagi.wav");
#endif
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 2);
        break;
    case 0x2767:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb8\xe4\xb5\xc5\xc1\xf6\xb5\xb9\xb0\xdd.wav");
#else
        PlayWave("savagedlkk.wav");
#endif
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(16, 6, 2);
        break;
    case 0x2769:
        SetAnim(8, 6, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(20, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleWildBoar::StateStep(int state)
{
    switch (state) {
    case ENEMY_ATTACK:
        Walk(g_session.ScaleSpeed(1.5f, m_slot, m_isParty));
        if (m_animDone) {
            ChangeState(ENEMY_STEP_BACK);
            g_session.Swing(m_slot, m_isParty, 1.0f);
        }
        break;
    case ENEMY_SKILL:
        ChangeState(0x2766);
        break;
    case 0x2766:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_tick > 95)
            ChangeState(0x2769);
        break;
    case 0x2769:
    {
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        Walk(g_session.ScaleSpeed(1.2f, m_slot, m_isParty));
        float reach = g_session.AttackReach(m_slot, m_isParty);
        if (m_target && Distance2d(m_target->m_pos.x, m_target->m_pos.z) < reach * 2)
            ChangeState(0x2767);
        if (m_stuckTicks > 55 || m_tick > 600) {
            m_gauge = 50.0f;
            ChangeState(ENEMY_IDLE);
        }
        break;
    }
    case 0x2767:
    {
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        Walk(g_session.ScaleSpeed(1.5f, m_slot, m_isParty));
        float reach = g_session.AttackReach(m_slot, m_isParty);
        if (m_target && Distance2d(m_target->m_pos.x, m_target->m_pos.z) < reach - reach / 5.0f)
            ChangeState(ENEMY_CAST);
        if (m_stuckTicks > 55 || m_tick > 600)
            ChangeState(ENEMY_IDLE);
        break;
    }
    case ENEMY_CAST:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (m_tick <= 1) {
            m_vel.y = -1.0f;
            m_inAir = 1;
            m_gravity = 0.1f;
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_animDone) {
            if (m_useSkill)
                g_session.CastSkill(m_slot, m_isParty);
            else
                g_session.CastMagic(m_slot, m_isParty);
            m_gravity = 1.0f;
            m_inAir = 0;
            m_vel.y = 0.0f;
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleWildBoar::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get("\xb8\xf3\xbd\xba\xc5\xcd\\battleChar.act"),
                    (CSprRes*)GetResMgr()->Get("\xb8\xf3\xbd\xba\xc5\xcd\\battleChar.spr"),
#else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get("monstr\\battleChar.act"),
                    (CSprRes*)GetResMgr()->Get("monstr\\battleChar.spr"),
#endif
                    0, 0, 1.5f, 0, 0xFFFF0000, 1);
    else
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get("\xb8\xf3\xbd\xba\xc5\xcd\\battleChar.act"),
                    (CSprRes*)GetResMgr()->Get("\xb8\xf3\xbd\xba\xc5\xcd\\battleChar.spr"),
#else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get("monstr\\battleChar.act"),
                    (CSprRes*)GetResMgr()->Get("monstr\\battleChar.spr"),
#endif
                    0, 0, 1.0f, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleHedgehog (고슴도치)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleHedgehog, "\xb0\xed\xbd\xbf\xb5\xb5\xc4\xa1")

CBattleHedgehog::CBattleHedgehog()
{
}

CBattleHedgehog::~CBattleHedgehog()
{
}

void CBattleHedgehog::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        if (Rand(2)) {
            SetAnim(0, 8, 2);
        } else {
            SetAnim(20, 8, 2);
        }
        break;
    case ENEMY_HIT:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb0\xed\xbd\xbf\xb5\xb5\xc4\xa1\xb5\xa5\xb9\xcc\xc1\xf6.wav");
#else
        PlayWave("gosumdocdamage.wav");
#endif
        CBattleEnemy::ChangeState(state);
        break;
    case ENEMY_DYING:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb0\xed\xbd\xbf\xb5\xb5\xc4\xa1\xc1\xd7\xc0\xbd.wav");
#else
        PlayWave("gosumdocdeth.wav");
#endif
        CBattleEnemy::ChangeState(state);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(16, 8, 0);
        m_inAir = 1;
        m_vel.y = -1.7f;
        break;
    case 0x2768:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case 0x2767:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(16, 8, 2);
        m_inAir = 1;
        m_vel.y = -1.0f;
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(16, 8, 0);
        m_inAir = 1;
        m_vel.y = -1.7f;
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleHedgehog::StateStep(int state)
{
    float reach;

    switch (state) {
    case ENEMY_ATTACK:
        Walk(g_session.ScaleSpeed(1.5f, m_slot, m_isParty));
        if (PollAttackFrame())
            g_session.Swing(m_slot, m_isParty, 1.0f);
        if (m_animDone)
            ChangeState(ENEMY_STEP_BACK);
        break;
    case ENEMY_SKILL:
        ChangeState(0x2768);
        break;
    case 0x2768:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_tick > 75)
            ChangeState(0x2767);
        break;
    case 0x2767:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        Walk(g_session.ScaleSpeed(1.5f, m_slot, m_isParty));
        reach = g_session.AttackReach(m_slot, m_isParty);
        if (m_target && Distance2d(m_target->m_pos.x, m_target->m_pos.z) < reach - reach / 5.0f)
            ChangeState(ENEMY_CAST);
        if (m_stuckTicks > 55 || m_tick > 600)
            ChangeState(ENEMY_IDLE);
        if (!m_inAir) {
            m_inAir = 1;
            m_vel.y = -1.0f;
        }
        break;
    case ENEMY_CAST:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (m_tick <= 1) {
            m_vel.y = -1.0f;
            m_inAir = 1;
            m_gravity = 0.1f;
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            m_gravity = 1.0f;
            m_inAir = 0;
            m_vel.y = 0.0f;
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleHedgehog::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get("\xb8\xf3\xbd\xba\xc5\xcd\\battleChar.act"),
                    (CSprRes*)GetResMgr()->Get("\xb8\xf3\xbd\xba\xc5\xcd\\battleChar.spr"),
#else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get("monstr\\battleChar.act"),
                    (CSprRes*)GetResMgr()->Get("monstr\\battleChar.spr"),
#endif
                    1, 0, 1.5f, 0, 0xFFFF0000, 1);
    else
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get("\xb8\xf3\xbd\xba\xc5\xcd\\battleChar.act"),
                    (CSprRes*)GetResMgr()->Get("\xb8\xf3\xbd\xba\xc5\xcd\\battleChar.spr"),
#else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get("monstr\\battleChar.act"),
                    (CSprRes*)GetResMgr()->Get("monstr\\battleChar.spr"),
#endif
                    1, 0, 1.0f, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleSpider (독거미)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleSpider, "\xb5\xb6\xb0\xc5\xb9\xcc")

CBattleSpider::CBattleSpider()
{
}

CBattleSpider::~CBattleSpider()
{
}

void CBattleSpider::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case 0x272D:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(16, 8, 0);
        m_inAir = 1;
        m_vel.y = -1.2f;
        break;
    case 0x276A:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 4, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(16, 4, 0);
        m_inAir = 1;
        m_vel.y = -1.2f;
        break;
    case ENEMY_HIT:
    case ENEMY_DYING:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleSpider::StateStep(int state)
{
    float reach;

    switch (state) {
    case 0x2765:
        ChangeState(ENEMY_APPROACH);
        break;
    case ENEMY_APPROACH:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
        reach = g_session.AttackReach(m_slot, m_isParty);
        if (m_target && Distance2d(m_target->m_pos.x, m_target->m_pos.z) < reach - reach / 5.0f)
            ChangeState(0x276A);
        if (m_stuckTicks > 55 || m_tick > 600) {
            m_gauge = 50.0f;
            ChangeState(ENEMY_IDLE);
        }
        break;
    case 0x276A:
        if (m_animDone)
            ChangeState(0x272D);
        break;
    case 0x272D:
        Walk(g_session.ScaleSpeed(1.5f, m_slot, m_isParty));
        if (PollAttackFrame())
            g_session.Swing(m_slot, m_isParty, 1.0f);
        if (m_tick > 22 || !m_inAir)
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f) {
                SpawnEffect(0x3F3);
                g_gameFrame->Message(this, 10, 30, 0, 0);
                ChangeState(ENEMY_CAST);
            }
        }
        break;
    case ENEMY_CAST:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(2.3f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_tick > 22 || !m_inAir) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_IDLE);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleSpider::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get("\xb8\xf3\xbd\xba\xc5\xcd\\battleChar.act"),
                    (CSprRes*)GetResMgr()->Get("\xb8\xf3\xbd\xba\xc5\xcd\\battleChar.spr"),
#else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get("monstr\\battleChar.act"),
                    (CSprRes*)GetResMgr()->Get("monstr\\battleChar.spr"),
#endif
                    3, 0, 1.5f, 0, 0xFFFF0000, 1);
    else
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get("\xb8\xf3\xbd\xba\xc5\xcd\\battleChar.act"),
                    (CSprRes*)GetResMgr()->Get("\xb8\xf3\xbd\xba\xc5\xcd\\battleChar.spr"),
#else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get("monstr\\battleChar.act"),
                    (CSprRes*)GetResMgr()->Get("monstr\\battleChar.spr"),
#endif
                    3, 0, 1.0f, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleSlime (리퀴드제리)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleSlime, "\xb8\xae\xc4\xfb\xb5\xe5\xc1\xa6\xb8\xae")

CBattleSlime::CBattleSlime()
{
}

CBattleSlime::~CBattleSlime()
{
}

void CBattleSlime::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case 0x276B:
        SetAnim(12, 8, 0);
        break;
    case ENEMY_ATTACK:
        SetAnim(16, 8, 0);
        m_inAir = 1;
        m_vel.y = -1.7f;
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleSlime::StateStep(int state)
{
    float reach;
    CBattleEnemy* clone;

    switch (state) {
    case 0x2765:
        ChangeState(ENEMY_APPROACH);
        break;
    case ENEMY_APPROACH:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
        reach = g_session.AttackReach(m_slot, m_isParty);
        if (m_target && Distance2d(m_target->m_pos.x, m_target->m_pos.z) < reach - reach / 5.0f)
            ChangeState(ENEMY_ATTACK);
        if (m_stuckTicks > 55 || m_tick > 600) {
            m_gauge = 50.0f;
            ChangeState(ENEMY_IDLE);
        }
        break;
    case ENEMY_ATTACK:
        Walk(g_session.ScaleSpeed(1.5f, m_slot, m_isParty));
        if (PollAttackFrame())
            g_session.Swing(m_slot, m_isParty, 1.0f);
        if (m_tick > 25)
            ChangeState(ENEMY_STEP_BACK);
        break;
    case 0x276B:
        if (GetWorld()->m_foes.size() >= 6) {
            ChangeState(ENEMY_HIT);
            break;
        }
        m_knockSpeed = m_knockSpeed / 1.3f;
        Walk(m_knockSpeed);
        if (m_animDone && GetWorld()->m_foes.size() < 6) {
            ChangeState(ENEMY_IDLE);
            clone = (CBattleEnemy*)GetWorld()->MakeCloneEnemy(this);
            if (clone) {
                // Compound += / -=: RotP's Processor Pack compiler then loads the left
                // value after sin/cos (no qword temp); SP5 (DVD) and RTM (China) emit the
                // same code for this and for the x = x + ... form.
                clone->m_pos.x += sin(DegToRad(m_rot.y)) * 7.0;
                clone->m_pos.z -= cos(DegToRad(m_rot.y)) * 7.0;
                clone->m_pos.y = clone->m_pos.y - 1.0f;
                clone->m_data->m_hp = m_data->m_hp;
                clone->m_data->m_goldGain = 0;
                clone->m_data->m_expGain = 0;
            }
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleSlime::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get("\xb8\xf3\xbd\xba\xc5\xcd\\battleChar.act"),
                    (CSprRes*)GetResMgr()->Get("\xb8\xf3\xbd\xba\xc5\xcd\\battleChar.spr"),
#else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get("monstr\\battleChar.act"),
                    (CSprRes*)GetResMgr()->Get("monstr\\battleChar.spr"),
#endif
                    4, 0, 1.5f, 0, 0xFFFF0000, 1);
    else
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get("\xb8\xf3\xbd\xba\xc5\xcd\\battleChar.act"),
                    (CSprRes*)GetResMgr()->Get("\xb8\xf3\xbd\xba\xc5\xcd\\battleChar.spr"),
#else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get("monstr\\battleChar.act"),
                    (CSprRes*)GetResMgr()->Get("monstr\\battleChar.spr"),
#endif
                    4, 0, 1.0f, 0, -1, 1);
}

void CBattleSlime::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    case 0x2712:
    case 0x274D:
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
        if (GetWorld()->m_foes.size() < 6 && m_data->m_hp)
            ChangeState(0x276B);
        break;
    default:
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
    }
}

// ---------------------------------------------------------------------
// CBattleBlackCat (검은고양이)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleBlackCat, "\xb0\xcb\xc0\xba\xb0\xed\xbe\xe7\xc0\xcc")

CBattleBlackCat::CBattleBlackCat()
{
}

CBattleBlackCat::~CBattleBlackCat()
{
}

void CBattleBlackCat::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleBlackCat::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 28:
            ChangeState(ENEMY_RUSH1);
            break;
        case 47:
            ChangeState(ENEMY_CAST2);
            break;
        default:
            ChangeState(ENEMY_APPROACH);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_hitKind = 1;
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST2:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleBlackCat::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleTorture1 (고문관1)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleTorture1, "\xb0\xed\xb9\xae\xb0\xfc" "1")

CBattleTorture1::CBattleTorture1()
{
    m_savedGauge = 0;
    m_savedYaw = 0;
}

CBattleTorture1::~CBattleTorture1()
{
}

void CBattleTorture1::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(16, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xc0\xce\xb0\xa3\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb0\xed\xb9\xae\xb0\xfc" "1_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xc0\xce\xb0\xa3\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb0\xed\xb9\xae\xb0\xfc" "1_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\ingnbr\\jutu\\toment1_spsu.act";
        m_sprName = "monstr\\ingnbr\\jutu\\toment1_spsu.spr";
#endif
        SetAnim(0, 4, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleTorture1::StateStep(int state)
{
    CBattleActor* target;

    switch (state) {
    case ENEMY_IDLE:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_gauge >= 20.0f) {
            target = g_session.EnemyCounterTarget(m_slot);
            if (target) {
                m_target = target;
                ChangeState(ENEMY_ATTACK);
                m_gauge = m_gauge - 20.0f;
            }
        }
        break;
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleTorture1::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

void CBattleTorture1::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    case 0x2712:
    case 0x2742:
    case 0x2748:
    case 0x274D:
        m_savedGauge = (int)m_gauge;
        m_savedYaw = (int)m_rot.y;
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
        if (!m_hitImmuneTicks) {
            m_gauge = m_savedGauge + 11;
        }
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
        m_rot.y = m_savedYaw;
        m_knockSpeed = m_knockSpeed / 3.0f;
        m_vel.y = 0.0f;
        m_inAir = 0;
        break;
    case 0x2749:
        // Fallen: swallowed, so the generic fallen reaction never runs
        // Both branches end the same way.
        if (IsOutOfAction()) {
            break;
        }
        break;
    default:
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
    }
}

// ---------------------------------------------------------------------
// CBattleTorture2 (고문관2)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleTorture2, "\xb0\xed\xb9\xae\xb0\xfc" "2")

CBattleTorture2::CBattleTorture2()
{
    m_savedGauge = 0;
    m_savedYaw = 0;
}

CBattleTorture2::~CBattleTorture2()
{
}

void CBattleTorture2::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 4, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(16, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xc0\xce\xb0\xa3\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb0\xed\xb9\xae\xb0\xfc" "2_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xc0\xce\xb0\xa3\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb0\xed\xb9\xae\xb0\xfc" "2_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\ingnbr\\jutu\\toment2_spsu.act";
        m_sprName = "monstr\\ingnbr\\jutu\\toment2_spsu.spr";
#endif
        SetAnim(0, 4, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleTorture2::StateStep(int state)
{
    CBattleActor* target;

    switch (state) {
    case ENEMY_IDLE:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_gauge >= 20.0f) {
            target = g_session.EnemyCounterTarget(m_slot);
            if (target) {
                m_target = target;
                ChangeState(ENEMY_ATTACK);
                m_gauge = m_gauge - 20.0f;
            }
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleTorture2::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

void CBattleTorture2::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    case 0x2712:
    case 0x2742:
    case 0x2748:
    case 0x274D:
        m_savedGauge = (int)m_gauge;
        m_savedYaw = (int)m_rot.y;
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
        if (!m_hitImmuneTicks) {
            m_gauge = m_savedGauge + 11;
        }
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
        m_rot.y = m_savedYaw;
        m_knockSpeed = m_knockSpeed / 3.0f;
        m_vel.y = 0.0f;
        m_inAir = 0;
        break;
    case 0x2749:
        // Fallen: swallowed, so the generic fallen reaction never runs
        // Both branches end the same way.
        if (IsOutOfAction()) {
            break;
        }
        break;
    default:
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
    }
}

// ---------------------------------------------------------------------
// CBattleTorture3 (고문관3)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleTorture3, "\xb0\xed\xb9\xae\xb0\xfc" "3")

CBattleTorture3::CBattleTorture3()
{
    m_savedGauge = 0;
    m_savedYaw = 0;
}

CBattleTorture3::~CBattleTorture3()
{
}

void CBattleTorture3::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 4, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xc0\xce\xb0\xa3\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb0\xed\xb9\xae\xb0\xfc" "3_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xc0\xce\xb0\xa3\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb0\xed\xb9\xae\xb0\xfc" "3_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\ingnbr\\jutu\\toment3_spsu.act";
        m_sprName = "monstr\\ingnbr\\jutu\\toment3_spsu.spr";
#endif
        SetAnim(0, 4, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleTorture3::StateStep(int state)
{
    CBattleActor* target;

    switch (state) {
    case ENEMY_IDLE:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_gauge >= 20.0f) {
            target = g_session.EnemyCounterTarget(m_slot);
            if (target) {
                m_target = target;
                ChangeState(ENEMY_ATTACK);
                m_gauge = m_gauge - 20.0f;
            }
        }
        break;
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_IDLE);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleTorture3::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

void CBattleTorture3::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    case 0x2712:
    case 0x2742:
    case 0x2748:
    case 0x274D:
        m_savedGauge = (int)m_gauge;
        m_savedYaw = (int)m_rot.y;
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
        if (!m_hitImmuneTicks) {
            m_gauge = m_savedGauge + 11;
        }
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
        m_rot.y = m_savedYaw;
        m_knockSpeed = m_knockSpeed / 3.0f;
        m_vel.y = 0.0f;
        m_inAir = 0;
        break;
    case 0x2749:
        // Fallen: swallowed, so the generic fallen reaction never runs
        // Both branches end the same way.
        if (IsOutOfAction()) {
            break;
        }
        break;
    default:
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
    }
}

// ---------------------------------------------------------------------
// CBattleTorture4 (고문관4)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleTorture4, "\xb0\xed\xb9\xae\xb0\xfc" "4")

CBattleTorture4::CBattleTorture4()
{
    m_savedGauge = 0;
    m_savedYaw = 0;
}

CBattleTorture4::~CBattleTorture4()
{
}

void CBattleTorture4::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 4, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(16, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xc0\xce\xb0\xa3\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb0\xed\xb9\xae\xb0\xfc" "4_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xc0\xce\xb0\xa3\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb0\xed\xb9\xae\xb0\xfc" "4_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\ingnbr\\jutu\\toment4_spsu.act";
        m_sprName = "monstr\\ingnbr\\jutu\\toment4_spsu.spr";
#endif
        SetAnim(0, 4, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleTorture4::StateStep(int state)
{
    CBattleActor* target;

    switch (state) {
    case ENEMY_IDLE:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_gauge >= 20.0f) {
            target = g_session.EnemyCounterTarget(m_slot);
            if (target) {
                m_target = target;
                ChangeState(ENEMY_ATTACK);
                m_gauge = m_gauge - 20.0f;
            }
        }
        break;
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleTorture4::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

void CBattleTorture4::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    case 0x2712:
    case 0x2742:
    case 0x2748:
    case 0x274D:
        m_savedGauge = (int)m_gauge;
        m_savedYaw = (int)m_rot.y;
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
        if (!m_hitImmuneTicks) {
            m_gauge = m_savedGauge + 11;
        }
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
        m_rot.y = m_savedYaw;
        m_knockSpeed = m_knockSpeed / 3.0f;
        m_vel.y = 0.0f;
        m_inAir = 0;
        break;
    case 0x2749:
        // Fallen: swallowed, so the generic fallen reaction never runs
        // Both branches end the same way.
        if (IsOutOfAction()) {
            break;
        }
        break;
    default:
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
    }
}

// ---------------------------------------------------------------------
// CBattleGuru (구루)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleGuru, "\xb1\xb8\xb7\xe7")

CBattleGuru::CBattleGuru()
{
}

CBattleGuru::~CBattleGuru()
{
}

void CBattleGuru::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb1\xb8\xb7\xe7_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb1\xb8\xb7\xe7_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\guru_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\guru_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleGuru::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleGuru::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleGrandFathter (그랜파)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleGrandFathter, "\xb1\xd7\xb7\xa3\xc6\xc4")

CBattleGrandFathter::CBattleGrandFathter()
{
}

CBattleGrandFathter::~CBattleGrandFathter()
{
}

void CBattleGrandFathter::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xc0\xce\xb0\xa3\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb1\xd7\xb7\xa3\xc6\xc4_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xc0\xce\xb0\xa3\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb1\xd7\xb7\xa3\xc6\xc4_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\ingnbr\\jutu\\grenfa_spsu.act";
        m_sprName = "monstr\\ingnbr\\jutu\\grenfa_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case ENEMY_CAST2:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xc0\xce\xb0\xa3\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb1\xd7\xb7\xa3\xc6\xc4_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xc0\xce\xb0\xa3\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb1\xd7\xb7\xa3\xc6\xc4_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\ingnbr\\jutu\\grenfa_spsu.act";
        m_sprName = "monstr\\ingnbr\\jutu\\grenfa_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleGrandFathter::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_MAGIC:
        if (m_tick <= 1) {
            SpawnEffect(0x102);
            g_gameFrame->Message(this, 10, 50, 0, 0);
        }
        ChangeState(ENEMY_CAST2);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_hitKind = 2;
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST2:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_STEP_BACK);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleGrandFathter::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleBurningVampire (버닝뱀프)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleBurningVampire, "\xb9\xf6\xb4\xd7\xb9\xec\xc7\xc1")

CBattleBurningVampire::CBattleBurningVampire()
{
}

CBattleBurningVampire::~CBattleBurningVampire()
{
}

void CBattleBurningVampire::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb9\xf6\xb4\xd7\xb9\xec\xc7\xc1_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb9\xf6\xb4\xd7\xb9\xec\xc7\xc1_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\burnvamp_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\burnvamp_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleBurningVampire::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleBurningVampire::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, m_apCaptionZoom * 1.5, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleBurningSword (버닝소드)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleBurningSword, "\xb9\xf6\xb4\xd7\xbc\xd2\xb5\xe5")

CBattleBurningSword::CBattleBurningSword()
{
}

CBattleBurningSword::~CBattleBurningSword()
{
}

void CBattleBurningSword::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleFlyingEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleBurningSword::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleBurningSword::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    float scale = 1.0f; // set but never used

    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleSnowQueen (스노우퀸)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleSnowQueen, "\xbd\xba\xb3\xeb\xbf\xec\xc4\xfd")

CBattleSnowQueen::CBattleSnowQueen()
{
}

CBattleSnowQueen::~CBattleSnowQueen()
{
}

void CBattleSnowQueen::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbd\xba\xb3\xeb\xbf\xec\xc4\xfd_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbd\xba\xb3\xeb\xbf\xec\xc4\xfd_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\snowquen_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\snowquen_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleSnowQueen::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        ChangeState(ENEMY_CAST);
        break;
    case ENEMY_CAST:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_IDLE);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleSnowQueen::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleKelberosKnight (켈베로스나이트)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleKelberosKnight, "\xc4\xcc\xba\xa3\xb7\xce\xbd\xba\xb3\xaa\xc0\xcc\xc6\xae")

CBattleKelberosKnight::CBattleKelberosKnight()
{
}

CBattleKelberosKnight::~CBattleKelberosKnight()
{
}

void CBattleKelberosKnight::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc4\xcc\xba\xa3\xb7\xce\xbd\xba\xb3\xaa\xc0\xcc\xc6\xae_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc4\xcc\xba\xa3\xb7\xce\xbd\xba\xb3\xaa\xc0\xcc\xc6\xae_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\kelbelosknight_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\kelbelosknight_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleKelberosKnight::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleKelberosKnight::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattlePrincessAirin (프린세스아이린)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattlePrincessAirin, "\xc7\xc1\xb8\xb0\xbc\xbc\xbd\xba\xbe\xc6\xc0\xcc\xb8\xb0")

CBattlePrincessAirin::CBattlePrincessAirin()
{
}

CBattlePrincessAirin::~CBattlePrincessAirin()
{
}

void CBattlePrincessAirin::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc7\xc1\xb8\xb0\xbc\xbc\xbd\xba\xbe\xc6\xc0\xcc\xb8\xb0_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc7\xc1\xb8\xb0\xbc\xbc\xbd\xba\xbe\xc6\xc0\xcc\xb8\xb0_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\prinsess__irin_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\prinsess__irin_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattlePrincessAirin::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattlePrincessAirin::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.3f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattlePowerStone (파워스톤)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattlePowerStone, "\xc6\xc4\xbf\xf6\xbd\xba\xc5\xe6")

CBattlePowerStone::CBattlePowerStone()
{
}

CBattlePowerStone::~CBattlePowerStone()
{
}

void CBattlePowerStone::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleFlyingEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattlePowerStone::StateStep(int state)
{
    switch (state) {
    case ENEMY_ATTACK:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
        if (PollAttackFrame())
            g_session.Swing(m_slot, m_isParty, 1.0f);
        if (m_animDone)
            ChangeState(ENEMY_STEP_BACK);
        break;
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattlePowerStone::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleGirtiGear (길티기어)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleGirtiGear, "\xb1\xe6\xc6\xbc\xb1\xe2\xbe\xee")

CBattleGirtiGear::CBattleGirtiGear()
{
}

CBattleGirtiGear::~CBattleGirtiGear()
{
}

void CBattleGirtiGear::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb1\xe6\xc6\xbc\xb1\xe2\xbe\xee_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb1\xe6\xc6\xbc\xb1\xe2\xbe\xee_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\giltgear_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\giltgear_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleGirtiGear::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 60:
            ChangeState(ENEMY_CAST);
            break;
        default:
            ChangeState(ENEMY_RUSH2);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_STEP_BACK);
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.3f, m_slot, m_isParty));
        }
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleGirtiGear::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleWraith (레이스)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleWraith, "\xb7\xb9\xc0\xcc\xbd\xba")

CBattleWraith::CBattleWraith()
{
}

CBattleWraith::~CBattleWraith()
{
}

void CBattleWraith::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleWraith::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 5:
            ChangeState(ENEMY_RUSH1);
            break;
        case 39:
            ChangeState(ENEMY_CAST2);
            break;
        case 47:
            ChangeState(ENEMY_CAST2);
            break;
        default:
            ChangeState(ENEMY_APPROACH);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleWraith::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleFireBat (불박쥐)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleFireBat, "\xba\xd2\xb9\xda\xc1\xe3")

CBattleFireBat::CBattleFireBat()
{
}

CBattleFireBat::~CBattleFireBat()
{
}

void CBattleFireBat::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleFlyingEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleFireBat::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_STEP_BACK);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleFireBat::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y + 40, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y + 40, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleSeaSu (세스)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleSeaSu, "\xbc\xbc\xbd\xba")

CBattleSeaSu::CBattleSeaSu()
{
}

CBattleSeaSu::~CBattleSeaSu()
{
}

void CBattleSeaSu::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbc\xbc\xbd\xba_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbc\xbc\xbd\xba_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\sess_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\sess_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleSeaSu::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleSeaSu::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleSnowMan (스노우맨)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleSnowMan, "\xbd\xba\xb3\xeb\xbf\xec\xb8\xc7")

CBattleSnowMan::CBattleSnowMan()
{
}

CBattleSnowMan::~CBattleSnowMan()
{
}

void CBattleSnowMan::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbd\xba\xb3\xeb\xbf\xec\xb8\xc7_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbd\xba\xb3\xeb\xbf\xec\xb8\xc7_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\snow_man_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\snow_man_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleSnowMan::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.3f, m_slot, m_isParty));
        }
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleSnowMan::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleAmoeba (아메바)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleAmoeba, "\xbe\xc6\xb8\xde\xb9\xd9")

CBattleAmoeba::CBattleAmoeba()
{
}

CBattleAmoeba::~CBattleAmoeba()
{
}

void CBattleAmoeba::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleAmoeba::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleAmoeba::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleSilpe (실프)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleSilpe, "\xbd\xc7\xc7\xc1")

CBattleSilpe::CBattleSilpe()
{
}

CBattleSilpe::~CBattleSilpe()
{
}

void CBattleSilpe::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    default:
        CBattleFlyingEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleSilpe::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        ChangeState(ENEMY_CAST);
        break;
    case ENEMY_MAGIC:
        if (m_tick <= 1) {
            SpawnEffect(0x102);
            g_gameFrame->Message(this, 10, 50, 0, 0);
        }
        ChangeState(ENEMY_CAST);
        break;
    case ENEMY_CAST:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_IDLE);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleSilpe::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleIceGolem (아이스고렘)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleIceGolem, "\xbe\xc6\xc0\xcc\xbd\xba\xb0\xed\xb7\xbd")

CBattleIceGolem::CBattleIceGolem()
{
}

CBattleIceGolem::~CBattleIceGolem()
{
}

void CBattleIceGolem::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbe\xc6\xc0\xcc\xbd\xba\xb0\xed\xb7\xbd_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbe\xc6\xc0\xcc\xbd\xba\xb0\xed\xb7\xbd_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\iceiceglem_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\iceiceglem_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleIceGolem::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_tick < 30) {
                m_hitKind = 1;
            } else {
                m_hitKind = 2;
            }
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleIceGolem::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleAjer (아져)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleAjer, "\xbe\xc6\xc1\xae")

CBattleAjer::CBattleAjer()
{
}

CBattleAjer::~CBattleAjer()
{
}

void CBattleAjer::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbe\xc6\xc1\xae_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbe\xc6\xc1\xae_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\azer_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\azer_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleFlyingEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleAjer::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_CAST);
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_IDLE);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleAjer::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleEarthElementel (어스엘레멘탈)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleEarthElementel, "\xbe\xee\xbd\xba\xbf\xa4\xb7\xb9\xb8\xe0\xc5\xbb")

CBattleEarthElementel::CBattleEarthElementel()
{
    m_savedGauge = 0;
    m_savedYaw = 0;
}

CBattleEarthElementel::~CBattleEarthElementel()
{
}

void CBattleEarthElementel::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 4, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
    case ENEMY_CAST2:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbe\xee\xbd\xba\xbf\xa4\xb7\xb9\xb8\xe0\xc5\xbb_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbe\xee\xbd\xba\xbf\xa4\xb7\xb9\xb8\xe0\xc5\xbb_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\earthelement_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\earthelement_spsu.spr";
#endif
        SetAnim(0, 4, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleEarthElementel::StateStep(int state)
{
    CBattleActor* target;

    switch (state) {
    case ENEMY_IDLE:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_gauge >= 20.0f) {
            target = g_session.EnemyCounterTarget(m_slot);
            if (target) {
                m_target = target;
                ChangeState(ENEMY_ATTACK);
                m_gauge = m_gauge - 20.0f;
            }
        }
        break;
    case ENEMY_SKILL:
        ChangeState(ENEMY_CAST);
        break;
    case ENEMY_MAGIC:
        if (m_tick <= 1) {
            SpawnEffect(0xD2);
            g_gameFrame->Message(this, 10, 50, 0, 0);
        }
        ChangeState(ENEMY_CAST2);
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_CAST2:
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleEarthElementel::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

void CBattleEarthElementel::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    case 0x2712:
    case 0x2742:
    case 0x2748:
    case 0x274D:
        m_savedGauge = (int)m_gauge;
        m_savedYaw = (int)m_rot.y;
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
        if (!m_hitImmuneTicks) {
            m_gauge = m_savedGauge + 11;
        }
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
        m_rot.y = m_savedYaw;
        m_knockSpeed = m_knockSpeed / 3.0f;
        m_vel.y = 0.0f;
        m_inAir = 0;
        break;
    case 0x2749:
        if (IsOutOfAction()) {
            break;
        }
        break;
    default:
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
    }
}

// ---------------------------------------------------------------------
// CBattleAlienGilan (에어리언길란)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleAlienGilan, "\xbf\xa1\xbe\xee\xb8\xae\xbe\xf0\xb1\xe6\xb6\xf5")

CBattleAlienGilan::CBattleAlienGilan()
{
}

CBattleAlienGilan::~CBattleAlienGilan()
{
}

void CBattleAlienGilan::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbf\xa1\xbe\xee\xb8\xae\xbe\xf0\xb1\xe6\xb6\xf5_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbf\xa1\xbe\xee\xb8\xae\xbe\xf0\xb1\xe6\xb6\xf5_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\alien_girran_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\alien_girran_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case ENEMY_CAST2:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbf\xa1\xbe\xee\xb8\xae\xbe\xf0\xb1\xe6\xb6\xf5_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbf\xa1\xbe\xee\xb8\xae\xbe\xf0\xb1\xe6\xb6\xf5_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\alien_girran_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\alien_girran_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleAlienGilan::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 26:
            ChangeState(ENEMY_RUSH1);
            break;
        case 81:
            ChangeState(ENEMY_CAST2);
            break;
        default:
            ChangeState(ENEMY_APPROACH);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleAlienGilan::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleUndinea (운디네)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleUndinea, "\xbf\xee\xb5\xf0\xb3\xd7")

CBattleUndinea::CBattleUndinea()
{
}

CBattleUndinea::~CBattleUndinea()
{
}

void CBattleUndinea::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleUndinea::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 89:
            ChangeState(ENEMY_CAST);
            break;
        case 13:
            ChangeState(ENEMY_RUSH2);
            break;
        case 40:
            ChangeState(ENEMY_RUSH3);
            break;
        default:
            ChangeState(ENEMY_APPROACH);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH3:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST3);
        }
        break;
    case ENEMY_CAST3:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleUndinea::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleWiloWesper (윌오브위스퍼)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleWiloWesper, "\xc0\xaa\xbf\xc0\xba\xea\xc0\xa7\xbd\xba\xc6\xdb")

CBattleWiloWesper::CBattleWiloWesper()
{
}

CBattleWiloWesper::~CBattleWiloWesper()
{
}

void CBattleWiloWesper::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleFlyingEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleWiloWesper::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_CAST);
        break;
    case ENEMY_MAGIC:
        if (m_tick <= 1) {
            SpawnEffect(0x102);
            g_gameFrame->Message(this, 10, 50, 0, 0);
        }
        ChangeState(ENEMY_CAST2);
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_STEP_BACK);
        break;
    case ENEMY_CAST2:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleWiloWesper::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y + 40, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y + 40, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleEvilLode (이블로드)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleEvilLode, "\xc0\xcc\xba\xed\xb7\xce\xb5\xe5")

CBattleEvilLode::CBattleEvilLode()
{
}

CBattleEvilLode::~CBattleEvilLode()
{
}

void CBattleEvilLode::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc0\xcc\xba\xed\xb7\xce\xb5\xe5_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc0\xcc\xba\xed\xb7\xce\xb5\xe5_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\evillord_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\evillord_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc0\xcc\xba\xed\xb7\xce\xb5\xe5_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc0\xcc\xba\xed\xb7\xce\xb5\xe5_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\evillord_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\evillord_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleEvilLode::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 25:
            ChangeState(ENEMY_RUSH1);
            break;
        case 27:
            ChangeState(ENEMY_RUSH2);
            break;
        default:
            ChangeState(ENEMY_APPROACH);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleEvilLode::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y + 10, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, m_apCaptionZoom * 1.5, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y + 10, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleRich (리치)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleRich, "\xb8\xae\xc4\xa1")

CBattleRich::CBattleRich()
{
}

CBattleRich::~CBattleRich()
{
}

void CBattleRich::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    default:
        CBattleFlyingEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleRich::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 5:
            ChangeState(ENEMY_RUSH1);
            break;
        case 39:
            ChangeState(ENEMY_CAST2);
            break;
        default:
            ChangeState(ENEMY_APPROACH);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_IDLE);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleRich::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleBoundUnManBe (바운드우먼비)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleBoundUnManBe, "\xb9\xd9\xbf\xee\xb5\xe5\xbf\xec\xb8\xd5\xba\xf1")

CBattleBoundUnManBe::CBattleBoundUnManBe()
{
}

CBattleBoundUnManBe::~CBattleBoundUnManBe()
{
}

void CBattleBoundUnManBe::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 0);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb9\xd9\xbf\xee\xb5\xe5\xbf\xec\xb8\xd5\xba\xf1_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb9\xd9\xbf\xee\xb5\xe5\xbf\xec\xb8\xd5\xba\xf1_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\boundwomanbi_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\boundwomanbi_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 0);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    default:
        CBattleFlyingEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleBoundUnManBe::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 4:
            ChangeState(ENEMY_RUSH1);
            break;
        case 37:
            ChangeState(ENEMY_RUSH2);
            break;
        default:
            ChangeState(ENEMY_APPROACH);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleBoundUnManBe::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleSaintSpirit (세인트스피릿츠)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleSaintSpirit, "\xbc\xbc\xc0\xce\xc6\xae\xbd\xba\xc7\xc7\xb8\xb4\xc3\xf7")

CBattleSaintSpirit::CBattleSaintSpirit()
{
}

CBattleSaintSpirit::~CBattleSaintSpirit()
{
}

void CBattleSaintSpirit::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbc\xbc\xc0\xce\xc6\xae\xbd\xba\xc7\xc7\xb8\xb4\xc3\xf7_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbc\xbc\xc0\xce\xc6\xae\xbd\xba\xc7\xc7\xb8\xb4\xc3\xf7_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\saint__spirits_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\saint__spirits_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case ENEMY_CAST2:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbc\xbc\xc0\xce\xc6\xae\xbd\xba\xc7\xc7\xb8\xb4\xc3\xf7_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbc\xbc\xc0\xce\xc6\xae\xbd\xba\xc7\xc7\xb8\xb4\xc3\xf7_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\saint__spirits_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\saint__spirits_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleSaintSpirit::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        switch (m_skillId) {
        case 39:
            ChangeState(ENEMY_CAST);
            break;
        case 48:
            ChangeState(ENEMY_CAST2);
            break;
        default:
            ChangeState(ENEMY_APPROACH);
        }
        break;
    case ENEMY_CAST:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST2:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleSaintSpirit::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleSaintSpiritSkeleton (세인트스피릿츠해골)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleSaintSpiritSkeleton, "\xbc\xbc\xc0\xce\xc6\xae\xbd\xba\xc7\xc7\xb8\xb4\xc3\xf7\xc7\xd8\xb0\xf1")

CBattleSaintSpiritSkeleton::CBattleSaintSpiritSkeleton()
{
}

CBattleSaintSpiritSkeleton::~CBattleSaintSpiritSkeleton()
{
}

void CBattleSaintSpiritSkeleton::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        SetAnim(0, 6, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        SetAnim(4, 6, 2);
        break;
    case ENEMY_ATTACK:
        SetAnim(8, 6, 0);
        break;
    case ENEMY_HIT:
        SetAnim(12, 6, 0);
        break;
    default:
        CBattleFlyingEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleSaintSpiritSkeleton::StateStep(int state)
{
    switch (state) {
    default:
        return CBattleEnemy::StateStep(state);
    }
}

void CBattleSaintSpiritSkeleton::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleEprite (이프리트)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleEprite, "\xc0\xcc\xc7\xc1\xb8\xae\xc6\xae")

CBattleEprite::CBattleEprite()
{
}

CBattleEprite::~CBattleEprite()
{
}

void CBattleEprite::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc0\xcc\xc7\xc1\xb8\xae\xc6\xae_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc0\xcc\xc7\xc1\xb8\xae\xc6\xae_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\effreete_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\effreete_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleEprite::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 11:
            ChangeState(ENEMY_RUSH1);
            break;
        case 82:
            ChangeState(ENEMY_RUSH2);
            break;
        default:
            ChangeState(ENEMY_APPROACH);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(2.1f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(2.1f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_STEP_BACK);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleEprite::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y + 20, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y + 20, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleInqubus (인큐버스)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleInqubus, "\xc0\xce\xc5\xa5\xb9\xf6\xbd\xba")

CBattleInqubus::CBattleInqubus()
{
}

CBattleInqubus::~CBattleInqubus()
{
}

void CBattleInqubus::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc0\xce\xc5\xa5\xb9\xf6\xbd\xba_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc0\xce\xc5\xa5\xb9\xf6\xbd\xba_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\inkubess_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\inkubess_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleFlyingEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleInqubus::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 40:
            ChangeState(ENEMY_RUSH1);
            break;
        case 83:
            ChangeState(ENEMY_RUSH2);
            break;
        default:
            ChangeState(ENEMY_APPROACH);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleInqubus::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y + 20, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y + 20, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleElectnikArmor (일렉트릭아머)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleElectnikArmor, "\xc0\xcf\xb7\xba\xc6\xae\xb8\xaf\xbe\xc6\xb8\xd3")

CBattleElectnikArmor::CBattleElectnikArmor()
{
}

CBattleElectnikArmor::~CBattleElectnikArmor()
{
}

void CBattleElectnikArmor::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc0\xcf\xb7\xba\xc6\xae\xb8\xaf\xbe\xc6\xb8\xd3_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc0\xcf\xb7\xba\xc6\xae\xb8\xaf\xbe\xc6\xb8\xd3_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\electriarmor_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\electriarmor_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleElectnikArmor::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 59:
            ChangeState(ENEMY_CAST);
            break;
        case 16:
            ChangeState(ENEMY_RUSH2);
            break;
        default:
            ChangeState(ENEMY_RUSH2);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(2.8f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        if (m_tick > 300)
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_hitKind = 2;
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleElectnikArmor::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleTornado (토네이도)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleTornado, "\xc5\xe4\xb3\xd7\xc0\xcc\xb5\xb5")

CBattleTornado::CBattleTornado()
{
}

CBattleTornado::~CBattleTornado()
{
}

void CBattleTornado::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleTornado::StateStep(int state)
{
    if (!(m_tick % 30))
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xc5\xe4\xb3\xd7\xc0\xcc\xb5\xb5.wav");
#else
        PlayWave("tornaido.wav");
#endif
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 67:
            ChangeState(ENEMY_RUSH1);
            break;
        case 16:
            ChangeState(ENEMY_RUSH2);
            break;
        default:
            ChangeState(ENEMY_RUSH2);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(2.8f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.5f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(2.1f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(1.5f, m_slot, m_isParty));
        }
        if (PollAttackFrame()) {
            m_hitKind = 2;
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleTornado::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleCrayGolem (크레이고렘)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleCrayGolem, "\xc5\xa9\xb7\xb9\xc0\xcc\xb0\xed\xb7\xbd")

CBattleCrayGolem::CBattleCrayGolem()
{
}

CBattleCrayGolem::~CBattleCrayGolem()
{
}

void CBattleCrayGolem::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleCrayGolem::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleCrayGolem::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleTwist (트위스트)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleTwist, "\xc6\xae\xc0\xa7\xbd\xba\xc6\xae")

CBattleTwist::CBattleTwist()
{
}

CBattleTwist::~CBattleTwist()
{
}

void CBattleTwist::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleTwist::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.2f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleTwist::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattlePainLoid (페인로이드)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattlePainLoid, "\xc6\xe4\xc0\xce\xb7\xce\xc0\xcc\xb5\xe5")

CBattlePainLoid::CBattlePainLoid()
{
}

CBattlePainLoid::~CBattlePainLoid()
{
}

void CBattlePainLoid::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc6\xe4\xc0\xce\xb7\xce\xc0\xcc\xb5\xe5_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc6\xe4\xc0\xce\xb7\xce\xc0\xcc\xb5\xe5_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\pain_roide_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\pain_roide_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case ENEMY_CAST2:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc6\xe4\xc0\xce\xb7\xce\xc0\xcc\xb5\xe5_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc6\xe4\xc0\xce\xb7\xce\xc0\xcc\xb5\xe5_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\pain_roide_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\pain_roide_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case ENEMY_CAST3:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc6\xe4\xc0\xce\xb7\xce\xc0\xcc\xb5\xe5_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc6\xe4\xc0\xce\xb7\xce\xc0\xcc\xb5\xe5_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\pain_roide_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\pain_roide_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattlePainLoid::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 8:
            ChangeState(ENEMY_RUSH1);
            break;
        case 84:
            ChangeState(ENEMY_CAST2);
            break;
        case 47:
            ChangeState(ENEMY_CAST3);
            break;
        default:
            ChangeState(ENEMY_CAST3);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        // BUG-BATTLE-011: PainLoid skill 8 ignores PollAttackFrame() and never fires the skill.
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_STEP_BACK);
        break;
    case ENEMY_CAST3:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattlePainLoid::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattlePainOfGlory (페인오브글로리)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattlePainOfGlory, "\xc6\xe4\xc0\xce\xbf\xc0\xba\xea\xb1\xdb\xb7\xce\xb8\xae")

CBattlePainOfGlory::CBattlePainOfGlory()
{
}

CBattlePainOfGlory::~CBattlePainOfGlory()
{
}

void CBattlePainOfGlory::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 6, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 6, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 6, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 6, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 1, 0);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 1, 0);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 1, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattlePainOfGlory::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        switch (m_skillId) {
        case 41:
            ChangeState(ENEMY_CAST);
            break;
        case 42:
            ChangeState(ENEMY_CAST2);
            break;
        case 43:
            ChangeState(ENEMY_CAST3);
            break;
        default:
            ChangeState(ENEMY_CAST3);
        }
        break;
    case ENEMY_CAST:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST2:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST3:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattlePainOfGlory::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleFailSoft (페일소프트)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleFailSoft, "\xc6\xe4\xc0\xcf\xbc\xd2\xc7\xc1\xc6\xae")

CBattleFailSoft::CBattleFailSoft()
{
}

CBattleFailSoft::~CBattleFailSoft()
{
}

void CBattleFailSoft::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc6\xe4\xc0\xcf\xbc\xd2\xc7\xc1\xc6\xae_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc6\xe4\xc0\xcf\xbc\xd2\xc7\xc1\xc6\xae_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\fail__soft_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\fail__soft_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleFailSoft::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleFailSoft::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattlePhantom (펜텀)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattlePhantom, "\xc6\xe6\xc5\xd2")

CBattlePhantom::CBattlePhantom()
{
}

CBattlePhantom::~CBattlePhantom()
{
}

void CBattlePhantom::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc6\xe6\xc5\xd2_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc6\xe6\xc5\xd2_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\pntm_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\pntm_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc6\xe6\xc5\xd2_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc6\xe6\xc5\xd2_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\pntm_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\pntm_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case ENEMY_RUSH3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST3:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc6\xe6\xc5\xd2_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc6\xe6\xc5\xd2_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\pntm_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\pntm_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleFlyingEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattlePhantom::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 3:
            ChangeState(ENEMY_RUSH1);
            break;
        case 7:
            ChangeState(ENEMY_RUSH2);
            break;
        case 71:
            ChangeState(ENEMY_RUSH3);
            break;
        default:
            ChangeState(ENEMY_RUSH3);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH3:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST3);
        }
        break;
    case ENEMY_CAST3:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattlePhantom::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleFrameJead (프레임제이드)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleFrameJead, "\xc7\xc1\xb7\xb9\xc0\xd3\xc1\xa6\xc0\xcc\xb5\xe5")

CBattleFrameJead::CBattleFrameJead()
{
}

CBattleFrameJead::~CBattleFrameJead()
{
}

void CBattleFrameJead::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleFlyingEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleFrameJead::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleFrameJead::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattlePoisonAmoeba (포이즌아메바)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattlePoisonAmoeba, "\xc6\xf7\xc0\xcc\xc1\xf0\xbe\xc6\xb8\xde\xb9\xd9")

CBattlePoisonAmoeba::CBattlePoisonAmoeba()
{
}

CBattlePoisonAmoeba::~CBattlePoisonAmoeba()
{
}

void CBattlePoisonAmoeba::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattlePoisonAmoeba::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(1, 30, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattlePoisonAmoeba::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleHaveyLady (하비레이디)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleHaveyLady, "\xc7\xcf\xba\xf1\xb7\xb9\xc0\xcc\xb5\xf0")

CBattleHaveyLady::CBattleHaveyLady()
{
}

CBattleHaveyLady::~CBattleHaveyLady()
{
}

void CBattleHaveyLady::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        SetAnim(0, 8, 2);
        break;
    case ENEMY_ATTACK:
        SetAnim(4, 8, 0);
        break;
    case ENEMY_HIT:
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleFlyingEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleHaveyLady::StateStep(int state)
{
    switch (state) {
    default:
        return CBattleEnemy::StateStep(state);
    }
}

void CBattleHaveyLady::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleHulke (헐크)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleHulke, "\xc7\xe6\xc5\xa9")

CBattleHulke::CBattleHulke()
{
}

CBattleHulke::~CBattleHulke()
{
}

void CBattleHulke::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc7\xe6\xc5\xa9_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc7\xe6\xc5\xa9_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\hulk_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\hulk_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleHulke::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        ChangeState(ENEMY_CAST);
        break;
    case ENEMY_CAST:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleHulke::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleHolyLight (홀리라이트)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleHolyLight, "\xc8\xa6\xb8\xae\xb6\xf3\xc0\xcc\xc6\xae")

CBattleHolyLight::CBattleHolyLight()
{
}

CBattleHolyLight::~CBattleHolyLight()
{
}

void CBattleHolyLight::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleHolyLight::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        switch (m_skillId) {
        case 54:
            ChangeState(ENEMY_CAST);
            break;
        case 62:
            ChangeState(ENEMY_CAST2);
            break;
        default:
            ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_STEP_BACK);
        break;
    case ENEMY_CAST2:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleHolyLight::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

void CBattleHolyLight::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    default:
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
    }
}

// ---------------------------------------------------------------------
// CBattleGagaMu (가가무)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleGagaMu, "\xb0\xa1\xb0\xa1\xb9\xab")

CBattleGagaMu::CBattleGagaMu()
{
}

CBattleGagaMu::~CBattleGagaMu()
{
}

void CBattleGagaMu::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        SetAnim(12, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleGagaMu::StateStep(int state)
{
    switch (state) {
    default:
        return CBattleEnemy::StateStep(state);
    }
}

void CBattleGagaMu::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleSnail (에디스네일)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleSnail, "\xbf\xa1\xb5\xf0\xbd\xba\xb3\xd7\xc0\xcf")

CBattleSnail::CBattleSnail()
{
}

CBattleSnail::~CBattleSnail()
{
}

void CBattleSnail::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleSnail::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleSnail::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleScalGi (인면조)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleScalGi, "\xc0\xce\xb8\xe9\xc1\xb6")

CBattleScalGi::CBattleScalGi()
{
}

CBattleScalGi::~CBattleScalGi()
{
}

void CBattleScalGi::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleFlyingEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleScalGi::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(1.5f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone && m_tick > 60)
            ChangeState(ENEMY_GONE);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleScalGi::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleZerging (저글러)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleZerging, "\xc0\xfa\xb1\xdb\xb7\xaf")

CBattleZerging::CBattleZerging()
{
}

CBattleZerging::~CBattleZerging()
{
}

void CBattleZerging::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        SetAnim(12, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleZerging::StateStep(int state)
{
    switch (state) {
    default:
        return CBattleEnemy::StateStep(state);
    }
}

void CBattleZerging::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleScorpion (레드스콜피온)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleScorpion, "\xb7\xb9\xb5\xe5\xbd\xba\xc4\xdd\xc7\xc7\xbf\xc2")

CBattleScorpion::CBattleScorpion()
{
}

CBattleScorpion::~CBattleScorpion()
{
}

void CBattleScorpion::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleScorpion::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 4:
            ChangeState(ENEMY_RUSH1);
            break;
        case 36:
            ChangeState(ENEMY_RUSH2);
            break;
        default:
            ChangeState(ENEMY_RUSH2);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleScorpion::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleCobra (코브라)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleCobra, "\xc4\xda\xba\xea\xb6\xf3")

CBattleCobra::CBattleCobra()
{
}

CBattleCobra::~CBattleCobra()
{
}

void CBattleCobra::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleCobra::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 3:
            ChangeState(ENEMY_RUSH1);
            break;
        case 35:
            ChangeState(ENEMY_RUSH2);
            break;
        default:
            ChangeState(ENEMY_RUSH2);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleCobra::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleNinJa (닌자)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleNinJa, "\xb4\xd1\xc0\xda")

CBattleNinJa::CBattleNinJa()
{
}

CBattleNinJa::~CBattleNinJa()
{
}

void CBattleNinJa::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 16, 0);
        break;
    case ENEMY_RUSH3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST4:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST5:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleNinJa::StateStep(int state)
{
    switch (state) {
    case ENEMY_APPROACH:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 40.0f)
                ChangeState(ENEMY_ATTACK);
            // BUG-BATTLE-010: NinJa melee approach lacks the stuck/timeout give-up test.
            if (m_stuckTicks > 55 || m_tick > 600) {
                m_gauge = 50.0f;
                ChangeState(ENEMY_IDLE);
            }
        }
        break;
    case ENEMY_ATTACK:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
        if (PollAttackFrame())
            g_session.Swing(m_slot, m_isParty, 1.0f);
        if (m_animDone)
            ChangeState(ENEMY_STEP_BACK);
        break;
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 69:
            ChangeState(ENEMY_CAST);
            break;
        case 76:
            ChangeState(ENEMY_RUSH2);
            break;
        case 23:
            ChangeState(ENEMY_RUSH3);
            break;
        default:
            ChangeState(ENEMY_RUSH2);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_STEP_BACK);
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(1.0f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH3:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 40.0f)
                ChangeState(ENEMY_CAST3);
        }
        break;
    case ENEMY_CAST3:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.4f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_CAST4);
        break;
    case ENEMY_CAST4:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.4f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_CAST5);
        break;
    case ENEMY_CAST5:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.4f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleNinJa::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleMirra (미이라)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleMirra, "\xb9\xcc\xc0\xcc\xb6\xf3")

CBattleMirra::CBattleMirra()
{
}

CBattleMirra::~CBattleMirra()
{
}

void CBattleMirra::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleMirra::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 8:
            ChangeState(ENEMY_RUSH1);
            break;
        case 42:
            ChangeState(ENEMY_RUSH2);
            break;
        default:
            ChangeState(ENEMY_RUSH2);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleMirra::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleDoll (인형)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleDoll, "\xc0\xce\xc7\xfc")

CBattleDoll::CBattleDoll()
{
}

CBattleDoll::~CBattleDoll()
{
}

void CBattleDoll::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleFlyingEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleDoll::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        ChangeState(ENEMY_CAST);
        break;
    case ENEMY_CAST:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleDoll::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleVegetableMan (식물인간)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleVegetableMan, "\xbd\xc4\xb9\xb0\xc0\xce\xb0\xa3")

CBattleVegetableMan::CBattleVegetableMan()
{
}

CBattleVegetableMan::~CBattleVegetableMan()
{
}

void CBattleVegetableMan::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleVegetableMan::StateStep(int state)
{
    switch (state) {
    // BUG-BATTLE-012: VegetableMan's skill order goes straight to idle instead of ENEMY_RUSH1.
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleVegetableMan::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleKsru (크스루)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleKsru, "\xc5\xa9\xbd\xba\xb7\xe7")

CBattleKsru::CBattleKsru()
{
}

CBattleKsru::~CBattleKsru()
{
}

void CBattleKsru::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleFlyingEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleKsru::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 27:
            ChangeState(ENEMY_RUSH1);
            break;
        case 43:
            ChangeState(ENEMY_CAST2);
            break;
        default:
            ChangeState(ENEMY_RUSH1);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(1.2f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleKsru::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleSkeleton (스켈레톤)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleSkeleton, "\xbd\xba\xc4\xcc\xb7\xb9\xc5\xe6")

CBattleSkeleton::CBattleSkeleton()
{
}

CBattleSkeleton::~CBattleSkeleton()
{
}

void CBattleSkeleton::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        SetAnim(12, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleSkeleton::StateStep(int state)
{
    switch (state) {
    default:
        return CBattleEnemy::StateStep(state);
    }
}

void CBattleSkeleton::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleWaterleaper (워터리퍼)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleWaterleaper, "\xbf\xf6\xc5\xcd\xb8\xae\xc6\xdb")

CBattleWaterleaper::CBattleWaterleaper()
{
}

CBattleWaterleaper::~CBattleWaterleaper()
{
}

void CBattleWaterleaper::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        SetAnim(8, 8, 2);
        break;
    case ENEMY_ATTACK:
        SetAnim(12, 8, 0);
        break;
    case ENEMY_HIT:
        SetAnim(4, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    default:
        CBattleFlyingEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleWaterleaper::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleWaterleaper::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleSkelSage (스켈세이지)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleSkelSage, "\xbd\xba\xc4\xcc\xbc\xbc\xc0\xcc\xc1\xf6")

CBattleSkelSage::CBattleSkelSage()
{
}

CBattleSkelSage::~CBattleSkelSage()
{
}

void CBattleSkelSage::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleSkelSage::StateStep(int state)
{
    switch (state) {
    case ENEMY_MAGIC:
        if (m_tick <= 1) {
            SpawnEffect(0x102);
            g_gameFrame->Message(this, 10, 50, 0, 0);
        }
        ChangeState(ENEMY_CAST);
        break;
    case ENEMY_SKILL:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        ChangeState(ENEMY_CAST3);
        break;
    case ENEMY_CAST:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_CAST3:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleSkelSage::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleSkelAmoeba (스켈아메바)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleSkelAmoeba, "\xbd\xba\xc4\xcc\xbe\xc6\xb8\xde\xb9\xd9")

CBattleSkelAmoeba::CBattleSkelAmoeba()
{
}

CBattleSkelAmoeba::~CBattleSkelAmoeba()
{
}

void CBattleSkelAmoeba::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleSkelAmoeba::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleSkelAmoeba::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleRedBird (적조)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleRedBird, "\xc0\xfb\xc1\xb6")

CBattleRedBird::CBattleRedBird()
{
}

CBattleRedBird::~CBattleRedBird()
{
}

void CBattleRedBird::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleFlyingEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleRedBird::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 89:
            ChangeState(ENEMY_CAST);
            break;
        case 83:
            ChangeState(ENEMY_RUSH2);
            break;
        default:
            ChangeState(ENEMY_RUSH2);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleRedBird::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleEmpireMarin (제국병사)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleEmpireMarin, "\xc1\xa6\xb1\xb9\xba\xb4\xbb\xe7")

CBattleEmpireMarin::CBattleEmpireMarin()
{
}

CBattleEmpireMarin::~CBattleEmpireMarin()
{
}

void CBattleEmpireMarin::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleEmpireMarin::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleEmpireMarin::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleBukabu (부카부)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleBukabu, "\xba\xce\xc4\xab\xba\xce")

CBattleBukabu::CBattleBukabu()
{
}

CBattleBukabu::~CBattleBukabu()
{
}

void CBattleBukabu::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        SetAnim(12, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleBukabu::StateStep(int state)
{
    switch (state) {
    default:
        return CBattleEnemy::StateStep(state);
    }
}

void CBattleBukabu::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleBungamu (붕가무)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleBungamu, "\xba\xd8\xb0\xa1\xb9\xab")

CBattleBungamu::CBattleBungamu()
{
}

CBattleBungamu::~CBattleBungamu()
{
}

void CBattleBungamu::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        SetAnim(12, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleBungamu::StateStep(int state)
{
    switch (state) {
    default:
        return CBattleEnemy::StateStep(state);
    }
}

void CBattleBungamu::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleSkelKnight (스켈나이트)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleSkelKnight, "\xbd\xba\xc4\xcc\xb3\xaa\xc0\xcc\xc6\xae")

CBattleSkelKnight::CBattleSkelKnight()
{
}

CBattleSkelKnight::~CBattleSkelKnight()
{
}

void CBattleSkelKnight::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH4:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST4:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case 0x275D:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST5:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleSkelKnight::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 9:
            ChangeState(ENEMY_RUSH1);
            break;
        case 12:
            ChangeState(ENEMY_RUSH2);
            break;
        case 15:
            ChangeState(ENEMY_RUSH3);
            break;
        case 27:
            ChangeState(ENEMY_RUSH4);
            break;
        case 25:
            ChangeState(0x275D);
            break;
        default:
            ChangeState(0x275D);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH3:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST3);
        }
        break;
    case ENEMY_CAST3:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_hitKind = 2;
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH4:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST4);
        }
        break;
    case ENEMY_CAST4:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case 0x275D:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST5);
        }
        break;
    case ENEMY_CAST5:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleSkelKnight::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleArmorBoar (갑옷멧돼지)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleArmorBoar, "\xb0\xa9\xbf\xca\xb8\xe4\xb5\xc5\xc1\xf6")

CBattleArmorBoar::CBattleArmorBoar()
{
}

CBattleArmorBoar::~CBattleArmorBoar()
{
}

void CBattleArmorBoar::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_DYING:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb8\xe4\xb5\xc5\xc1\xf6\xc1\xd7\xc0\xbd.wav");
#else
        PlayWave("savagedeth.wav");
#endif
        CBattleEnemy::ChangeState(state);
        break;
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(16, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb8\xe4\xb5\xc5\xc1\xf6\xb5\xa5\xb9\xcc\xc1\xf6.wav");
#else
        PlayWave("savagedamage.wav");
#endif
        break;
    case 0x2766:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb8\xe4\xb5\xc5\xc1\xf6\xb6\xa5\xc6\xc4\xb1\xe2.wav");
#else
        PlayWave("savageetpagi.wav");
#endif
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 2);
        break;
    case 0x2767:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb8\xe4\xb5\xc5\xc1\xf6\xb5\xb9\xb0\xdd.wav");
#else
        PlayWave("savagedlkk.wav");
#endif
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(16, 8, 2);
        break;
    case 0x2769:
        SetAnim(8, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        m_inAir = 1;
        m_vel.y = -1.7f;
        SetAnim(20, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(20, 8, 0);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(20, 8, 0);
        break;
    case ENEMY_CAST4:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(20, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleArmorBoar::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 24:
            ChangeState(0x2766);
            break;
        case 23:
            ChangeState(ENEMY_RUSH2);
            break;
        default:
            ChangeState(0x2766);
        }
        break;
    case 0x2766:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_tick > 95)
            ChangeState(0x2769);
        break;
    case 0x2769: {
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        Walk(g_session.ScaleSpeed(1.2f, m_slot, m_isParty));
        float reach = g_session.AttackReach(m_slot, m_isParty);
        if (m_target && Distance2d(m_target->m_pos.x, m_target->m_pos.z) < reach * 2)
            ChangeState(0x2767);
        if (m_stuckTicks > 55 || m_tick > 600) {
            m_gauge = 50.0f;
            ChangeState(ENEMY_IDLE);
        }
        break;
    }
    case 0x2767: {
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        Walk(g_session.ScaleSpeed(1.5f, m_slot, m_isParty));
        float reach = g_session.AttackReach(m_slot, m_isParty);
        if (m_target && Distance2d(m_target->m_pos.x, m_target->m_pos.z) < reach - reach / 5.0f)
            ChangeState(ENEMY_CAST);
        if (m_stuckTicks > 55 || m_tick > 600)
            ChangeState(ENEMY_IDLE);
        break;
    }
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.2f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_CAST3);
        break;
    case ENEMY_CAST3:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.2f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_CAST4);
        break;
    case ENEMY_CAST4:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.2f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleArmorBoar::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleHelmetHedgehog (투구고슴도치)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleHelmetHedgehog, "\xc5\xf5\xb1\xb8\xb0\xed\xbd\xbf\xb5\xb5\xc4\xa1")

CBattleHelmetHedgehog::CBattleHelmetHedgehog()
{
}

CBattleHelmetHedgehog::~CBattleHelmetHedgehog()
{
}

void CBattleHelmetHedgehog::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        if (Rand(2)) {
            SetAnim(0, 8, 2);
        } else {
            SetAnim(20, 8, 2);
        }
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        SetAnim(8, 8, 2);
        break;
    case ENEMY_ATTACK:
        SetAnim(16, 8, 0);
        m_inAir = 1;
        m_vel.y = -1.7f;
        break;
    case ENEMY_HIT:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb0\xed\xbd\xbf\xb5\xb5\xc4\xa1\xb5\xa5\xb9\xcc\xc1\xf6.wav");
#else
        PlayWave("gosumdocdamage.wav");
#endif
        SetAnim(4, 8, 0);
        break;
    case ENEMY_DYING:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb0\xed\xbd\xbf\xb5\xb5\xc4\xa1\xc1\xd7\xc0\xbd.wav");
#else
        PlayWave("gosumdocdeth.wav");
#endif
        CBattleEnemy::ChangeState(state);
        break;
    case 0x2768:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case 0x2767:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(16, 8, 2);
        m_inAir = 1;
        m_vel.y = -1.0f;
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(16, 8, 0);
        m_inAir = 1;
        m_vel.y = -1.7f;
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(16, 8, 0);
        m_inAir = 1;
        m_vel.y = -1.7f;
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(16, 8, 0);
        m_inAir = 1;
        m_vel.y = -1.7f;
        break;
    case ENEMY_CAST4:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(16, 8, 0);
        m_inAir = 1;
        m_vel.y = -1.7f;
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleHelmetHedgehog::StateStep(int state)
{
    float reach;

    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 24:
            ChangeState(0x2768);
            break;
        case 23:
            ChangeState(ENEMY_RUSH2);
            break;
        default:
            ChangeState(ENEMY_RUSH2);
        }
        break;
    case 0x2768:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_tick > 75)
            ChangeState(0x2767);
        break;
    case 0x2767:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        Walk(g_session.ScaleSpeed(1.5f, m_slot, m_isParty));
        reach = g_session.AttackReach(m_slot, m_isParty);
        if (m_target && Distance2d(m_target->m_pos.x, m_target->m_pos.z) < reach - reach / 5.0f)
            ChangeState(ENEMY_CAST);
        if (m_stuckTicks > 55 || m_tick > 600)
            ChangeState(ENEMY_IDLE);
        if (!m_inAir) {
            m_inAir = 1;
            m_vel.y = -1.0f;
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.2f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_CAST3);
        break;
    case ENEMY_CAST3:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.2f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_CAST4);
        break;
    case ENEMY_CAST4:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.2f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleHelmetHedgehog::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleLarvae (라바)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleLarvae, "\xb6\xf3\xb9\xd9")

CBattleLarvae::CBattleLarvae()
{
}

CBattleLarvae::~CBattleLarvae()
{
}

void CBattleLarvae::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleLarvae::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleLarvae::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleSkelSavage (스켈세비지)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleSkelSavage, "\xbd\xba\xc4\xcc\xbc\xbc\xba\xf1\xc1\xf6")

CBattleSkelSavage::CBattleSkelSavage()
{
}

CBattleSkelSavage::~CBattleSkelSavage()
{
}

void CBattleSkelSavage::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleSkelSavage::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 24:
            ChangeState(ENEMY_RUSH1);
            break;
        case 6:
            ChangeState(ENEMY_RUSH2);
            break;
        case 68:
            ChangeState(ENEMY_RUSH3);
            break;
        default:
            ChangeState(ENEMY_RUSH3);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH3:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST3);
        }
        break;
    case ENEMY_CAST3:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleSkelSavage::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleFrameMan (용암마인)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleFrameMan, "\xbf\xeb\xbe\xcf\xb8\xb6\xc0\xce")

CBattleFrameMan::CBattleFrameMan()
{
}

CBattleFrameMan::~CBattleFrameMan()
{
}

void CBattleFrameMan::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        SetAnim(0, 8, 2);
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleFrameMan::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleFrameMan::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleMami (마미)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleMami, "\xb8\xb6\xb9\xcc")

CBattleMami::CBattleMami()
{
}

CBattleMami::~CBattleMami()
{
}

void CBattleMami::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleMami::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 8:
            ChangeState(ENEMY_RUSH1);
            break;
        case 5:
            ChangeState(ENEMY_RUSH2);
            break;
        default:
            ChangeState(ENEMY_RUSH2);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleMami::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattlePoisonCold (포이즌콜드)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattlePoisonCold, "\xc6\xf7\xc0\xcc\xc1\xf0\xc4\xdd\xb5\xe5")

CBattlePoisonCold::CBattlePoisonCold()
{
}

CBattlePoisonCold::~CBattlePoisonCold()
{
}

void CBattlePoisonCold::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleFlyingEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattlePoisonCold::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 4:
            ChangeState(ENEMY_RUSH1);
            break;
        case 7:
            ChangeState(ENEMY_RUSH2);
            break;
        default:
            ChangeState(ENEMY_RUSH2);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattlePoisonCold::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleSavageGear (세비지기어)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleSavageGear, "\xbc\xbc\xba\xf1\xc1\xf6\xb1\xe2\xbe\xee")

CBattleSavageGear::CBattleSavageGear()
{
}

CBattleSavageGear::~CBattleSavageGear()
{
}

void CBattleSavageGear::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbc\xbc\xba\xf1\xc1\xf6\xb1\xe2\xbe\xee_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbc\xbc\xba\xf1\xc1\xf6\xb1\xe2\xbe\xee_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\sebijigear_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\sebijigear_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleSavageGear::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 60:
            ChangeState(ENEMY_CAST);
            break;
        case 25:
            ChangeState(ENEMY_RUSH2);
            break;
        default:
            ChangeState(ENEMY_RUSH2);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleSavageGear::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleBloodAmoeba (블러드아메바)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleBloodAmoeba, "\xba\xed\xb7\xaf\xb5\xe5\xbe\xc6\xb8\xde\xb9\xd9")

CBattleBloodAmoeba::CBattleBloodAmoeba()
{
}

CBattleBloodAmoeba::~CBattleBloodAmoeba()
{
}

void CBattleBloodAmoeba::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleBloodAmoeba::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 26:
            ChangeState(ENEMY_RUSH1);
            break;
        case 36:
            ChangeState(ENEMY_RUSH2);
            break;
        default:
            ChangeState(ENEMY_RUSH2);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleBloodAmoeba::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleSkelLord (스켈로드)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleSkelLord, "\xbd\xba\xc4\xcc\xb7\xce\xb5\xe5")

CBattleSkelLord::CBattleSkelLord()
{
}

CBattleSkelLord::~CBattleSkelLord()
{
}

void CBattleSkelLord::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH4:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST4:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleSkelLord::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 90:
            ChangeState(ENEMY_CAST);
            break;
        case 64:
            ChangeState(ENEMY_RUSH2);
            break;
        case 30:
            ChangeState(ENEMY_RUSH3);
            break;
        case 20:
            ChangeState(ENEMY_RUSH4);
            break;
        default:
            ChangeState(ENEMY_RUSH4);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH3:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST3);
        }
        break;
    case ENEMY_CAST3:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_hitKind = 1;
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH4:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST4);
        }
        break;
    case ENEMY_CAST4:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleSkelLord::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleSkelpoison (스켈포이즌)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleSkelpoison, "\xbd\xba\xc4\xcc\xc6\xf7\xc0\xcc\xc1\xf0")

CBattleSkelpoison::CBattleSkelpoison()
{
}

CBattleSkelpoison::~CBattleSkelpoison()
{
}

void CBattleSkelpoison::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleSkelpoison::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 4:
            ChangeState(ENEMY_RUSH1);
            break;
        case 37:
            ChangeState(ENEMY_RUSH2);
            break;
        default:
            ChangeState(ENEMY_RUSH2);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleSkelpoison::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattlekimaira (키마이라)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattlekimaira, "\xc5\xb0\xb8\xb6\xc0\xcc\xb6\xf3")

CBattlekimaira::CBattlekimaira()
{
}

CBattlekimaira::~CBattlekimaira()
{
}

void CBattlekimaira::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattlekimaira::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 89:
            ChangeState(ENEMY_CAST);
            break;
        case 30:
            ChangeState(ENEMY_RUSH2);
            break;
        default:
            ChangeState(ENEMY_RUSH2);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_IDLE);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_hitKind = 1;
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattlekimaira::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleFrameBat (프레임벳)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleFrameBat, "\xc7\xc1\xb7\xb9\xc0\xd3\xba\xaa")

CBattleFrameBat::CBattleFrameBat()
{
}

CBattleFrameBat::~CBattleFrameBat()
{
}

void CBattleFrameBat::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleFlyingEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleFrameBat::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleFrameBat::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleAssassin (어세신)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleAssassin, "\xbe\xee\xbc\xbc\xbd\xc5")

CBattleAssassin::CBattleAssassin()
{
}

CBattleAssassin::~CBattleAssassin()
{
}

void CBattleAssassin::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 4, 2);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH4:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST4:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleAssassin::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 76:
            ChangeState(ENEMY_RUSH1);
            break;
        case 27:
            ChangeState(ENEMY_RUSH2);
            break;
        case 69:
            ChangeState(ENEMY_CAST3);
            break;
        case 77:
            ChangeState(ENEMY_RUSH4);
            break;
        default:
            ChangeState(ENEMY_RUSH1);
        }
        break;
    case ENEMY_APPROACH:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 40.0f)
                ChangeState(ENEMY_ATTACK);
        }
        break;
    case ENEMY_ATTACK:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
        if (PollAttackFrame())
            g_session.Swing(m_slot, m_isParty, 1.0f);
        if (m_animDone)
            ChangeState(ENEMY_STEP_BACK);
        break;
    case ENEMY_RUSH1:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 10.0f) {
                if (m_useSkill) {
                    g_session.CastSkill(m_slot, m_isParty);
                } else {
                    g_session.CastMagic(m_slot, m_isParty);
                }
                ChangeState(ENEMY_STEP_BACK);
            }
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(0x274E);
        }
        break;
    case ENEMY_CAST3:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_STEP_BACK);
        break;
    case ENEMY_RUSH4:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST4);
        }
        break;
    case ENEMY_CAST4:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone && m_tick > 60) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_GONE);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleAssassin::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleJusticeofDeth (저스티스오브데스)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleJusticeofDeth, "\xc0\xfa\xbd\xba\xc6\xbc\xbd\xba\xbf\xc0\xba\xea\xb5\xa5\xbd\xba")

CBattleJusticeofDeth::CBattleJusticeofDeth()
{
}

CBattleJusticeofDeth::~CBattleJusticeofDeth()
{
}

void CBattleJusticeofDeth::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleJusticeofDeth::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        ChangeState(ENEMY_CAST);
        break;
    case ENEMY_CAST:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleJusticeofDeth::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleEvilSage (이블세이지)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleEvilSage, "\xc0\xcc\xba\xed\xbc\xbc\xc0\xcc\xc1\xf6")

CBattleEvilSage::CBattleEvilSage()
{
}

CBattleEvilSage::~CBattleEvilSage()
{
}

void CBattleEvilSage::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc0\xcc\xba\xed\xbc\xbc\xc0\xcc\xc1\xf6_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc0\xcc\xba\xed\xbc\xbc\xc0\xcc\xc1\xf6_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\evil__sage_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\evil__sage_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc0\xcc\xba\xed\xbc\xbc\xc0\xcc\xc1\xf6_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc0\xcc\xba\xed\xbc\xbc\xc0\xcc\xc1\xf6_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\evil__sage_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\evil__sage_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    // BUG-BATTLE-014: EvilSage CAST3 loops (mode 2) so m_animDone is never set.
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleEvilSage::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 25:
            ChangeState(ENEMY_RUSH1);
            break;
        case 27:
            ChangeState(ENEMY_RUSH2);
            break;
        case 43:
            ChangeState(ENEMY_CAST3);
            break;
        default:
            ChangeState(ENEMY_RUSH1);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(2.1f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(2.1f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST3:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_IDLE);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleEvilSage::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleDeathMaster (사신)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleDeathMaster, "\xbb\xe7\xbd\xc5")

CBattleDeathMaster::CBattleDeathMaster()
{
}

CBattleDeathMaster::~CBattleDeathMaster()
{
}

void CBattleDeathMaster::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
#if defined(ARC_FAMILY_2001)
    // The 2001 family: the switch ends at 0x2759; RUSH1 shares the walk animation, CAST
    // the attack one, and there are no RUSH2 / CAST3 / RUSH3 states yet.
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
#else
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
#endif
    default:
        CBattleFlyingEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleDeathMaster::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 44:
            ChangeState(ENEMY_CAST);
            break;
        case 27:
            ChangeState(ENEMY_RUSH2);
            break;
        case 25:
            ChangeState(ENEMY_RUSH3);
            break;
        default:
            ChangeState(ENEMY_RUSH3);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_IDLE);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH3:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST3);
        }
        break;
    case ENEMY_CAST3:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleDeathMaster::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleHyperSton (하이퍼스톤)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleHyperSton, "\xc7\xcf\xc0\xcc\xc6\xdb\xbd\xba\xc5\xe6")

CBattleHyperSton::CBattleHyperSton()
{
}

CBattleHyperSton::~CBattleHyperSton()
{
}

void CBattleHyperSton::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 4, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 4, 0);
        break;
    default:
        CBattleFlyingEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleHyperSton::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 11:
            ChangeState(ENEMY_RUSH1);
            break;
        case 10:
            ChangeState(ENEMY_RUSH2);
            break;
        default:
            ChangeState(ENEMY_RUSH1);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.4f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.4f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            m_hitKind = 1;
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleHyperSton::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleElder (장로)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleElder, "\xc0\xe5\xb7\xce")

CBattleElder::CBattleElder()
{
}

CBattleElder::~CBattleElder()
{
}

void CBattleElder::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xc0\xce\xb0\xa3\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc0\xe5\xb7\xce_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xc0\xce\xb0\xa3\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc0\xe5\xb7\xce_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\ingnbr\\jutu\\old1_spsu.act";
        m_sprName = "monstr\\ingnbr\\jutu\\old1_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xc0\xce\xb0\xa3\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc0\xe5\xb7\xce_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xc0\xce\xb0\xa3\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc0\xe5\xb7\xce_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\ingnbr\\jutu\\old1_spsu.act";
        m_sprName = "monstr\\ingnbr\\jutu\\old1_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case ENEMY_CAST3:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xc0\xce\xb0\xa3\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc0\xe5\xb7\xce_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xc0\xce\xb0\xa3\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc0\xe5\xb7\xce_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\ingnbr\\jutu\\old1_spsu.act";
        m_sprName = "monstr\\ingnbr\\jutu\\old1_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleElder::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 92:
            ChangeState(ENEMY_RUSH1);
            break;
        case 93:
            ChangeState(ENEMY_RUSH2);
            break;
        default:
            ChangeState(ENEMY_RUSH1);
        }
        break;
    case ENEMY_MAGIC:
        if (m_tick <= 1) {
            SpawnEffect(0x102);
            g_gameFrame->Message(this, 10, 50, 0, 0);
        }
        ChangeState(ENEMY_CAST3);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST3:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_STEP_BACK);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleElder::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleSandMan (샌드맨)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleSandMan, "\xbb\xf7\xb5\xe5\xb8\xc7")

CBattleSandMan::CBattleSandMan()
{
}

CBattleSandMan::~CBattleSandMan()
{
}

void CBattleSandMan::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleSandMan::StateStep(int state)
{
    switch (state) {
    default:
        return CBattleEnemy::StateStep(state);
    }
}

void CBattleSandMan::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleDragonsFly (드래곤플라이)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleDragonsFly, "\xb5\xe5\xb7\xa1\xb0\xef\xc7\xc3\xb6\xf3\xc0\xcc")

CBattleDragonsFly::CBattleDragonsFly()
{
}

CBattleDragonsFly::~CBattleDragonsFly()
{
}

void CBattleDragonsFly::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    default:
        CBattleFlyingEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleDragonsFly::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleDragonsFly::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleKillingPuppet (킬링퍼펫)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleKillingPuppet, "\xc5\xb3\xb8\xb5\xc6\xdb\xc6\xea")

CBattleKillingPuppet::CBattleKillingPuppet()
{
}

CBattleKillingPuppet::~CBattleKillingPuppet()
{
}

void CBattleKillingPuppet::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 6, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    // BUG-BATTLE-014: KillingPuppet CAST loops (mode 2) so m_animDone is never set.
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 6, 0);
        break;
    default:
        CBattleFlyingEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleKillingPuppet::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        ChangeState(ENEMY_CAST);
        break;
    case ENEMY_CAST:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleKillingPuppet::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleGreetismBeliever (그리트교교도)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleGreetismBeliever, "\xb1\xd7\xb8\xae\xc6\xae\xb1\xb3\xb1\xb3\xb5\xb5")

CBattleGreetismBeliever::CBattleGreetismBeliever()
{
}

CBattleGreetismBeliever::~CBattleGreetismBeliever()
{
}

void CBattleGreetismBeliever::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleGreetismBeliever::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_MAGIC:
        switch (m_skillId) {
        case 34:
            if (m_tick <= 1) {
                SpawnEffect(0xE3);
                g_gameFrame->Message(this, 10, 50, 0, 0);
            }
            ChangeState(ENEMY_CAST2);
            break;
        case 0:
            if (m_tick <= 1) {
                SpawnEffect(0xF1);
                g_gameFrame->Message(this, 10, 50, 0, 0);
            }
            ChangeState(ENEMY_CAST2);
            break;
        default:
            if (m_tick <= 1) {
                SpawnEffect(0xF1);
                g_gameFrame->Message(this, 10, 50, 0, 0);
            }
            ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST2:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleGreetismBeliever::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleGreetismFathre (그리트교신관)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleGreetismFathre, "\xb1\xd7\xb8\xae\xc6\xae\xb1\xb3\xbd\xc5\xb0\xfc")

CBattleGreetismFathre::CBattleGreetismFathre()
{
}

CBattleGreetismFathre::~CBattleGreetismFathre()
{
}

void CBattleGreetismFathre::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleGreetismFathre::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 11:
            ChangeState(ENEMY_RUSH1);
            break;
        case 82:
            ChangeState(ENEMY_RUSH2);
            break;
        default:
            ChangeState(ENEMY_RUSH1);
        }
        break;
    case ENEMY_MAGIC:
        if (m_tick <= 1) {
            SpawnEffect(0xF1);
            g_gameFrame->Message(this, 10, 50, 0, 0);
        }
        ChangeState(ENEMY_CAST3);
        break;
    case ENEMY_RUSH1:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST3:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleGreetismFathre::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleEmpireOfficer (제국장교)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleEmpireOfficer, "\xc1\xa6\xb1\xb9\xc0\xe5\xb1\xb3")

CBattleEmpireOfficer::CBattleEmpireOfficer()
{
}

CBattleEmpireOfficer::~CBattleEmpireOfficer()
{
}

void CBattleEmpireOfficer::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 4, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleEmpireOfficer::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleEmpireOfficer::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleLeighrantzSoldier01 (정부군_)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleLeighrantzSoldier01, "\xc1\xa4\xba\xce\xb1\xba_")

CBattleLeighrantzSoldier01::CBattleLeighrantzSoldier01()
{
}

CBattleLeighrantzSoldier01::~CBattleLeighrantzSoldier01()
{
}

void CBattleLeighrantzSoldier01::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 4, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleLeighrantzSoldier01::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleLeighrantzSoldier01::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleLeighrantzSoldier02 (정부군__)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleLeighrantzSoldier02, "\xc1\xa4\xba\xce\xb1\xba__")

CBattleLeighrantzSoldier02::CBattleLeighrantzSoldier02()
{
}

CBattleLeighrantzSoldier02::~CBattleLeighrantzSoldier02()
{
}

void CBattleLeighrantzSoldier02::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 4, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleLeighrantzSoldier02::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleLeighrantzSoldier02::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleLeighrantzRoyalGuard (레이그란츠근위병)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleLeighrantzRoyalGuard, "\xb7\xb9\xc0\xcc\xb1\xd7\xb6\xf5\xc3\xf7\xb1\xd9\xc0\xa7\xba\xb4")

CBattleLeighrantzRoyalGuard::CBattleLeighrantzRoyalGuard()
{
}

CBattleLeighrantzRoyalGuard::~CBattleLeighrantzRoyalGuard()
{
}

void CBattleLeighrantzRoyalGuard::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST4:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleLeighrantzRoyalGuard::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 41:
            ChangeState(ENEMY_CAST);
            break;
        case 23:
            ChangeState(ENEMY_RUSH2);
            break;
        default:
            ChangeState(ENEMY_RUSH2);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_IDLE);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.2f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_CAST3);
        break;
    case ENEMY_CAST3:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.2f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_CAST4);
        break;
    case ENEMY_CAST4:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.2f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleLeighrantzRoyalGuard::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleDevilSword (데빌소드)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleDevilSword, "\xb5\xa5\xba\xf4\xbc\xd2\xb5\xe5")

CBattleDevilSword::CBattleDevilSword()
{
}

CBattleDevilSword::~CBattleDevilSword()
{
}

void CBattleDevilSword::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST4:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST5:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleFlyingEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleDevilSword::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 41:
            ChangeState(ENEMY_CAST);
            break;
        case 22:
            ChangeState(ENEMY_RUSH2);
            break;
        default:
            ChangeState(ENEMY_RUSH2);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.2f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_CAST3);
        break;
    case ENEMY_CAST3:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.2f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_CAST4);
        break;
    case ENEMY_CAST4:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.2f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_CAST5);
        break;
    case ENEMY_CAST5:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.2f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleDevilSword::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleQueenBee (여왕벌)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleQueenBee, "\xbf\xa9\xbf\xd5\xb9\xfa")

CBattleQueenBee::CBattleQueenBee()
{
}

CBattleQueenBee::~CBattleQueenBee()
{
}

void CBattleQueenBee::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbf\xa9\xbf\xd5\xb9\xfa_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbf\xa9\xbf\xd5\xb9\xfa_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\queenb_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\queenb_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    default:
        CBattleFlyingEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleQueenBee::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 4:
            ChangeState(ENEMY_RUSH1);
            break;
        case 89:
            ChangeState(ENEMY_CAST2);
            break;
        default:
            ChangeState(ENEMY_RUSH1);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_IDLE);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleQueenBee::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleSimurgh (시무르그)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleSimurgh, "\xbd\xc3\xb9\xab\xb8\xa3\xb1\xd7")

CBattleSimurgh::CBattleSimurgh()
{
}

CBattleSimurgh::~CBattleSimurgh()
{
}

void CBattleSimurgh::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbd\xc3\xb9\xab\xb8\xa3\xb1\xd7_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbd\xc3\xb9\xab\xb8\xa3\xb1\xd7_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\simurugu_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\simurugu_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case ENEMY_CAST2:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbd\xc3\xb9\xab\xb8\xa3\xb1\xd7_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbd\xc3\xb9\xab\xb8\xa3\xb1\xd7_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\simurugu_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\simurugu_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleSimurgh::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 56:
            ChangeState(ENEMY_RUSH1);
            break;
        case 74:
            ChangeState(ENEMY_CAST2);
            break;
        default:
            ChangeState(ENEMY_RUSH1);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleSimurgh::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleAqsalad (압사라스)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleAqsalad, "\xbe\xd0\xbb\xe7\xb6\xf3\xbd\xba")

CBattleAqsalad::CBattleAqsalad()
{
}

CBattleAqsalad::~CBattleAqsalad()
{
}

void CBattleAqsalad::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleAqsalad::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 94:
            ChangeState(ENEMY_CAST);
            break;
        case 91:
            ChangeState(ENEMY_CAST2);
            break;
        case 40:
            ChangeState(ENEMY_RUSH3);
            break;
        default:
            ChangeState(ENEMY_RUSH3);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH3:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST3);
        }
        break;
    case ENEMY_CAST3:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleAqsalad::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleGaruda (가루다)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleGaruda, "\xb0\xa1\xb7\xe7\xb4\xd9")

CBattleGaruda::CBattleGaruda()
{
}

CBattleGaruda::~CBattleGaruda()
{
}

void CBattleGaruda::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb0\xa1\xb7\xe7\xb4\xd9_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb0\xa1\xb7\xe7\xb4\xd9_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\garuda_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\garuda_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleGaruda::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleGaruda::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleBDancer (베일댄서)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleBDancer, "\xba\xa3\xc0\xcf\xb4\xed\xbc\xad")

CBattleBDancer::CBattleBDancer()
{
}

CBattleBDancer::~CBattleBDancer()
{
}

void CBattleBDancer::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 0);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleBDancer::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        switch (m_skillId) {
        case 70:
            ChangeState(ENEMY_CAST);
            break;
        case 63:
            ChangeState(ENEMY_CAST2);
            break;
        case 51:
            ChangeState(ENEMY_CAST3);
            break;
        default:
            ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_IDLE);
        }
        break;
    case ENEMY_CAST2:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_IDLE);
        }
        break;
    case ENEMY_CAST3:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_IDLE);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleBDancer::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleIronScorpion (아이언스콜피온)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleIronScorpion, "\xbe\xc6\xc0\xcc\xbe\xf0\xbd\xba\xc4\xdd\xc7\xc7\xbf\xc2")

CBattleIronScorpion::CBattleIronScorpion()
{
}

CBattleIronScorpion::~CBattleIronScorpion()
{
}

void CBattleIronScorpion::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    // BUG-BATTLE-014: IronScorpion CAST2 loops (mode 2) so m_animDone is never set.
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleIronScorpion::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 4:
            ChangeState(ENEMY_RUSH1);
            break;
        case 41:
            ChangeState(ENEMY_CAST2);
            break;
        default:
            ChangeState(ENEMY_RUSH1);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_IDLE);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleIronScorpion::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattlekillerSpider (킬러스파이더)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattlekillerSpider, "\xc5\xb3\xb7\xaf\xbd\xba\xc6\xc4\xc0\xcc\xb4\xf5")

CBattlekillerSpider::CBattlekillerSpider()
{
}

CBattlekillerSpider::~CBattlekillerSpider()
{
}

void CBattlekillerSpider::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(20, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattlekillerSpider::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 3:
            ChangeState(ENEMY_RUSH1);
            break;
        case 4:
            ChangeState(ENEMY_RUSH2);
            break;
        default:
            ChangeState(ENEMY_RUSH1);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattlekillerSpider::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleMasterofDesert (마스터오브데저트)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleMasterofDesert, "\xb8\xb6\xbd\xba\xc5\xcd\xbf\xc0\xba\xea\xb5\xa5\xc0\xfa\xc6\xae")

CBattleMasterofDesert::CBattleMasterofDesert()
{
}

CBattleMasterofDesert::~CBattleMasterofDesert()
{
}

void CBattleMasterofDesert::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleMasterofDesert::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleMasterofDesert::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleSaramanda (사라만다)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleSaramanda, "\xbb\xe7\xb6\xf3\xb8\xb8\xb4\xd9")

CBattleSaramanda::CBattleSaramanda()
{
}

CBattleSaramanda::~CBattleSaramanda()
{
}

void CBattleSaramanda::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST2:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbb\xe7\xb6\xf3\xb8\xb8\xb4\xd9_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbb\xe7\xb6\xf3\xb8\xb8\xb4\xd9_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\salamand_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\salamand_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleSaramanda::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 11:
            ChangeState(ENEMY_RUSH1);
            break;
        case 74:
            ChangeState(ENEMY_CAST2);
            break;
        default:
            ChangeState(ENEMY_RUSH1);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(2.8f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_IDLE);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleSaramanda::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleFreezeMan (빙암마인)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleFreezeMan, "\xba\xf9\xbe\xcf\xb8\xb6\xc0\xce")

CBattleFreezeMan::CBattleFreezeMan()
{
}

CBattleFreezeMan::~CBattleFreezeMan()
{
}

void CBattleFreezeMan::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    case ENEMY_RUSH3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleFreezeMan::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 12:
            ChangeState(ENEMY_RUSH1);
            break;
        case 13:
            ChangeState(ENEMY_RUSH2);
            break;
        case 57:
            ChangeState(ENEMY_RUSH3);
            break;
        default:
            ChangeState(ENEMY_RUSH3);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(2.8f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(2.8f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH3:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(2.8f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST3);
        }
        break;
    case ENEMY_CAST3:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleFreezeMan::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleNightmareIllusion (나이트메어일루젼)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleNightmareIllusion, "\xb3\xaa\xc0\xcc\xc6\xae\xb8\xde\xbe\xee\xc0\xcf\xb7\xe7\xc1\xaf")

CBattleNightmareIllusion::CBattleNightmareIllusion()
{
}

CBattleNightmareIllusion::~CBattleNightmareIllusion()
{
}

void CBattleNightmareIllusion::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleNightmareIllusion::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 37:
            ChangeState(ENEMY_RUSH1);
            break;
        case 39:
            ChangeState(ENEMY_RUSH2);
            break;
        case 43:
            ChangeState(ENEMY_RUSH3);
            break;
        default:
            ChangeState(ENEMY_RUSH3);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH3:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST3);
        }
        break;
    case ENEMY_CAST3:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleNightmareIllusion::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleSkelBrood (스켈블러드)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleSkelBrood, "\xbd\xba\xc4\xcc\xba\xed\xb7\xaf\xb5\xe5")

CBattleSkelBrood::CBattleSkelBrood()
{
}

CBattleSkelBrood::~CBattleSkelBrood()
{
}

void CBattleSkelBrood::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleSkelBrood::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(2.8f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleSkelBrood::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleKelberosMaster (켈베로스마스터)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleKelberosMaster, "\xc4\xcc\xba\xa3\xb7\xce\xbd\xba\xb8\xb6\xbd\xba\xc5\xcd")

CBattleKelberosMaster::CBattleKelberosMaster()
{
}

CBattleKelberosMaster::~CBattleKelberosMaster()
{
}

void CBattleKelberosMaster::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc4\xcc\xba\xa3\xb7\xce\xbd\xba\xb8\xb6\xbd\xba\xc5\xcd_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc4\xcc\xba\xa3\xb7\xce\xbd\xba\xb8\xb6\xbd\xba\xc5\xcd_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\kelbelosmaster_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\kelbelosmaster_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleKelberosMaster::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 58:
            ChangeState(ENEMY_RUSH1);
            break;
        case 89:
            ChangeState(ENEMY_CAST2);
            break;
        default:
            ChangeState(ENEMY_RUSH1);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(2.8f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_IDLE);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleKelberosMaster::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleNosferatu (노스페라투)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleNosferatu, "\xb3\xeb\xbd\xba\xc6\xe4\xb6\xf3\xc5\xf5")

CBattleNosferatu::CBattleNosferatu()
{
}

CBattleNosferatu::~CBattleNosferatu()
{
}

void CBattleNosferatu::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb3\xeb\xbd\xba\xc6\xe4\xb6\xf3\xc5\xf5_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb3\xeb\xbd\xba\xc6\xe4\xb6\xf3\xc5\xf5_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\nosperatuu_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\nosperatuu_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case ENEMY_CAST2:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb3\xeb\xbd\xba\xc6\xe4\xb6\xf3\xc5\xf5_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb3\xeb\xbd\xba\xc6\xe4\xb6\xf3\xc5\xf5_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\nosperatuu_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\nosperatuu_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    // BUG-BATTLE-015: Nosferatu skill 0x33 (51) skips its approach ENEMY_RUSH3 and caption.
    case ENEMY_RUSH3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleNosferatu::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 4:
            ChangeState(ENEMY_RUSH1);
            break;
        case 84:
            ChangeState(ENEMY_CAST2);
            break;
        // BUG-BATTLE-015: dispatch skill 0x33 (51) through ENEMY_RUSH3 instead of skipping to ENEMY_CAST3.
        case 51:
            ChangeState(ENEMY_RUSH3);
            break;
        default:
            ChangeState(ENEMY_RUSH1);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(2.1f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_RUSH3:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 10.0f)
                ChangeState(ENEMY_CAST3);
        }
        break;
    case ENEMY_CAST3:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleNosferatu::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleFaleHard (페일하드)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleFaleHard, "\xc6\xe4\xc0\xcf\xc7\xcf\xb5\xe5")

CBattleFaleHard::CBattleFaleHard()
{
}

CBattleFaleHard::~CBattleFaleHard()
{
}

void CBattleFaleHard::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc6\xe4\xc0\xcf\xc7\xcf\xb5\xe5_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc6\xe4\xc0\xcf\xc7\xcf\xb5\xe5_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\failhard_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\failhard_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    case ENEMY_CAST2:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc6\xe4\xc0\xcf\xc7\xcf\xb5\xe5_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc6\xe4\xc0\xcf\xc7\xcf\xb5\xe5_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\failhard_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\failhard_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case ENEMY_RUSH3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    case ENEMY_CAST3:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc6\xe4\xc0\xcf\xc7\xcf\xb5\xe5_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc6\xe4\xc0\xcf\xc7\xcf\xb5\xe5_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\failhard_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\failhard_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleFaleHard::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 38:
            ChangeState(ENEMY_RUSH1);
            break;
        case 37:
            ChangeState(ENEMY_RUSH2);
            break;
        case 61:
            ChangeState(ENEMY_RUSH3);
            break;
        default:
            ChangeState(ENEMY_RUSH3);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH3:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST3);
        }
        break;
    case ENEMY_CAST3:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleFaleHard::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleImp (임프)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleImp, "\xc0\xd3\xc7\xc1")

CBattleImp::CBattleImp()
{
}

CBattleImp::~CBattleImp()
{
}

void CBattleImp::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    default:
        CBattleFlyingEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleImp::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH2);
        break;
    case ENEMY_MAGIC:
        if (m_tick <= 1) {
            SpawnEffect(0x102);
            g_gameFrame->Message(this, 10, 50, 0, 0);
        }
        ChangeState(ENEMY_CAST);
        break;
    case ENEMY_CAST:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_RUSH2:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_STEP_BACK);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleImp::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleMadrake (만드레이크)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleMadrake, "\xb8\xb8\xb5\xe5\xb7\xb9\xc0\xcc\xc5\xa9")

CBattleMadrake::CBattleMadrake()
{
}

CBattleMadrake::~CBattleMadrake()
{
}

void CBattleMadrake::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb8\xb8\xb5\xe5\xb7\xb9\xc0\xcc\xc5\xa9_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb8\xb8\xb5\xe5\xb7\xb9\xc0\xcc\xc5\xa9_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\manndreike_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\manndreike_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case ENEMY_CAST2:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb8\xb8\xb5\xe5\xb7\xb9\xc0\xcc\xc5\xa9_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb8\xb8\xb5\xe5\xb7\xb9\xc0\xcc\xc5\xa9_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\manndreike_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\manndreike_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleMadrake::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 26:
            ChangeState(ENEMY_RUSH1);
            break;
        case 81:
            ChangeState(ENEMY_CAST2);
            break;
        default:
            ChangeState(ENEMY_RUSH1);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleMadrake::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleBalrog (발로그)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleBalrog, "\xb9\xdf\xb7\xce\xb1\xd7")

CBattleBalrog::CBattleBalrog()
{
}

CBattleBalrog::~CBattleBalrog()
{
}

void CBattleBalrog::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb9\xdf\xb7\xce\xb1\xd7_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb9\xdf\xb7\xce\xb1\xd7_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\balogg_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\balogg_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 0);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleBalrog::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 61:
            ChangeState(ENEMY_RUSH1);
            break;
        case 6:
            ChangeState(ENEMY_RUSH2);
            break;
        case 46:
            ChangeState(ENEMY_CAST3);
            break;
        default:
            ChangeState(ENEMY_RUSH2);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST3:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleBalrog::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleGigantes (기간테스)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleGigantes, "\xb1\xe2\xb0\xa3\xc5\xd7\xbd\xba")

CBattleGigantes::CBattleGigantes()
{
}

CBattleGigantes::~CBattleGigantes()
{
}

void CBattleGigantes::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleGigantes::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(1.5f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleGigantes::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleRevenant (레브넌트)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleRevenant, "\xb7\xb9\xba\xea\xb3\xcd\xc6\xae")

CBattleRevenant::CBattleRevenant()
{
}

CBattleRevenant::~CBattleRevenant()
{
}

void CBattleRevenant::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleRevenant::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        switch (m_skillId) {
        case 51:
            ChangeState(ENEMY_CAST);
            break;
        case 47:
            ChangeState(ENEMY_CAST2);
            break;
        default:
            ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_IDLE);
        }
        break;
    case ENEMY_CAST2:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_IDLE);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleRevenant::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleJackALantern (잭어랜턴)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleJackALantern, "\xc0\xe8\xbe\xee\xb7\xa3\xc5\xcf")

CBattleJackALantern::CBattleJackALantern()
{
}

CBattleJackALantern::~CBattleJackALantern()
{
}

void CBattleJackALantern::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleJackALantern::StateStep(int state)
{
    switch (state) {
    case ENEMY_MAGIC:
        if (m_tick <= 1) {
            SpawnEffect(0xE3);
            g_gameFrame->Message(this, 10, 50, 0, 0);
        }
        ChangeState(ENEMY_CAST);
        break;
    case ENEMY_SKILL:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        ChangeState(ENEMY_RUSH3);
        break;
    case ENEMY_CAST:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_RUSH3:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST3);
        }
        break;
    case ENEMY_CAST3:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleJackALantern::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleEternalBurn (이터널_번)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleEternalBurn, "\xc0\xcc\xc5\xcd\xb3\xce_\xb9\xf8")

CBattleEternalBurn::CBattleEternalBurn()
{
}

CBattleEternalBurn::~CBattleEternalBurn()
{
}

void CBattleEternalBurn::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        SetAnim(0, 6, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        SetAnim(4, 6, 2);
        break;
    case ENEMY_ATTACK:
        SetAnim(8, 6, 0);
        break;
    case ENEMY_HIT:
        SetAnim(12, 6, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleEternalBurn::StateStep(int state)
{
    switch (state) {
    default:
        return CBattleEnemy::StateStep(state);
    }
}

void CBattleEternalBurn::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattlePoltergeist (폴터가이스트)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattlePoltergeist, "\xc6\xfa\xc5\xcd\xb0\xa1\xc0\xcc\xbd\xba\xc6\xae")

CBattlePoltergeist::CBattlePoltergeist()
{
}

CBattlePoltergeist::~CBattlePoltergeist()
{
}

void CBattlePoltergeist::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattlePoltergeist::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        switch (m_skillId) {
        case 50:
            ChangeState(ENEMY_CAST);
            break;
        // BUG-BATTLE-013: Poltergeist has no ENEMY_RUSH2 handler; dispatch skill 0x2B (43) to ENEMY_CAST2.
        case 43:
            ChangeState(ENEMY_CAST2);
            break;
        case 51:
            ChangeState(ENEMY_CAST3);
            break;
        default:
            ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_IDLE);
        }
        break;
    case ENEMY_CAST2:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_IDLE);
        }
        break;
    case ENEMY_CAST3:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_IDLE);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattlePoltergeist::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleAsura (아수라)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleAsura, "\xbe\xc6\xbc\xf6\xb6\xf3")

CBattleAsura::CBattleAsura()
{
}

CBattleAsura::~CBattleAsura()
{
}

void CBattleAsura::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 4, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 4, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleAsura::StateStep(int state)
{
    switch (state) {
    case ENEMY_APPROACH:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 40.0f)
                ChangeState(ENEMY_ATTACK);
        }
        break;
    case ENEMY_ATTACK:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
        if (PollAttackFrame())
            g_session.Swing(m_slot, m_isParty, 1.0f);
        if (m_animDone)
            ChangeState(ENEMY_STEP_BACK);
        break;
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 89:
            ChangeState(ENEMY_CAST);
            break;
        case 27:
            ChangeState(ENEMY_RUSH2);
            break;
        case 68:
            ChangeState(ENEMY_RUSH3);
            break;
        default:
            ChangeState(ENEMY_RUSH3);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(2.8f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH3:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(2.1f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST3);
        }
        break;
    case ENEMY_CAST3:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleAsura::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleSavageWarrior (세비지워리어)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleSavageWarrior, "\xbc\xbc\xba\xf1\xc1\xf6\xbf\xf6\xb8\xae\xbe\xee")

CBattleSavageWarrior::CBattleSavageWarrior()
{
}

CBattleSavageWarrior::~CBattleSavageWarrior()
{
}

void CBattleSavageWarrior::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbc\xbc\xba\xf1\xc1\xf6\xbf\xf6\xb8\xae\xbe\xee_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xbc\xbc\xba\xf1\xc1\xf6\xbf\xf6\xb8\xae\xbe\xee_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\savagwarrior_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\savagwarrior_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 0);
        break;
    case ENEMY_RUSH3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleSavageWarrior::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 85:
            ChangeState(ENEMY_CAST);
            break;
        case 64:
            ChangeState(ENEMY_RUSH2);
            break;
        case 56:
            ChangeState(ENEMY_RUSH3);
            break;
        default:
            ChangeState(ENEMY_RUSH3);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH3:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST3);
        }
        break;
    case ENEMY_CAST3:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleSavageWarrior::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleLeviathan (레비아탄)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleLeviathan, "\xb7\xb9\xba\xf1\xbe\xc6\xc5\xba")

CBattleLeviathan::CBattleLeviathan()
{
}

CBattleLeviathan::~CBattleLeviathan()
{
}

void CBattleLeviathan::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 4, 0);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 4, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleLeviathan::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        switch (m_skillId) {
        case 53:
            ChangeState(ENEMY_CAST);
            break;
        case 90:
            ChangeState(ENEMY_CAST2);
            break;
        // BUG-BATTLE-016: Leviathan skill 0x5E (94) fell through into default and overwrote ENEMY_CAST3 with ENEMY_CAST.
        case 94:
            ChangeState(ENEMY_CAST3);
            break;
        default:
            ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST2:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST3:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleLeviathan::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleGoldenGuard (골든가드)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleGoldenGuard, "\xb0\xf1\xb5\xe7\xb0\xa1\xb5\xe5")

CBattleGoldenGuard::CBattleGoldenGuard()
{
}

CBattleGoldenGuard::~CBattleGoldenGuard()
{
}

void CBattleGoldenGuard::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb0\xf1\xb5\xe7\xb0\xa1\xb5\xe5_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb0\xf1\xb5\xe7\xb0\xa1\xb5\xe5_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\golguard_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\golguard_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case 0x2756:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case 0x2757:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case 0x2758:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH4:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST4:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case 0x275D:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST5:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleGoldenGuard::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 17:
            ChangeState(ENEMY_RUSH1);
            break;
        case 20:
            ChangeState(ENEMY_RUSH2);
            break;
        case 22:
            ChangeState(ENEMY_RUSH3);
            break;
        case 27:
            ChangeState(ENEMY_RUSH4);
            break;
        case 30:
            ChangeState(0x275D);
            break;
        default:
            ChangeState(ENEMY_RUSH1);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(3.0f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_hitKind = 2;
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(3.0f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH3:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(3.0f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST3);
        }
        break;
    case ENEMY_CAST3:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.5f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(0x2756);
        break;
    case 0x2756:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.5f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(0x2757);
        break;
    case 0x2757:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.5f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(0x2758);
        break;
    case 0x2758:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.5f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH4:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(3.0f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST4);
        }
        break;
    case ENEMY_CAST4:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case 0x275D:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(3.0f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST5);
        }
        break;
    case ENEMY_CAST5:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_hitKind = 1;
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleGoldenGuard::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleBelial (베리얼)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleBelial, "\xba\xa3\xb8\xae\xbe\xf3")

CBattleBelial::CBattleBelial()
{
}

CBattleBelial::~CBattleBelial()
{
}

void CBattleBelial::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST5:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case 0x2756:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 0);
        break;
    case ENEMY_CAST3:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xba\xa3\xb8\xae\xbe\xf3_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xba\xa3\xb8\xae\xbe\xf3_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\burial_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\burial_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case ENEMY_RUSH4:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST4:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 4, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleBelial::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 23:
            ChangeState(ENEMY_RUSH1);
            break;
        case 24:
            ChangeState(ENEMY_RUSH2);
            break;
        case 85:
            ChangeState(ENEMY_CAST3);
            break;
        case 56:
            ChangeState(ENEMY_RUSH4);
            break;
        default:
            ChangeState(ENEMY_RUSH4);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(1.5f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.3f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_CAST5);
        break;
    case ENEMY_CAST5:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.3f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(0x2756);
        break;
    case 0x2756:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.3f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(1.5f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST3:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_RUSH4:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(1.5f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST4);
        }
        break;
    case ENEMY_CAST4:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleBelial::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleGoldDragon (골드드래곤)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleGoldDragon, "\xb0\xf1\xb5\xe5\xb5\xe5\xb7\xa1\xb0\xef")

CBattleGoldDragon::CBattleGoldDragon()
{
}

CBattleGoldDragon::~CBattleGoldDragon()
{
}

void CBattleGoldDragon::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb0\xf1\xb5\xe5\xb5\xe5\xb7\xa1\xb0\xef_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb0\xf1\xb5\xe5\xb5\xe5\xb7\xa1\xb0\xef_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\golddragon_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\golddragon_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleGoldDragon::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_MAGIC:
        if (m_tick <= 1) {
            SpawnEffect(0xF1);
            g_gameFrame->Message(this, 10, 50, 0, 0);
        }
        ChangeState(ENEMY_CAST2);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(2.8f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST2:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            ChangeState(ENEMY_IDLE);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleGoldDragon::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleWhiteDragon (화이트드래곤)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleWhiteDragon, "\xc8\xad\xc0\xcc\xc6\xae\xb5\xe5\xb7\xa1\xb0\xef")

CBattleWhiteDragon::CBattleWhiteDragon()
{
}

CBattleWhiteDragon::~CBattleWhiteDragon()
{
}

void CBattleWhiteDragon::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc8\xad\xc0\xcc\xc6\xae\xb5\xe5\xb7\xa1\xb0\xef_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc8\xad\xc0\xcc\xc6\xae\xb5\xe5\xb7\xa1\xb0\xef_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\white_dragon_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\white_dragon_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleWhiteDragon::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_MAGIC:
        if (m_tick <= 1) {
            SpawnEffect(0x102);
            g_gameFrame->Message(this, 10, 50, 0, 0);
        }
        ChangeState(ENEMY_CAST2);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(3.0f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST2:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            ChangeState(ENEMY_IDLE);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleWhiteDragon::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleBlackDragon (블랙드래곤)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleBlackDragon, "\xba\xed\xb7\xa2\xb5\xe5\xb7\xa1\xb0\xef")

CBattleBlackDragon::CBattleBlackDragon()
{
}

CBattleBlackDragon::~CBattleBlackDragon()
{
}

void CBattleBlackDragon::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xba\xed\xb7\xa2\xb5\xe5\xb7\xa1\xb0\xef_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xba\xed\xb7\xa2\xb5\xe5\xb7\xa1\xb0\xef_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\blakdragon_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\blakdragon_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleBlackDragon::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_MAGIC:
        if (m_tick <= 1) {
            SpawnEffect(0xD2);
            g_gameFrame->Message(this, 10, 50, 0, 0);
        }
        ChangeState(ENEMY_CAST2);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(4.5f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST2:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            ChangeState(ENEMY_IDLE);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleBlackDragon::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleLilith (릴리스)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleLilith, "\xb8\xb1\xb8\xae\xbd\xba")

CBattleLilith::CBattleLilith()
{
}

CBattleLilith::~CBattleLilith()
{
}

void CBattleLilith::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 0);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleLilith::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 66:
            ChangeState(ENEMY_CAST);
            break;
        case 65:
            ChangeState(ENEMY_RUSH2);
            break;
        case 51:
            ChangeState(ENEMY_CAST3);
            break;
        default:
            ChangeState(ENEMY_RUSH2);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_IDLE);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(1.5f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST3:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_IDLE);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleLilith::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleAmon (아몬)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleAmon, "\xbe\xc6\xb8\xf3")

CBattleAmon::CBattleAmon()
{
}

CBattleAmon::~CBattleAmon()
{
}

void CBattleAmon::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleAmon::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH2);
        break;
    case ENEMY_MAGIC:
        if (m_tick <= 1) {
            SpawnEffect(0xE3);
            g_gameFrame->Message(this, 10, 50, 0, 0);
        }
        ChangeState(ENEMY_CAST);
        break;
    case ENEMY_CAST:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            ChangeState(ENEMY_IDLE);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(1.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleAmon::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleSkelMaster (스켈마스터)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleSkelMaster, "\xbd\xba\xc4\xcc\xb8\xb6\xbd\xba\xc5\xcd")

CBattleSkelMaster::CBattleSkelMaster()
{
}

CBattleSkelMaster::~CBattleSkelMaster()
{
}

void CBattleSkelMaster::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleSkelMaster::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        switch (m_skillId) {
        case 75:
            ChangeState(ENEMY_CAST);
            break;
        case 89:
            ChangeState(ENEMY_CAST2);
            break;
        default:
            ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_IDLE);
        }
        break;
    case ENEMY_CAST2:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_IDLE);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleSkelMaster::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleAkhenaton (아케나톤)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleAkhenaton, "\xbe\xc6\xc4\xc9\xb3\xaa\xc5\xe6")

CBattleAkhenaton::CBattleAkhenaton()
{
    m_savedGauge = 0;
    m_savedYaw = 0;
}

CBattleAkhenaton::~CBattleAkhenaton()
{
}

void CBattleAkhenaton::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleAkhenaton::StateStep(int state)
{
    switch (state) {
    case ENEMY_ATTACK:
        m_skillId = 32;
        m_useSkill = 1;
        ChangeState(ENEMY_RUSH2);
        break;
    case ENEMY_SKILL:
        m_hitImmuneTicks = 60;
        switch (m_skillId) {
        case 89:
            ChangeState(ENEMY_CAST);
            break;
        case 32:
            ChangeState(ENEMY_RUSH2);
            break;
        default:
            ChangeState(ENEMY_RUSH2);
        }
        break;
    case ENEMY_MAGIC:
        if (m_tick <= 1) {
            SpawnEffect(0x102);
            g_gameFrame->Message(this, 10, 50, 0, 0);
        }
        ChangeState(ENEMY_CAST3);
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST3:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            ChangeState(ENEMY_IDLE);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleAkhenaton::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    case 0x2712:
    case 0x2742:
    case 0x2748:
    case 0x274D:
        m_savedGauge = (int)m_gauge;
        m_savedYaw = (int)m_rot.y;
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
        if (!m_hitImmuneTicks) {
            m_gauge = m_savedGauge + 11;
        }
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
        m_rot.y = m_savedYaw;
        m_knockSpeed = m_knockSpeed / 3.0f;
        m_vel.y = 0.0f;
        m_inAir = 0;
        break;
    case 0x2749:
        if (IsOutOfAction()) {
            break;
        }
        break;
    default:
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
    }
}

void CBattleAkhenaton::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleStianAarstad (스티안_아쉬타드)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleStianAarstad, "\xbd\xba\xc6\xbc\xbe\xc8_\xbe\xc6\xbd\xac\xc5\xb8\xb5\xe5")

CBattleStianAarstad::CBattleStianAarstad()
{
    m_savedGauge = 0;
    m_savedYaw = 0;
}

CBattleStianAarstad::~CBattleStianAarstad()
{
}

void CBattleStianAarstad::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 4, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 4, 0);
        break;
    case 0x2756:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 4, 0);
        break;
    case 0x2757:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 4, 0);
        break;
    case ENEMY_RUSH3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH4:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST4:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 4, 0);
        break;
    case 0x275D:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST5:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 4, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleStianAarstad::StateStep(int state)
{
    CBattleActor* target;

    switch (state) {
    case ENEMY_IDLE:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_gauge >= 20.0f) {
            target = g_session.EnemyCounterTarget(m_slot);
            if (target) {
                m_target = target;
                ChangeState(ENEMY_ATTACK);
                m_gauge = m_gauge - 20.0f;
            }
        }
        break;
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 76:
            ChangeState(ENEMY_RUSH1);
            break;
        case 23:
            ChangeState(ENEMY_RUSH2);
            break;
        case 16:
            ChangeState(ENEMY_RUSH3);
            break;
        case 36:
            ChangeState(ENEMY_RUSH4);
            break;
        case 57:
            ChangeState(0x275D);
            break;
        default:
            ChangeState(0x275D);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.2f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(0x2756);
        break;
    case 0x2756:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.2f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(0x2757);
        break;
    case 0x2757:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.2f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH3:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST3);
        }
        break;
    case ENEMY_CAST3:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_hitKind = 2;
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH4:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST4);
        }
        break;
    case ENEMY_CAST4:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case 0x275D:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST5);
        }
        break;
    case ENEMY_CAST5:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleStianAarstad::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

void CBattleStianAarstad::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    case 0x2712:
    case 0x2742:
    case 0x2748:
    case 0x274D:
        m_savedGauge = (int)m_gauge;
        m_savedYaw = (int)m_rot.y;
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
        if (!m_hitImmuneTicks) {
            m_gauge = m_savedGauge + 11;
        }
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
        m_rot.y = m_savedYaw;
        m_knockSpeed = m_knockSpeed / 3.0f;
        m_vel.y = 0.0f;
        m_inAir = 0;
        break;
    case 0x2749:
        if (IsOutOfAction()) {
            break;
        }
        break;
    default:
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
    }
}

// ---------------------------------------------------------------------
// CBattleGrandeur (그랑데)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleGrandeur, "\xb1\xd7\xb6\xfb\xb5\xa5")

CBattleGrandeur::CBattleGrandeur()
{
    m_savedGauge = 0;
    m_savedYaw = 0;
}

CBattleGrandeur::~CBattleGrandeur()
{
}

void CBattleGrandeur::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    case ENEMY_RUSH3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    case ENEMY_RUSH4:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_CAST4:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    case 0x275D:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_CAST5:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleGrandeur::StateStep(int state)
{
    CBattleActor* target;

    switch (state) {
    case ENEMY_IDLE:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_gauge >= 20.0f) {
            target = g_session.EnemyCounterTarget(m_slot);
            if (target) {
                m_target = target;
                ChangeState(ENEMY_ATTACK);
                m_gauge = m_gauge - 20.0f;
            }
        }
        break;
    case ENEMY_APPROACH:
        ChangeState(ENEMY_ATTACK);
        break;
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 5:
            ChangeState(ENEMY_CAST);
            break;
        case 8:
            ChangeState(ENEMY_CAST2);
            break;
        case 21:
            ChangeState(ENEMY_CAST3);
            break;
        case 43:
            ChangeState(ENEMY_CAST4);
            break;
        case 89:
            ChangeState(ENEMY_CAST5);
            break;
        default:
            ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_IDLE);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_IDLE);
        }
        break;
    case ENEMY_RUSH3:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST3);
        }
        break;
    case ENEMY_CAST3:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_IDLE);
        }
        break;
    case ENEMY_RUSH4:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST4);
        }
        break;
    case ENEMY_CAST4:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_IDLE);
        }
        break;
    case ENEMY_CAST5:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleGrandeur::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

void CBattleGrandeur::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    case 0x2712:
    case 0x2742:
    case 0x2748:
    case 0x274D:
        m_savedGauge = (int)m_gauge;
        m_savedYaw = (int)m_rot.y;
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
        if (!m_hitImmuneTicks) {
            m_gauge = m_savedGauge + 11;
        }
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
        // BUG-BATTLE-017: Grandeur restores facing with + 11, turning 11 degrees on every hit.
        m_rot.y = (float)m_savedYaw;
        m_knockSpeed = m_knockSpeed / 3.0f;
        m_vel.y = 0.0f;
        m_inAir = 0;
        break;
    case 0x2749:
        if (IsOutOfAction()) {
            break;
        }
        break;
    default:
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
    }
}

// ---------------------------------------------------------------------
// CBattleChristianSchultz (크리스챤_슐츠)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleChristianSchultz, "\xc5\xa9\xb8\xae\xbd\xba\xc3\xae_\xbd\xb6\xc3\xf7")

CBattleChristianSchultz::CBattleChristianSchultz()
{
    m_savedGauge = 0;
    m_savedYaw = 0;
}

CBattleChristianSchultz::~CBattleChristianSchultz()
{
}

void CBattleChristianSchultz::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case 0x2756:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case 0x2757:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST4:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 4, 0);
        break;
    case 0x275D:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST5:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 4, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleChristianSchultz::StateStep(int state)
{
    CBattleActor* target;

    switch (state) {
    case ENEMY_IDLE:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_gauge >= 20.0f) {
            target = g_session.EnemyCounterTarget(m_slot);
            if (target) {
                m_target = target;
                ChangeState(ENEMY_ATTACK);
                m_gauge = m_gauge - 20.0f;
            }
        }
        break;
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 11:
            ChangeState(ENEMY_RUSH1);
            break;
        case 29:
            ChangeState(ENEMY_RUSH2);
            break;
        case 23:
            ChangeState(ENEMY_RUSH3);
            break;
        case 89:
            ChangeState(ENEMY_CAST4);
            break;
        case 64:
            ChangeState(0x275D);
            break;
        default:
            ChangeState(0x275D);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_hitKind = 1;
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH3:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST3);
        }
        break;
    case ENEMY_CAST3:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.2f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(0x2756);
        break;
    case 0x2756:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.2f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(0x2757);
        break;
    case 0x2757:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.2f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST4:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case 0x275D:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST5);
        }
        break;
    case ENEMY_CAST5:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleChristianSchultz::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

void CBattleChristianSchultz::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    case 0x2712:
    case 0x2742:
    case 0x2748:
    case 0x274D:
        m_savedGauge = (int)m_gauge;
        m_savedYaw = (int)m_rot.y;
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
        if (!m_hitImmuneTicks) {
            m_gauge = m_savedGauge + 11;
        }
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
        m_rot.y = m_savedYaw;
        m_knockSpeed = m_knockSpeed / 3.0f;
        m_vel.y = 0.0f;
        m_inAir = 0;
        break;
    case 0x2749:
        if (IsOutOfAction()) {
            break;
        }
        break;
    default:
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
    }
}

// ---------------------------------------------------------------------
// CBattleArbitersHeritage01 (아비터스_헤리티지_두목)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleArbitersHeritage01, "\xbe\xc6\xba\xf1\xc5\xcd\xbd\xba_\xc7\xec\xb8\xae\xc6\xbc\xc1\xf6_\xb5\xce\xb8\xf1")

CBattleArbitersHeritage01::CBattleArbitersHeritage01()
{
    m_savedGauge = 0;
    m_savedYaw = 0;
}

CBattleArbitersHeritage01::~CBattleArbitersHeritage01()
{
}

void CBattleArbitersHeritage01::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 16, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(16, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case 0x2756:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case 0x2757:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case 0x2758:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST4:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST5:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleArbitersHeritage01::StateStep(int state)
{
    CBattleActor* target;

    switch (state) {
    case ENEMY_IDLE:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_gauge >= 20.0f) {
            target = g_session.EnemyCounterTarget(m_slot);
            if (target) {
                m_target = target;
                ChangeState(ENEMY_ATTACK);
                m_gauge = m_gauge - 20.0f;
            }
        }
        break;
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 76:
            ChangeState(ENEMY_RUSH1);
            break;
        case 22:
            ChangeState(ENEMY_RUSH2);
            break;
        case 23:
            ChangeState(ENEMY_RUSH3);
            break;
        default:
            ChangeState(ENEMY_RUSH1);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.3f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(0x2756);
        break;
    case 0x2756:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            Walk(g_session.ScaleSpeed(0.3f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(0x2757);
        break;
    case 0x2757:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            Walk(g_session.ScaleSpeed(0.3f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(0x2758);
        break;
    case 0x2758:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            Walk(g_session.ScaleSpeed(0.3f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH3:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST3);
        }
        break;
    case ENEMY_CAST3:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.2f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_CAST4);
        break;
    case ENEMY_CAST4:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.2f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_CAST5);
        break;
    case ENEMY_CAST5:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.2f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleArbitersHeritage01::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

void CBattleArbitersHeritage01::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    case 0x2712:
    case 0x2742:
    case 0x2748:
    case 0x274D:
        m_savedGauge = (int)m_gauge;
        m_savedYaw = (int)m_rot.y;
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
        if (!m_hitImmuneTicks) {
            m_gauge = m_savedGauge + 11;
        }
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
        m_rot.y = m_savedYaw;
        m_knockSpeed = m_knockSpeed / 3.0f;
        m_vel.y = 0.0f;
        m_inAir = 0;
        break;
    case 0x2749:
        if (IsOutOfAction()) {
            break;
        }
        break;
    default:
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
    }
}

// ---------------------------------------------------------------------
// CBattleArbitersHeritage02 (아비터스_헤리티지_부하)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleArbitersHeritage02, "\xbe\xc6\xba\xf1\xc5\xcd\xbd\xba_\xc7\xec\xb8\xae\xc6\xbc\xc1\xf6_\xba\xce\xc7\xcf")

CBattleArbitersHeritage02::CBattleArbitersHeritage02()
{
}

CBattleArbitersHeritage02::~CBattleArbitersHeritage02()
{
}

void CBattleArbitersHeritage02::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 16, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(16, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case 0x2756:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case 0x2757:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case 0x2758:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST4:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST5:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleArbitersHeritage02::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 76:
            ChangeState(ENEMY_RUSH1);
            break;
        case 22:
            ChangeState(ENEMY_RUSH2);
            break;
        case 23:
            ChangeState(ENEMY_RUSH3);
            break;
        default:
            ChangeState(ENEMY_RUSH1);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.3f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(0x2756);
        break;
    case 0x2756:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.3f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(0x2757);
        break;
    case 0x2757:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.3f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(0x2758);
        break;
    case 0x2758:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.3f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH3:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST3);
        }
        break;
    case ENEMY_CAST3:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.2f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_CAST4);
        break;
    case ENEMY_CAST4:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.2f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_CAST5);
        break;
    case ENEMY_CAST5:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.2f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleArbitersHeritage02::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleArbitersHeritage03 (아비터스_헤리티지_환영)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleArbitersHeritage03, "\xbe\xc6\xba\xf1\xc5\xcd\xbd\xba_\xc7\xec\xb8\xae\xc6\xbc\xc1\xf6_\xc8\xaf\xbf\xb5")

CBattleArbitersHeritage03::CBattleArbitersHeritage03()
{
}

CBattleArbitersHeritage03::~CBattleArbitersHeritage03()
{
}

void CBattleArbitersHeritage03::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 16, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(16, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleArbitersHeritage03::StateStep(int state)
{
    switch (state) {
    default:
        return CBattleEnemy::StateStep(state);
    }
}

void CBattleArbitersHeritage03::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleShagrahMarklund (샤그라_마르크룬드)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleShagrahMarklund, "\xbb\xfe\xb1\xd7\xb6\xf3_\xb8\xb6\xb8\xa3\xc5\xa9\xb7\xe9\xb5\xe5")

CBattleShagrahMarklund::CBattleShagrahMarklund()
{
    m_savedGauge = 0;
    m_savedYaw = 0;
}

CBattleShagrahMarklund::~CBattleShagrahMarklund()
{
}

void CBattleShagrahMarklund::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST4:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleShagrahMarklund::StateStep(int state)
{
    CBattleActor* target;

    switch (state) {
    case ENEMY_IDLE:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_gauge >= 20.0f) {
            target = g_session.EnemyCounterTarget(m_slot);
            if (target) {
                m_target = target;
                ChangeState(ENEMY_ATTACK);
                m_gauge = m_gauge - 20.0f;
            }
        }
        break;
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 11:
            ChangeState(ENEMY_RUSH1);
            break;
        case 74:
            ChangeState(ENEMY_CAST2);
            break;
        case 82:
            ChangeState(ENEMY_RUSH3);
            break;
        default:
            ChangeState(ENEMY_RUSH1);
        }
        break;
    case ENEMY_MAGIC:
        if (m_tick <= 1) {
            SpawnEffect(0x102);
            g_gameFrame->Message(this, 10, 50, 0, 0);
        }
        ChangeState(ENEMY_CAST4);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            m_hitKind = 1;
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH3:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST3);
        }
        break;
    case ENEMY_CAST3:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST4:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            ChangeState(ENEMY_IDLE);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleShagrahMarklund::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

void CBattleShagrahMarklund::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    case 0x2712:
    case 0x2742:
    case 0x2748:
    case 0x274D:
        m_savedGauge = (int)m_gauge;
        m_savedYaw = (int)m_rot.y;
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
        if (!m_hitImmuneTicks) {
            m_gauge = m_savedGauge + 11;
        }
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
        m_rot.y = m_savedYaw;
        m_knockSpeed = m_knockSpeed / 3.0f;
        m_vel.y = 0.0f;
        m_inAir = 0;
        break;
    case 0x2749:
        if (IsOutOfAction()) {
            break;
        }
        break;
    default:
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
    }
}

// ---------------------------------------------------------------------
// CBattleVintersorg (빈테르쇠르그)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleVintersorg, "\xba\xf3\xc5\xd7\xb8\xa3\xbc\xe8\xb8\xa3\xb1\xd7")

CBattleVintersorg::CBattleVintersorg()
{
    m_savedGauge = 0;
    m_savedYaw = 0;
}

CBattleVintersorg::~CBattleVintersorg()
{
}

void CBattleVintersorg::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(16, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case 0x2756:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        m_inAir = 1;
        m_vel.y = -2.5f;
        break;
    case ENEMY_RUSH3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH4:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST4:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST5:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleVintersorg::StateStep(int state)
{
    CBattleActor* target;

    switch (state) {
    case ENEMY_IDLE:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_gauge >= 20.0f) {
            target = g_session.EnemyCounterTarget(m_slot);
            if (target) {
                m_target = target;
                ChangeState(ENEMY_ATTACK);
                m_gauge = m_gauge - 20.0f;
            }
        }
        break;
    case ENEMY_ATTACK:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        Walk(g_session.ScaleSpeed(0.2f, m_slot, m_isParty));
        if (PollAttackFrame())
            g_session.Swing(m_slot, m_isParty, 1.0f);
        if (m_animDone)
            ChangeState(ENEMY_STEP_BACK);
        break;
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 22:
            ChangeState(ENEMY_RUSH1);
            break;
        case 16:
            ChangeState(ENEMY_RUSH2);
            break;
        case 19:
            ChangeState(ENEMY_RUSH3);
            break;
        case 11:
            ChangeState(ENEMY_RUSH4);
            break;
        case 41:
            ChangeState(ENEMY_CAST5);
            break;
        default:
            ChangeState(ENEMY_RUSH1);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.3f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            m_hitKind = 1;
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(0x2756);
        break;
    case 0x2756:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            Walk(g_session.ScaleSpeed(0.3f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            m_hitKind = 2;
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= 20.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            m_hitKind = 2;
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH3:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST3);
        }
        break;
    case ENEMY_CAST3:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH4:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST4);
        }
        break;
    case ENEMY_CAST4:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST5:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_IDLE);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleVintersorg::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

void CBattleVintersorg::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    case 0x2712:
    case 0x2742:
    case 0x2748:
    case 0x274D:
        m_savedGauge = (int)m_gauge;
        m_savedYaw = (int)m_rot.y;
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
        if (!m_hitImmuneTicks) {
            m_gauge = m_savedGauge + 11;
        }
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
        m_rot.y = m_savedYaw;
        m_knockSpeed = m_knockSpeed / 3.0f;
        m_vel.y = 0.0f;
        m_inAir = 0;
        break;
    case 0x2749:
        if (IsOutOfAction()) {
            break;
        }
        break;
    default:
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
    }
}

// ---------------------------------------------------------------------
// CBattleNagashAarseth (나가쉬_아르세스)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleNagashAarseth, "\xb3\xaa\xb0\xa1\xbd\xac_\xbe\xc6\xb8\xa3\xbc\xbc\xbd\xba")

CBattleNagashAarseth::CBattleNagashAarseth()
{
    m_savedGauge = 0;
    m_savedYaw = 0;
}

CBattleNagashAarseth::~CBattleNagashAarseth()
{
}

void CBattleNagashAarseth::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xc0\xce\xb0\xa3\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb5\xb6\xbc\xf6\xbe\xe0\xbf\xd5_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xc0\xce\xb0\xa3\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb5\xb6\xbc\xf6\xbe\xe0\xbf\xd5_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\ingnbr\\jutu\\dksudoki_spsu.act";
        m_sprName = "monstr\\ingnbr\\jutu\\dksudoki_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xc0\xce\xb0\xa3\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb5\xb6\xbc\xf6\xbe\xe0\xbf\xd5_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xc0\xce\xb0\xa3\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb5\xb6\xbc\xf6\xbe\xe0\xbf\xd5_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\ingnbr\\jutu\\dksudoki_spsu.act";
        m_sprName = "monstr\\ingnbr\\jutu\\dksudoki_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case ENEMY_RUSH3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST3:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xc0\xce\xb0\xa3\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb5\xb6\xbc\xf6\xbe\xe0\xbf\xd5_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xc0\xce\xb0\xa3\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb5\xb6\xbc\xf6\xbe\xe0\xbf\xd5_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\ingnbr\\jutu\\dksudoki_spsu.act";
        m_sprName = "monstr\\ingnbr\\jutu\\dksudoki_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case ENEMY_CAST4:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xc0\xce\xb0\xa3\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb5\xb6\xbc\xf6\xbe\xe0\xbf\xd5_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xc0\xce\xb0\xa3\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb5\xb6\xbc\xf6\xbe\xe0\xbf\xd5_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\ingnbr\\jutu\\dksudoki_spsu.act";
        m_sprName = "monstr\\ingnbr\\jutu\\dksudoki_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleNagashAarseth::StateStep(int state)
{
    CBattleActor* target;

    switch (state) {
    case ENEMY_ATTACK:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        Walk(g_session.ScaleSpeed(0.2f, m_slot, m_isParty));
        if (PollAttackFrame())
            g_session.Swing(m_slot, m_isParty, 1.0f);
        if (m_animDone)
            ChangeState(ENEMY_STEP_BACK);
        break;
    case ENEMY_IDLE:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_gauge >= 20.0f) {
            target = g_session.EnemyCounterTarget(m_slot);
            if (target) {
                m_target = target;
                ChangeState(ENEMY_ATTACK);
                m_gauge = m_gauge - 20.0f;
            }
        }
        break;
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 38:
            ChangeState(ENEMY_RUSH1);
            break;
        case 37:
            ChangeState(ENEMY_RUSH2);
            break;
        case 3:
            ChangeState(ENEMY_RUSH3);
            break;
        case 89:
            ChangeState(ENEMY_CAST4);
            break;
        default:
            ChangeState(ENEMY_RUSH1);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH3:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST3);
        }
        break;
    case ENEMY_CAST3:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST4:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleNagashAarseth::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

void CBattleNagashAarseth::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    case 0x2712:
    case 0x2742:
    case 0x2748:
    case 0x274D:
        m_savedGauge = (int)m_gauge;
        m_savedYaw = (int)m_rot.y;
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
        if (!m_hitImmuneTicks) {
            m_gauge = m_savedGauge + 11;
        }
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
        m_rot.y = m_savedYaw;
        m_knockSpeed = m_knockSpeed / 3.0f;
        m_vel.y = 0.0f;
        m_inAir = 0;
        break;
    case 0x2749:
        if (IsOutOfAction()) {
            break;
        }
        break;
    default:
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
    }
}

// ---------------------------------------------------------------------
// CBattleDanielFredriksson (다니엘_후레드릭손)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleDanielFredriksson, "\xb4\xd9\xb4\xcf\xbf\xa4_\xc8\xc4\xb7\xb9\xb5\xe5\xb8\xaf\xbc\xd5")

CBattleDanielFredriksson::CBattleDanielFredriksson()
{
    m_savedGauge = 0;
    m_savedYaw = 0;
}

CBattleDanielFredriksson::~CBattleDanielFredriksson()
{
}

void CBattleDanielFredriksson::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 4, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 4, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 4, 0);
        break;
    case ENEMY_RUSH3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 4, 2);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 4, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleDanielFredriksson::StateStep(int state)
{
    CBattleActor* target;

    switch (state) {
    case ENEMY_IDLE:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_gauge >= 20.0f) {
            target = g_session.EnemyCounterTarget(m_slot);
            if (target) {
                m_target = target;
                ChangeState(ENEMY_ATTACK);
                m_gauge = m_gauge - 20.0f;
            }
        }
        break;
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 27:
            ChangeState(ENEMY_RUSH1);
            break;
        case 30:
            ChangeState(ENEMY_RUSH2);
            break;
        case 68:
            ChangeState(ENEMY_RUSH3);
            break;
        default:
            ChangeState(ENEMY_RUSH3);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (m_tick <= 1) {
            SpawnEffect(0xE2);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (m_tick <= 1) {
            SpawnEffect(0xE2);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_hitKind = 1;
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH3:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (m_tick <= 1) {
            SpawnEffect(0xE2);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(1.05f, m_slot, m_isParty));
            if (!(m_tick % 4)) {
                int i;
                CBattleActor* saved = m_target;
                for (i = 0; i < g_session.m_battlePartyCount; i++) {
                    if (g_session.m_chars[g_session.m_party[i]].m_battleObj) {
                        CBattleActor* fighter = g_session.m_chars[g_session.m_party[i]].m_battleObj;
                        if (fighter && Distance2d(fighter->m_pos.x, fighter->m_pos.z) < 15.0f) {
                            m_hitKind = 2;
                            m_target = fighter;
                            if (m_useSkill) {
                                g_session.CastSkill(m_slot, m_isParty);
                            } else {
                                g_session.CastMagic(m_slot, m_isParty);
                            }
                        }
                    }
                }
                m_target = saved;
            }
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 20.0f)
                ChangeState(ENEMY_CAST3);
        }
        break;
    case ENEMY_CAST3:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (m_tick == 1) {
            m_hitKind = 2;
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (!m_tick)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        Walk(g_session.ScaleSpeed(1.05f, m_slot, m_isParty));
        if (m_tick > 60) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_IDLE);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleDanielFredriksson::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

void CBattleDanielFredriksson::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    case 0x2712:
    case 0x2742:
    case 0x2748:
    case 0x274D:
        m_savedGauge = (int)m_gauge;
        m_savedYaw = (int)m_rot.y;
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
        if (!m_hitImmuneTicks) {
            m_gauge = m_savedGauge + 11;
        }
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
        m_rot.y = m_savedYaw;
        m_knockSpeed = m_knockSpeed / 3.0f;
        m_vel.y = 0.0f;
        m_inAir = 0;
        break;
    case 0x2749:
        if (IsOutOfAction()) {
            break;
        }
        break;
    default:
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
    }
}

// ---------------------------------------------------------------------
// CBattleEmpenzaRammstein (엠펜저_람스타인)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleEmpenzaRammstein, "\xbf\xa5\xc6\xe6\xc0\xfa_\xb6\xf7\xbd\xba\xc5\xb8\xc0\xce")

CBattleEmpenzaRammstein::CBattleEmpenzaRammstein()
{
    m_savedGauge = 0;
    m_savedYaw = 0;
}

CBattleEmpenzaRammstein::~CBattleEmpenzaRammstein()
{
}

void CBattleEmpenzaRammstein::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleEmpenzaRammstein::StateStep(int state)
{
    CBattleActor* target;

    switch (state) {
    case ENEMY_IDLE:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_gauge >= 20.0f) {
            target = g_session.EnemyCounterTarget(m_slot);
            if (target) {
                m_target = target;
                ChangeState(ENEMY_ATTACK);
                m_gauge = m_gauge - 20.0f;
            }
        }
        break;
    case ENEMY_SKILL:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        switch (m_skillId) {
        case 62:
            ChangeState(ENEMY_CAST);
            break;
        case 94:
            ChangeState(ENEMY_CAST2);
            break;
        case 45:
            ChangeState(ENEMY_CAST2);
            break;
        default:
            ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST2:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST3:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleEmpenzaRammstein::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

void CBattleEmpenzaRammstein::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    case 0x2712:
    case 0x2742:
    case 0x2748:
    case 0x274D:
        m_savedGauge = (int)m_gauge;
        m_savedYaw = (int)m_rot.y;
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
        if (!m_hitImmuneTicks) {
            m_gauge = m_savedGauge + 11;
        }
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
        m_rot.y = m_savedYaw;
        m_knockSpeed = m_knockSpeed / 3.0f;
        m_vel.y = 0.0f;
        m_inAir = 0;
        break;
    case 0x2749:
        if (IsOutOfAction()) {
            break;
        }
        break;
    default:
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
    }
}

// ---------------------------------------------------------------------
// CBattleAronemile (아론_에밀)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleAronemile, "\xbe\xc6\xb7\xd0_\xbf\xa1\xb9\xd0")

CBattleAronemile::CBattleAronemile()
{
    m_savedGauge = 0;
    m_savedYaw = 0;
}

CBattleAronemile::~CBattleAronemile()
{
}

void CBattleAronemile::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 2, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleAronemile::StateStep(int state)
{

    switch (state) {
    case ENEMY_IDLE:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_gauge >= 20.0f) {
            CBattleActor* foe = g_session.NearestPartyFighter(m_slot, 0);
            if (foe) {
                float limit = 12.0f;
                CBattleActor* actor = g_session.m_enemies[m_slot].m_battleObj;
                float dist = actor->Distance2d(foe->m_pos.x, foe->m_pos.z);
                if (dist < limit && foe->m_state != ENEMY_DYING && foe->m_state != 0x272B && foe->m_state != ENEMY_GONE) {
                    m_target = foe;
                    ChangeState(ENEMY_ATTACK);
                    m_gauge = m_gauge - 20.0f;
                }
            }
        }
        break;
    case ENEMY_SKILL:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        ChangeState(ENEMY_CAST);
        break;
    case ENEMY_CAST:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_hitKind = 2;
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleAronemile::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

void CBattleAronemile::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    case 0x2712:
    case 0x2742:
    case 0x2748:
    case 0x274D:
        m_savedGauge = (int)m_gauge;
        m_savedYaw = (int)m_rot.y;
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
        if (!m_hitImmuneTicks) {
            m_gauge = m_savedGauge + 11;
        }
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
        m_rot.y = m_savedYaw;
        m_knockSpeed = m_knockSpeed / 3.0f;
        m_vel.y = 0.0f;
        m_inAir = 0;
        break;
    case 0x2749:
        if (IsOutOfAction()) {
            break;
        }
        break;
    default:
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
    }
}

// ---------------------------------------------------------------------
// CBattleCuscoemile (쿠스코_에밀)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleCuscoemile, "\xc4\xed\xbd\xba\xc4\xda_\xbf\xa1\xb9\xd0")

CBattleCuscoemile::CBattleCuscoemile()
{
    m_savedGauge = 0;
    m_savedYaw = 0;
}

CBattleCuscoemile::~CBattleCuscoemile()
{
}

void CBattleCuscoemile::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(16, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 2, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 4, 0);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 4, 0);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 4, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleCuscoemile::StateStep(int state)
{
    CBattleActor* target;

    switch (state) {
    case ENEMY_IDLE:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_gauge >= 20.0f) {
            target = g_session.EnemyCounterTarget(m_slot);
            if (target) {
                m_target = target;
                ChangeState(ENEMY_ATTACK);
                m_gauge = m_gauge - 20.0f;
            }
        }
        break;
    case ENEMY_SKILL:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        switch (m_skillId) {
        case 89:
            ChangeState(ENEMY_CAST);
            break;
        case 47:
            ChangeState(ENEMY_CAST2);
            break;
        case 48:
            ChangeState(ENEMY_CAST3);
            break;
        default:
            ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        m_hitImmuneTicks = 3;
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            ChangeState(ENEMY_IDLE);
        }
        break;
    case ENEMY_CAST2:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        m_hitImmuneTicks = 3;
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            ChangeState(ENEMY_IDLE);
        }
        break;
    case ENEMY_CAST3:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        m_hitImmuneTicks = 3;
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            ChangeState(ENEMY_IDLE);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleCuscoemile::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

void CBattleCuscoemile::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    case 0x2712:
    case 0x2742:
    case 0x2748:
    case 0x274D:
        m_savedGauge = (int)m_gauge;
        m_savedYaw = (int)m_rot.y;
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
        if (!m_hitImmuneTicks) {
            m_gauge = m_savedGauge + 11;
        }
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
        m_rot.y = m_savedYaw;
        m_knockSpeed = m_knockSpeed / 3.0f;
        m_vel.y = 0.0f;
        m_inAir = 0;
        break;
    case 0x2749:
        if (IsOutOfAction()) {
            break;
        }
        break;
    default:
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
    }
}

// ---------------------------------------------------------------------
// CBattleElizabethBathory (엘리자베스_바소리)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleElizabethBathory, "\xbf\xa4\xb8\xae\xc0\xda\xba\xa3\xbd\xba_\xb9\xd9\xbc\xd2\xb8\xae")

CBattleElizabethBathory::CBattleElizabethBathory()
{
    m_savedGauge = 0;
    m_savedYaw = 0;
}

CBattleElizabethBathory::~CBattleElizabethBathory()
{
}

void CBattleElizabethBathory::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 4, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 4, 0);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 4, 0);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 4, 0);
        break;
    case ENEMY_CAST4:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 4, 0);
        break;
    case ENEMY_CAST5:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 4, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleElizabethBathory::StateStep(int state)
{
    CBattleActor* target;

    switch (state) {
    case ENEMY_IDLE:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_gauge >= 20.0f) {
            target = g_session.EnemyCounterTarget(m_slot);
            if (target) {
                m_target = target;
                ChangeState(ENEMY_ATTACK);
                m_gauge = m_gauge - 20.0f;
            }
        }
        break;
    case ENEMY_ATTACK:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (PollAttackFrame())
            g_session.Swing(m_slot, m_isParty, 1.0f);
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_SKILL:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        switch (m_skillId) {
        case 45:
            ChangeState(ENEMY_CAST);
            break;
        case 90:
            ChangeState(ENEMY_CAST2);
            break;
        case 62:
            ChangeState(ENEMY_CAST3);
            break;
        case 66:
            ChangeState(ENEMY_CAST5);
            break;
        default:
            ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_MAGIC:
        if (m_tick <= 1) {
            SpawnEffect(0xD2);
            g_gameFrame->Message(this, 10, 50, 0, 0);
        }
        ChangeState(ENEMY_CAST4);
        break;
    case ENEMY_CAST:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        m_hitImmuneTicks = 3;
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_CAST2:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_CAST3:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_CAST4:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_CAST5:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleElizabethBathory::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

void CBattleElizabethBathory::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    case 0x2712:
    case 0x2742:
    case 0x2748:
    case 0x274D:
        m_savedGauge = (int)m_gauge;
        m_savedYaw = (int)m_rot.y;
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
        if (!m_hitImmuneTicks) {
            m_gauge = m_savedGauge + 15;
        }
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
        m_rot.y = m_savedYaw;
        m_knockSpeed = m_knockSpeed / 3.0f;
        m_vel.y = 0.0f;
        m_inAir = 0;
        break;
    case 0x2749:
        if (IsOutOfAction()) {
            break;
        }
        break;
    default:
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
    }
}

// ---------------------------------------------------------------------
// CBattleBehrman (베어먼)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleBehrman, "\xba\xa3\xbe\xee\xb8\xd5")

CBattleBehrman::CBattleBehrman()
{
    m_savedGauge = 0;
    m_savedYaw = 0;
}

CBattleBehrman::~CBattleBehrman()
{
}

void CBattleBehrman::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH4:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST4:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleBehrman::StateStep(int state)
{

    switch (state) {
    case ENEMY_IDLE:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_gauge >= 20.0f) {
            CBattleActor* foe = g_session.NearestPartyFighter(m_slot, 0);
            if (foe) {
                float limit = 8.0f;
                CBattleActor* actor = g_session.m_enemies[m_slot].m_battleObj;
                float dist = actor->Distance2d(foe->m_pos.x, foe->m_pos.z);
                if (dist < limit && foe->m_state != ENEMY_DYING && foe->m_state != 0x272B && foe->m_state != ENEMY_GONE) {
                    m_target = foe;
                    ChangeState(ENEMY_ATTACK);
                    m_gauge = m_gauge - 20.0f;
                }
            }
        }
        break;
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 89:
            ChangeState(ENEMY_CAST2);
            break;
        case 82:
            ChangeState(ENEMY_RUSH4);
            break;
        default:
            ChangeState(ENEMY_RUSH4);
        }
        break;
    case ENEMY_MAGIC:
        if (m_tick <= 1) {
            SpawnEffect(0xE3);
            g_gameFrame->Message(this, 10, 50, 0, 0);
        }
        ChangeState(ENEMY_CAST);
        break;
    case ENEMY_CAST:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_RUSH4:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST4);
        }
        break;
    case ENEMY_CAST4:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleBehrman::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

void CBattleBehrman::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    case 0x2712:
    case 0x2742:
    case 0x2748:
    case 0x274D:
        m_savedGauge = (int)m_gauge;
        m_savedYaw = (int)m_rot.y;
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
        if (!m_hitImmuneTicks) {
            m_gauge = m_savedGauge + 11;
        }
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
        m_rot.y = m_savedYaw;
        m_knockSpeed = m_knockSpeed / 3.0f;
        m_vel.y = 0.0f;
        m_inAir = 0;
        break;
    case 0x2749:
        if (IsOutOfAction()) {
            break;
        }
        break;
    default:
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
    }
}

// ---------------------------------------------------------------------
// CBattleAxelrudipell (악셀_루디_펠)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleAxelrudipell, "\xbe\xc7\xbc\xbf_\xb7\xe7\xb5\xf0_\xc6\xe7")

CBattleAxelrudipell::CBattleAxelrudipell()
{
    m_savedGauge = 0;
    m_savedYaw = 0;
}

CBattleAxelrudipell::~CBattleAxelrudipell()
{
}

void CBattleAxelrudipell::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        m_inAir = 1;
        m_vel.y = -2.5f;
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH4:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST4:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST5:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleAxelrudipell::StateStep(int state)
{
    CBattleActor* target;

    switch (state) {
    case ENEMY_IDLE:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_gauge >= 20.0f) {
            target = g_session.EnemyCounterTarget(m_slot);
            if (target) {
                m_target = target;
                ChangeState(ENEMY_ATTACK);
                m_gauge = m_gauge - 20.0f;
            }
        }
        break;
    case ENEMY_APPROACH:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= 15.0f)
                ChangeState(ENEMY_ATTACK);
        }
        break;
    case ENEMY_ATTACK:
        if (m_tick <= 1)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
        if (PollAttackFrame())
            g_session.Swing(m_slot, m_isParty, 1.0f);
        if (m_animDone)
            ChangeState(ENEMY_STEP_BACK);
        break;
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 25:
            ChangeState(ENEMY_RUSH1);
            break;
        case 27:
            ChangeState(ENEMY_RUSH2);
            break;
        case 13:
            ChangeState(ENEMY_RUSH3);
            break;
        case 16:
            ChangeState(ENEMY_RUSH4);
            break;
        case 89:
            ChangeState(ENEMY_CAST5);
            break;
        default:
            ChangeState(ENEMY_RUSH1);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH3:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST3);
        }
        break;
    case ENEMY_CAST3:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH4:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST4);
        }
        break;
    case ENEMY_CAST4:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_hitKind = 2;
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST5:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleAxelrudipell::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

void CBattleAxelrudipell::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    case 0x2712:
    case 0x2742:
    case 0x2748:
    case 0x274D:
        m_savedGauge = (int)m_gauge;
        m_savedYaw = (int)m_rot.y;
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
        if (!m_hitImmuneTicks) {
            m_gauge = m_savedGauge + 11;
        }
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
        m_rot.y = m_savedYaw;
        m_knockSpeed = m_knockSpeed / 3.0f;
        m_vel.y = 0.0f;
        m_inAir = 0;
        break;
    case 0x2749:
        if (IsOutOfAction()) {
            break;
        }
        break;
    default:
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
    }
}

// ---------------------------------------------------------------------
// CBattleOldMan1 (노인1)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleOldMan1, "\xb3\xeb\xc0\xce" "1")

CBattleOldMan1::CBattleOldMan1()
{
    m_savedGauge = 0;
    m_savedYaw = 0;
}

CBattleOldMan1::~CBattleOldMan1()
{
}

void CBattleOldMan1::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(16, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleOldMan1::StateStep(int state)
{
    CBattleActor* target;

    switch (state) {
    case ENEMY_IDLE:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_gauge >= 20.0f) {
            target = g_session.EnemyCounterTarget(m_slot);
            if (target) {
                m_target = target;
                ChangeState(ENEMY_ATTACK);
                m_gauge = m_gauge - 20.0f;
            }
        }
        break;
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_MAGIC:
        if (m_tick <= 1) {
            SpawnEffect(0xE3);
            g_gameFrame->Message(this, 10, 50, 0, 0);
        }
        ChangeState(ENEMY_CAST2);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST2:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleOldMan1::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

void CBattleOldMan1::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    case 0x2712:
    case 0x2742:
    case 0x2748:
    case 0x274D:
        m_savedGauge = (int)m_gauge;
        m_savedYaw = (int)m_rot.y;
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
        if (!m_hitImmuneTicks) {
            m_gauge = m_savedGauge + 11;
        }
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
        m_rot.y = m_savedYaw;
        m_knockSpeed = m_knockSpeed / 3.0f;
        m_vel.y = 0.0f;
        m_inAir = 0;
        break;
    case 0x2749:
        if (IsOutOfAction()) {
            break;
        }
        break;
    default:
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
    }
}

// ---------------------------------------------------------------------
// CBattleOldMan2 (노인2)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleOldMan2, "\xb3\xeb\xc0\xce" "2")

CBattleOldMan2::CBattleOldMan2()
{
    m_savedGauge = 0;
    m_savedYaw = 0;
}

CBattleOldMan2::~CBattleOldMan2()
{
}

void CBattleOldMan2::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(16, 8, 0);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleOldMan2::StateStep(int state)
{
    CBattleActor* target;

    switch (state) {
    case ENEMY_IDLE:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_gauge >= 20.0f) {
            target = g_session.EnemyCounterTarget(m_slot);
            if (target) {
                m_target = target;
                ChangeState(ENEMY_ATTACK);
                m_gauge = m_gauge - 20.0f;
            }
        }
        break;
    case ENEMY_SKILL:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        switch (m_skillId) {
        case 89:
            ChangeState(ENEMY_CAST);
            break;
        case 92:
            ChangeState(ENEMY_CAST3);
            break;
        default:
            ChangeState(ENEMY_CAST3);
        }
        break;
    case ENEMY_MAGIC:
        if (m_tick <= 1) {
            SpawnEffect(0xF1);
            g_gameFrame->Message(this, 10, 50, 0, 0);
        }
        ChangeState(ENEMY_CAST2);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 10.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        SetAfterimage(1, 20, 0xFF8080FF);
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST2:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_CAST3:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleOldMan2::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

void CBattleOldMan2::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    case 0x2712:
    case 0x2742:
    case 0x2748:
    case 0x274D:
        m_savedGauge = (int)m_gauge;
        m_savedYaw = (int)m_rot.y;
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
        if (!m_hitImmuneTicks) {
            m_gauge = m_savedGauge + 11;
        }
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
        m_rot.y = m_savedYaw;
        m_knockSpeed = m_knockSpeed / 3.0f;
        m_vel.y = 0.0f;
        m_inAir = 0;
        break;
    case 0x2749:
        if (IsOutOfAction()) {
            break;
        }
        break;
    default:
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
    }
}

// ---------------------------------------------------------------------
// CBattleOldMan3 (노인3)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleOldMan3, "\xb3\xeb\xc0\xce" "3")

CBattleOldMan3::CBattleOldMan3()
{
    m_savedGauge = 0;
    m_savedYaw = 0;
}

CBattleOldMan3::~CBattleOldMan3()
{
}

void CBattleOldMan3::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(16, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleOldMan3::StateStep(int state)
{
    CBattleActor* target;

    switch (state) {
    case ENEMY_IDLE:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_gauge >= 20.0f) {
            target = g_session.EnemyCounterTarget(m_slot);
            if (target) {
                m_target = target;
                ChangeState(ENEMY_ATTACK);
                m_gauge = m_gauge - 20.0f;
            }
        }
        break;
    case ENEMY_MAGIC:
        if (m_tick <= 1) {
            SpawnEffect(0x102);
            g_gameFrame->Message(this, 10, 50, 0, 0);
        }
        ChangeState(ENEMY_CAST);
        break;
    case ENEMY_CAST:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleOldMan3::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

void CBattleOldMan3::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    case 0x2712:
    case 0x2742:
    case 0x2748:
    case 0x274D:
        m_savedGauge = (int)m_gauge;
        m_savedYaw = (int)m_rot.y;
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
        if (!m_hitImmuneTicks) {
            m_gauge = m_savedGauge + 11;
        }
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
        m_rot.y = m_savedYaw;
        m_knockSpeed = m_knockSpeed / 3.0f;
        m_vel.y = 0.0f;
        m_inAir = 0;
        break;
    case 0x2749:
        if (IsOutOfAction()) {
            break;
        }
        break;
    default:
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
    }
}

// ---------------------------------------------------------------------
// CBattleOldMan4 (노인4)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleOldMan4, "\xb3\xeb\xc0\xce" "4")

CBattleOldMan4::CBattleOldMan4()
{
    m_savedGauge = 0;
    m_savedYaw = 0;
}

CBattleOldMan4::~CBattleOldMan4()
{
}

void CBattleOldMan4::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(16, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleOldMan4::StateStep(int state)
{
    CBattleActor* target;

    switch (state) {
    case ENEMY_IDLE:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_gauge >= 20.0f) {
            target = g_session.EnemyCounterTarget(m_slot);
            if (target) {
                m_target = target;
                ChangeState(ENEMY_ATTACK);
                m_gauge = m_gauge - 20.0f;
            }
        }
        break;
    case ENEMY_MAGIC:
        if (m_tick <= 1) {
            SpawnEffect(0xD2);
            g_gameFrame->Message(this, 10, 50, 0, 0);
        }
        ChangeState(ENEMY_CAST);
        break;
    case ENEMY_CAST:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleOldMan4::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

void CBattleOldMan4::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    case 0x2712:
    case 0x2742:
    case 0x2748:
    case 0x274D:
        m_savedGauge = (int)m_gauge;
        m_savedYaw = (int)m_rot.y;
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
        if (!m_hitImmuneTicks) {
            m_gauge = m_savedGauge + 11;
        }
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
        m_rot.y = m_savedYaw;
        m_knockSpeed = m_knockSpeed / 3.0f;
        m_vel.y = 0.0f;
        m_inAir = 0;
        break;
    case 0x2749:
        if (IsOutOfAction()) {
            break;
        }
        break;
    default:
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
    }
}

// ---------------------------------------------------------------------
// CBattleOldMan5 (노인5)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleOldMan5, "\xb3\xeb\xc0\xce" "5")

CBattleOldMan5::CBattleOldMan5()
{
    m_savedGauge = 0;
    m_savedYaw = 0;
}

CBattleOldMan5::~CBattleOldMan5()
{
}

void CBattleOldMan5::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH4:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST4:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleOldMan5::StateStep(int state)
{
    CBattleActor* target;

    switch (state) {
    case ENEMY_IDLE:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_gauge >= 20.0f) {
            target = g_session.EnemyCounterTarget(m_slot);
            if (target) {
                m_target = target;
                ChangeState(ENEMY_ATTACK);
                m_gauge = m_gauge - 20.0f;
            }
        }
        break;
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 36:
            ChangeState(ENEMY_RUSH1);
            break;
        case 37:
            ChangeState(ENEMY_RUSH2);
            break;
        case 34:
            ChangeState(ENEMY_RUSH3);
            break;
        case 35:
            ChangeState(ENEMY_RUSH4);
            break;
        default:
            ChangeState(ENEMY_RUSH4);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH3:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST3);
        }
        break;
    case ENEMY_CAST3:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH4:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST4);
        }
        break;
    case ENEMY_CAST4:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleOldMan5::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

void CBattleOldMan5::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    case 0x2712:
    case 0x2742:
    case 0x2748:
    case 0x274D:
        m_savedGauge = (int)m_gauge;
        m_savedYaw = (int)m_rot.y;
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
        if (!m_hitImmuneTicks) {
            m_gauge = m_savedGauge + 11;
        }
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
        m_rot.y = m_savedYaw;
        m_knockSpeed = m_knockSpeed / 3.0f;
        m_vel.y = 0.0f;
        m_inAir = 0;
        break;
    case 0x2749:
        if (IsOutOfAction()) {
            break;
        }
        break;
    default:
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
    }
}

// ---------------------------------------------------------------------
// CBattleOldMan6 (노인6)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleOldMan6, "\xb3\xeb\xc0\xce" "6")

CBattleOldMan6::CBattleOldMan6()
{
    m_savedGauge = 0;
    m_savedYaw = 0;
}

CBattleOldMan6::~CBattleOldMan6()
{
}

void CBattleOldMan6::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleOldMan6::StateStep(int state)
{
    CBattleActor* target;

    switch (state) {
    case ENEMY_IDLE:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_gauge >= 20.0f) {
            target = g_session.EnemyCounterTarget(m_slot);
            if (target) {
                m_target = target;
                ChangeState(ENEMY_ATTACK);
                m_gauge = m_gauge - 20.0f;
            }
        }
        break;
    case ENEMY_SKILL:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        ChangeState(ENEMY_CAST);
        break;
    case ENEMY_CAST:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleOldMan6::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

void CBattleOldMan6::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    case 0x2712:
    case 0x2742:
    case 0x2748:
    case 0x274D:
        m_savedGauge = (int)m_gauge;
        m_savedYaw = (int)m_rot.y;
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
        if (!m_hitImmuneTicks) {
            m_gauge = m_savedGauge + 11;
        }
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
        m_rot.y = m_savedYaw;
        m_knockSpeed = m_knockSpeed / 3.0f;
        m_vel.y = 0.0f;
        m_inAir = 0;
        break;
    case 0x2749:
        if (IsOutOfAction()) {
            break;
        }
        break;
    default:
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
    }
}

// ---------------------------------------------------------------------
// CBattleLeighrantz (레이그란츠)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleLeighrantz, "\xb7\xb9\xc0\xcc\xb1\xd7\xb6\xf5\xc3\xf7")

CBattleLeighrantz::CBattleLeighrantz()
{
    m_savedGauge = 0;
    m_savedYaw = 0;
}

CBattleLeighrantz::~CBattleLeighrantz()
{
}

void CBattleLeighrantz::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 16, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(16, 8, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleLeighrantz::StateStep(int state)
{
    CBattleActor* target;

    switch (state) {
    case ENEMY_IDLE:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_gauge >= 20.0f) {
            target = g_session.EnemyCounterTarget(m_slot);
            if (target) {
                m_target = target;
                ChangeState(ENEMY_ATTACK);
                m_gauge = m_gauge - 20.0f;
            }
        }
        break;
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 90:
            ChangeState(ENEMY_RUSH1);
            break;
        case 27:
            ChangeState(ENEMY_RUSH2);
            break;
        default:
            ChangeState(ENEMY_RUSH2);
        }
        break;
    case ENEMY_MAGIC:
        switch (m_skillId) {
        case 14:
            if (m_tick <= 1) {
                SpawnEffect(0xF1);
                g_gameFrame->Message(this, 10, 50, 0, 0);
            }
            ChangeState(ENEMY_CAST3);
            break;
        case 58:
            if (m_tick <= 1) {
                SpawnEffect(0x102);
                g_gameFrame->Message(this, 10, 50, 0, 0);
            }
            ChangeState(ENEMY_CAST3);
            break;
        case 31:
            if (m_tick <= 1) {
                SpawnEffect(0xD2);
                g_gameFrame->Message(this, 10, 50, 0, 0);
            }
            ChangeState(ENEMY_CAST3);
            break;
        default:
            if (m_tick <= 1) {
                SpawnEffect(0xD2);
                g_gameFrame->Message(this, 10, 50, 0, 0);
            }
            ChangeState(ENEMY_CAST3);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST3:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleLeighrantz::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

void CBattleLeighrantz::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    case 0x2712:
    case 0x2742:
    case 0x2748:
    case 0x274D:
        m_savedGauge = (int)m_gauge;
        m_savedYaw = (int)m_rot.y;
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
        if (!m_hitImmuneTicks) {
            m_gauge = m_savedGauge + 11;
        }
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
        m_rot.y = m_savedYaw;
        m_knockSpeed = m_knockSpeed / 3.0f;
        m_vel.y = 0.0f;
        m_inAir = 0;
        break;
    case 0x2749:
        if (IsOutOfAction()) {
            break;
        }
        break;
    default:
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
    }
}

// ---------------------------------------------------------------------
// CBattleWindElementel (윈드엘레멘탈)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleWindElementel, "\xc0\xa9\xb5\xe5\xbf\xa4\xb7\xb9\xb8\xe0\xc5\xbb")

CBattleWindElementel::CBattleWindElementel()
{
    m_savedGauge = 0;
    m_savedYaw = 0;
}

CBattleWindElementel::~CBattleWindElementel()
{
}

void CBattleWindElementel::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleWindElementel::StateStep(int state)
{
    CBattleActor* target;

    switch (state) {
    case ENEMY_IDLE:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_gauge >= 20.0f) {
            target = g_session.EnemyCounterTarget(m_slot);
            if (target) {
                m_target = target;
                ChangeState(ENEMY_ATTACK);
                m_gauge = m_gauge - 20.0f;
            }
        }
        break;
    case ENEMY_SKILL:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        ChangeState(ENEMY_CAST);
        break;
    case ENEMY_MAGIC:
        if (m_tick <= 1) {
            SpawnEffect(0x102);
            g_gameFrame->Message(this, 10, 50, 0, 0);
        }
        ChangeState(ENEMY_CAST2);
        break;
    case ENEMY_CAST:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST2:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleWindElementel::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

void CBattleWindElementel::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    case 0x2712:
    case 0x2742:
    case 0x2748:
    case 0x274D:
        m_savedGauge = (int)m_gauge;
        m_savedYaw = (int)m_rot.y;
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
        if (!m_hitImmuneTicks) {
            m_gauge = m_savedGauge + 11;
        }
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
        m_rot.y = m_savedYaw;
        m_knockSpeed = m_knockSpeed / 3.0f;
        m_vel.y = 0.0f;
        m_inAir = 0;
        break;
    case 0x2749:
        if (IsOutOfAction()) {
            break;
        }
        break;
    default:
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
    }
}

// ---------------------------------------------------------------------
// CBattleWaterElementel (워터엘레멘탈)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleWaterElementel, "\xbf\xf6\xc5\xcd\xbf\xa4\xb7\xb9\xb8\xe0\xc5\xbb")

CBattleWaterElementel::CBattleWaterElementel()
{
    m_savedGauge = 0;
    m_savedYaw = 0;
}

CBattleWaterElementel::~CBattleWaterElementel()
{
}

void CBattleWaterElementel::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleWaterElementel::StateStep(int state)
{
    CBattleActor* target;

    switch (state) {
    case ENEMY_IDLE:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_gauge >= 20.0f) {
            target = g_session.EnemyCounterTarget(m_slot);
            if (target) {
                m_target = target;
                ChangeState(ENEMY_ATTACK);
                m_gauge = m_gauge - 20.0f;
            }
        }
        break;
    case ENEMY_SKILL:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        ChangeState(ENEMY_CAST);
        break;
    case ENEMY_MAGIC:
        if (m_tick <= 1) {
            SpawnEffect(0xF1);
            g_gameFrame->Message(this, 10, 50, 0, 0);
        }
        ChangeState(ENEMY_CAST2);
        break;
    case ENEMY_CAST:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST2:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleWaterElementel::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

void CBattleWaterElementel::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    case 0x2712:
    case 0x2742:
    case 0x2748:
    case 0x274D:
        m_savedGauge = (int)m_gauge;
        m_savedYaw = (int)m_rot.y;
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
        if (!m_hitImmuneTicks) {
            m_gauge = m_savedGauge + 11;
        }
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
        m_rot.y = m_savedYaw;
        m_knockSpeed = m_knockSpeed / 3.0f;
        m_vel.y = 0.0f;
        m_inAir = 0;
        break;
    case 0x2749:
        if (IsOutOfAction()) {
            break;
        }
        break;
    default:
        CBattleGroundEnemy::Message(sender, msg, a, b, c);
    }
}

// ---------------------------------------------------------------------
// CBattleFireElement (화이어엘레멘탈)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleFireElement, "\xc8\xad\xc0\xcc\xbe\xee\xbf\xa4\xb7\xb9\xb8\xe0\xc5\xbb")

CBattleFireElement::CBattleFireElement()
{
    m_savedGauge = 0;
    m_savedYaw = 0;
}

CBattleFireElement::~CBattleFireElement()
{
}

void CBattleFireElement::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleFlyingEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleFireElement::StateStep(int state)
{
    CBattleActor* target;

    switch (state) {
    case ENEMY_IDLE:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_gauge >= 20.0f) {
            target = g_session.EnemyCounterTarget(m_slot);
            if (target) {
                m_target = target;
                ChangeState(ENEMY_ATTACK);
                m_gauge = m_gauge - 20.0f;
            }
        }
        break;
    case ENEMY_SKILL:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        ChangeState(ENEMY_CAST);
        break;
    case ENEMY_MAGIC:
        if (m_tick <= 1) {
            SpawnEffect(0xE3);
            g_gameFrame->Message(this, 10, 50, 0, 0);
        }
        ChangeState(ENEMY_CAST2);
        break;
    case ENEMY_CAST:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST2:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleFireElement::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

void CBattleFireElement::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    case 0x2712:
    case 0x2742:
    case 0x2748:
    case 0x274D:
        m_savedGauge = (int)m_gauge;
        m_savedYaw = (int)m_rot.y;
        CBattleFlyingEnemy::Message(sender, msg, a, b, c);
        if (!m_hitImmuneTicks) {
            m_gauge = m_savedGauge + 11;
        }
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
        m_rot.y = m_savedYaw;
        m_knockSpeed = m_knockSpeed / 3.0f;
        m_vel.y = 0.0f;
        m_inAir = 0;
        break;
    case 0x2749:
        if (IsOutOfAction()) {
            break;
        }
        break;
    default:
        CBattleFlyingEnemy::Message(sender, msg, a, b, c);
    }
}

// ---------------------------------------------------------------------
// CBattleEmpireWomanOfficer (왕국여장교)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleEmpireWomanOfficer, "\xbf\xd5\xb1\xb9\xbf\xa9\xc0\xe5\xb1\xb3")

CBattleEmpireWomanOfficer::CBattleEmpireWomanOfficer()
{
}

CBattleEmpireWomanOfficer::~CBattleEmpireWomanOfficer()
{
}

void CBattleEmpireWomanOfficer::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 6, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 6, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 6, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 6, 0);
        break;
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 6, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 6, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleEmpireWomanOfficer::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleEmpireWomanOfficer::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleWistenKreutzerOne (위스텐_크로이체르_)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleWistenKreutzerOne, "\xc0\xa7\xbd\xba\xc5\xd9_\xc5\xa9\xb7\xce\xc0\xcc\xc3\xbc\xb8\xa3_")

CBattleWistenKreutzerOne::CBattleWistenKreutzerOne()
{
}

CBattleWistenKreutzerOne::~CBattleWistenKreutzerOne()
{
}

void CBattleWistenKreutzerOne::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 6, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 6, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 6, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 6, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleWistenKreutzerOne::StateStep(int state)
{
    switch (state) {
    default:
        return CBattleEnemy::StateStep(state);
    }
}

void CBattleWistenKreutzerOne::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleWistenKreutzerTwo (위스텐_크로이체르__)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleWistenKreutzerTwo, "\xc0\xa7\xbd\xba\xc5\xd9_\xc5\xa9\xb7\xce\xc0\xcc\xc3\xbc\xb8\xa3__")

CBattleWistenKreutzerTwo::CBattleWistenKreutzerTwo()
{
}

CBattleWistenKreutzerTwo::~CBattleWistenKreutzerTwo()
{
}

void CBattleWistenKreutzerTwo::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 6, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 6, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 6, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 6, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleWistenKreutzerTwo::StateStep(int state)
{
    switch (state) {
    default:
        return CBattleEnemy::StateStep(state);
    }
}

void CBattleWistenKreutzerTwo::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleEmpireSoldierNewbie (제국병사신참)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleEmpireSoldierNewbie, "\xc1\xa6\xb1\xb9\xba\xb4\xbb\xe7\xbd\xc5\xc2\xfc")

CBattleEmpireSoldierNewbie::CBattleEmpireSoldierNewbie()
{
}

CBattleEmpireSoldierNewbie::~CBattleEmpireSoldierNewbie()
{
}

void CBattleEmpireSoldierNewbie::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 6, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 6, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 6, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 6, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleEmpireSoldierNewbie::StateStep(int state)
{
    switch (state) {
    default:
        return CBattleEnemy::StateStep(state);
    }
}

void CBattleEmpireSoldierNewbie::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleStianAarstadsFamily (도적단원)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleStianAarstadsFamily, "\xb5\xb5\xc0\xfb\xb4\xdc\xbf\xf8")

CBattleStianAarstadsFamily::CBattleStianAarstadsFamily()
{
}

CBattleStianAarstadsFamily::~CBattleStianAarstadsFamily()
{
}

void CBattleStianAarstadsFamily::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 6, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 6, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 6, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 6, 0);
        break;
    // BUG-BATTLE-018: missing breaks caused all six skill cases to fall through to the attack animation and base default.
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 6, 2);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 6, 0);
        break;
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 6, 2);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 6, 0);
        break;
    case ENEMY_RUSH3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 6, 2);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 6, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleStianAarstadsFamily::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        switch (m_skillId) {
        case 76:
            ChangeState(ENEMY_RUSH1);
            break;
        case 36:
            ChangeState(ENEMY_RUSH2);
            break;
        case 57:
            ChangeState(ENEMY_RUSH3);
            break;
        default:
            ChangeState(ENEMY_RUSH3);
        }
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH2:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST2);
        }
        break;
    case ENEMY_CAST2:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_RUSH3:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST3);
        }
        break;
    case ENEMY_CAST3:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleStianAarstadsFamily::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleHirth (허스)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleHirth, "\xc7\xe3\xbd\xba")

CBattleHirth::CBattleHirth()
{
}

CBattleHirth::~CBattleHirth()
{
}

void CBattleHirth::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 6, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 6, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 6, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 6, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleHirth::StateStep(int state)
{
    switch (state) {
    default:
        return CBattleEnemy::StateStep(state);
    }
}

void CBattleHirth::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleGrantz (그란츠)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleGrantz, "\xb1\xd7\xb6\xf5\xc3\xf7")

CBattleGrantz::CBattleGrantz()
{
}

CBattleGrantz::~CBattleGrantz()
{
}

void CBattleGrantz::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 6, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 6, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 6, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 6, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleGrantz::StateStep(int state)
{
    switch (state) {
    default:
        return CBattleEnemy::StateStep(state);
    }
}

void CBattleGrantz::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleSacubus (서큐버스)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleSacubus, "\xbc\xad\xc5\xa5\xb9\xf6\xbd\xba")

CBattleSacubus::CBattleSacubus()
{
}

CBattleSacubus::~CBattleSacubus()
{
}

void CBattleSacubus::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 0);
        break;
    case ENEMY_CAST3:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleSacubus::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        switch (m_skillId) {
        case 70:
            ChangeState(ENEMY_CAST);
            break;
        case 63:
            ChangeState(ENEMY_CAST2);
            break;
        case 51:
            ChangeState(ENEMY_CAST3);
            break;
        default:
            ChangeState(ENEMY_CAST3);
        }
        break;
    case ENEMY_CAST:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST2:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    case ENEMY_CAST3:
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleSacubus::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleGideon (기데온)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleGideon, "\xb1\xe2\xb5\xa5\xbf\xc2")

CBattleGideon::CBattleGideon()
{
}

CBattleGideon::~CBattleGideon()
{
}

void CBattleGideon::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
    case 0x2717:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    default:
        CBattleFlyingEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleGideon::StateStep(int state)
{
    switch (state) {
    case ENEMY_HIT:
    case 0x2717:
        SpawnEffect(0x401);
        m_knockSpeed = m_knockSpeed / 1.05f;
        Walk(m_knockSpeed);
        if (m_tick > 35) {
            if (IsNoResumeState()) {
                ChangeState(ENEMY_IDLE);
            } else {
                ChangeState(m_savedState);
                m_tick = m_savedTick;
            }
            if (state == 0x2717)
                ChangeState(0x273F);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleGideon::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleZonbi (흑사병_좀비)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleZonbi, "\xc8\xe6\xbb\xe7\xba\xb4_\xc1\xbb\xba\xf1")

CBattleZonbi::CBattleZonbi()
{
}

CBattleZonbi::~CBattleZonbi()
{
}

void CBattleZonbi::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleZonbi::StateStep(int state)
{
    switch (state) {
    default:
        return CBattleEnemy::StateStep(state);
    }
}

void CBattleZonbi::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleGobulin (고블린)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleGobulin, "\xb0\xed\xba\xed\xb8\xb0")

CBattleGobulin::CBattleGobulin()
{
}

CBattleGobulin::~CBattleGobulin()
{
}

void CBattleGobulin::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleGobulin::StateStep(int state)
{
    switch (state) {
    default:
        return CBattleEnemy::StateStep(state);
    }
}

void CBattleGobulin::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleGobulin2 (홉고블린)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleGobulin2, "\xc8\xa9\xb0\xed\xba\xed\xb8\xb0")

CBattleGobulin2::CBattleGobulin2()
{
}

CBattleGobulin2::~CBattleGobulin2()
{
}

void CBattleGobulin2::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    case ENEMY_CAST:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc8\xa9\xb0\xed\xba\xed\xb8\xb0_\xc6\xaf\xbc\xf6.act";
        m_sprName = "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc8\xa9\xb0\xed\xba\xed\xb8\xb0_\xc6\xaf\xbc\xf6.spr";
#else
        m_resName = "monstr\\unwtbr\\jutu\\hpgoblin_spsu.act";
        m_sprName = "monstr\\unwtbr\\jutu\\hpgoblin_spsu.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleGobulin2::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleGobulin2::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleLittleMeamade (리틀_머메이드)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleLittleMeamade, "\xb8\xae\xc6\xb2_\xb8\xd3\xb8\xde\xc0\xcc\xb5\xe5")

CBattleLittleMeamade::CBattleLittleMeamade()
{
}

CBattleLittleMeamade::~CBattleLittleMeamade()
{
}

void CBattleLittleMeamade::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleLittleMeamade::StateStep(int state)
{
    switch (state) {
    default:
        return CBattleEnemy::StateStep(state);
    }
}

void CBattleLittleMeamade::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleLittleMeamade2 (머메이드_로드)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleLittleMeamade2, "\xb8\xd3\xb8\xde\xc0\xcc\xb5\xe5_\xb7\xce\xb5\xe5")

CBattleLittleMeamade2::CBattleLittleMeamade2()
{
}

CBattleLittleMeamade2::~CBattleLittleMeamade2()
{
}

void CBattleLittleMeamade2::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
    case ENEMY_SKILL:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleLittleMeamade2::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_IDLE);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleLittleMeamade2::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleBakGi (나선박쥐)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleBakGi, "\xb3\xaa\xbc\xb1\xb9\xda\xc1\xe3")

CBattleBakGi::CBattleBakGi()
{
}

CBattleBakGi::~CBattleBakGi()
{
}

void CBattleBakGi::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    default:
        CBattleFlyingEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleBakGi::StateStep(int state)
{
    switch (state) {
    case ENEMY_ATTACK:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        Walk(g_session.ScaleSpeed(0.2f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            m_target->SpawnEffect(0x3FB);
            g_session.Swing(m_slot, m_isParty, 1.0f);
        }
        if (m_animDone)
            ChangeState(ENEMY_STEP_BACK);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleBakGi::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleBoneFighter (해골병사)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleBoneFighter, "\xc7\xd8\xb0\xf1\xba\xb4\xbb\xe7")

CBattleBoneFighter::CBattleBoneFighter()
{
}

CBattleBoneFighter::~CBattleBoneFighter()
{
}

void CBattleBoneFighter::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleBoneFighter::StateStep(int state)
{
    switch (state) {
    default:
        return CBattleEnemy::StateStep(state);
    }
}

void CBattleBoneFighter::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleZoonBie (좀비)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleZoonBie, "\xc1\xbb\xba\xf1")

CBattleZoonBie::CBattleZoonBie()
{
}

CBattleZoonBie::~CBattleZoonBie()
{
}

void CBattleZoonBie::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
    case ENEMY_RUSH1:
    case ENEMY_RUSH2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
    case ENEMY_CAST:
    case ENEMY_CAST2:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleZoonBie::StateStep(int state)
{
    switch (state) {
    case ENEMY_SKILL:
        ChangeState(ENEMY_RUSH1);
        break;
    case ENEMY_RUSH1:
        SetAfterimage(1, 30, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            float range = g_skillTable.GetSkillTypeInfo(m_skillId)->range;
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= range - range / 5.0f)
                ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_CAST:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        SetAfterimage(1, 20, 0xFF8080FF);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill) {
                g_session.CastSkill(m_slot, m_isParty);
            } else {
                g_session.CastMagic(m_slot, m_isParty);
            }
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(ENEMY_STEP_BACK);
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleZoonBie::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleHeapari1 (젤리피쉬)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleHeapari1, "\xc1\xa9\xb8\xae\xc7\xc7\xbd\xac")

CBattleHeapari1::CBattleHeapari1()
{
}

CBattleHeapari1::~CBattleHeapari1()
{
}

void CBattleHeapari1::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleHeapari1::StateStep(int state)
{
    float reach;

    switch (state) {
    case ENEMY_ATTACK:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (PollAttackFrame()) {
            g_session.Swing(m_slot, m_isParty, 1.0f);
            reach = g_session.AttackReach(m_slot, m_isParty);
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= reach - reach / 5.0f)
                m_target->SpawnEffect(0x3FB);
        }
        if (m_animDone)
            ChangeState(ENEMY_STEP_BACK);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleHeapari1::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleHeapari2 (텐타클)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleHeapari2, "\xc5\xd9\xc5\xb8\xc5\xac")

CBattleHeapari2::CBattleHeapari2()
{
}

CBattleHeapari2::~CBattleHeapari2()
{
}

void CBattleHeapari2::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleHeapari2::StateStep(int state)
{
    float reach;

    switch (state) {
    case ENEMY_ATTACK:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (PollAttackFrame()) {
            g_session.Swing(m_slot, m_isParty, 1.0f);
            reach = g_session.AttackReach(m_slot, m_isParty);
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= reach - reach / 5.0f)
                m_target->SpawnEffect(0x3FB);
        }
        if (m_animDone)
            ChangeState(ENEMY_STEP_BACK);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleHeapari2::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleHeapari3 (크라켄)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleHeapari3, "\xc5\xa9\xb6\xf3\xc4\xcb")

CBattleHeapari3::CBattleHeapari3()
{
}

CBattleHeapari3::~CBattleHeapari3()
{
}

void CBattleHeapari3::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
    case ENEMY_RUSH1:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleHeapari3::StateStep(int state)
{
    float reach;

    switch (state) {
    case ENEMY_ATTACK:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (PollAttackFrame()) {
            g_session.Swing(m_slot, m_isParty, 1.0f);
            reach = g_session.AttackReach(m_slot, m_isParty);
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) <= reach - reach / 5.0f)
                m_target->SpawnEffect(0x3FB);
        }
        if (m_animDone)
            ChangeState(ENEMY_STEP_BACK);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

void CBattleHeapari3::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleGilotinX (길로틴)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleGilotinX, "\xb1\xe6\xb7\xce\xc6\xbe")

CBattleGilotinX::CBattleGilotinX()
{
}

CBattleGilotinX::~CBattleGilotinX()
{
}

void CBattleGilotinX::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(12, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleGilotinX::StateStep(int state)
{
    switch (state) {
    default:
        return CBattleEnemy::StateStep(state);
    }
}

void CBattleGilotinX::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}

// ---------------------------------------------------------------------
// CBattleNecromanse (네크로만서)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleNecromanse, "\xb3\xd7\xc5\xa9\xb7\xce\xb8\xb8\xbc\xad")

CBattleNecromanse::CBattleNecromanse()
{
}

CBattleNecromanse::~CBattleNecromanse()
{
}

void CBattleNecromanse::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_inHitReaction = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case ENEMY_IDLE:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_APPROACH:
    case ENEMY_STEP_BACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(0, 8, 2);
        break;
    case ENEMY_ATTACK:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(4, 8, 0);
        break;
    case ENEMY_HIT:
        m_resName = m_data->m_actName;
        m_sprName = m_data->m_sprName;
        SetAnim(8, 8, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    SetState(state);
}

int CBattleNecromanse::StateStep(int state)
{
    switch (state) {
    default:
        return CBattleEnemy::StateStep(state);
    }
}

void CBattleNecromanse::DrawTimelineIcon(CRC* rc, int x, int y, int big)
{
    if (big)
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.5f * m_apCaptionZoom, 0, 0xFFFF0000, 1);
    else
        rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get(m_resName.c_str()),
                    (CSprRes*)GetResMgr()->Get(m_sprName.c_str()),
                    0, 0, 1.0f * m_apCaptionZoom, 0, -1, 1);
}
