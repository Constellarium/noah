// skill_fx.cpp - the skill side of a battle
// (CSession::SupportSkill, SkillEffect, CastSkill, SkillHit, MeleeHit,
// SkillDamage and the small skill helpers next to them).
//
// The twin of battle_formula.cpp for skills. On the cast frame
// of the animation, CastSkill creates the skill objects (CBattleSkill,
// battle_skill.cpp). When one of them reaches a fighter, it calls SkillHit, which
// hands the hit to SkillEffect unless the target is only an illusion.
// SkillEffect applies the skill: a switch on the skill id, with damage
// through SkillDamage and cures through SupportSkill. The plain weapon
// hit MeleeHit sits in this file too.

#include "Common.h"
#include <stdlib.h>
#include "App.h"
#include "UI.h"
#include "BattleActor.h"
#include "BattleEnemy.h"
#include "ArcturusFrame.h"
#include "ArcturusActor.h"
#include "3dContext.h"
#include "Ground.h"
#include "BattleSkill.h"
#include "Item.h"
#include "Monster.h"
#include "Skill.h"
#include "Session.h"
#include "PlaneConsts.h"

// The cure skills 0x71-0x7B. The skill page of the menu calls it too. Unlike the spell
// version there are no status bits from the record and no gloves.
void CSession::SupportSkill(int srcIndex, int srcIsPlayer, int dstIndex, int dstIsPlayer,
                            int skill)
{
    // The status before the skill, for the undead test of 0x77.
    int prevStatus;
    if (dstIsPlayer)
        prevStatus = m_chars[m_party[dstIndex]].m_status;
    else
        prevStatus = m_enemies[dstIndex].m_status;

    switch (skill) {
    case 0x71:      // cure poison: all three poison bits
        if (dstIsPlayer) {
            SetStatus(&m_chars[m_party[dstIndex]], 0x01, 0);
            SetStatus(&m_chars[m_party[dstIndex]], 0x02, 0);
            SetStatus(&m_chars[m_party[dstIndex]], 0x04, 0);
        } else {
            SetEnemyStatus(&m_enemies[dstIndex], 0x01, 0);
            SetEnemyStatus(&m_enemies[dstIndex], 0x02, 0);
            SetEnemyStatus(&m_enemies[dstIndex], 0x04, 0);
        }
        break;
    case 0x74:      // cure petrification
        if (dstIsPlayer)
            SetStatus(&m_chars[m_party[dstIndex]], 0x20, 0);
        else
            SetEnemyStatus(&m_enemies[dstIndex], 0x20, 0);
        break;
    case 0x75:      // cure confusion
        if (dstIsPlayer)
            SetStatus(&m_chars[m_party[dstIndex]], 0x08, 0);
        else
            SetEnemyStatus(&m_enemies[dstIndex], 0x08, 0);
        break;
    case 0x76:      // cure the curse
        if (dstIsPlayer)
            SetStatus(&m_chars[m_party[dstIndex]], 0x10, 0);
        else
            SetEnemyStatus(&m_enemies[dstIndex], 0x10, 0);
        break;
    case 0x77:      // full HP and MP (BP for an enemy)
        if (dstIsPlayer) {
            m_chars[m_party[dstIndex]].m_hp = m_chars[m_party[dstIndex]].m_maxHp;
            m_chars[m_party[dstIndex]].m_mp = m_chars[m_party[dstIndex]].m_maxMp;
        } else {
            m_enemies[dstIndex].m_hp = m_enemies[dstIndex].m_maxHp;
            m_enemies[dstIndex].m_bp = m_enemies[dstIndex].m_maxBp;
        }
        // Healing an undead target knocks it out.
        if (prevStatus & 0x40) {
            if (dstIsPlayer)
                SetStatus(&m_chars[m_party[dstIndex]], 0x80, 1);
            else
                SetEnemyStatus(&m_enemies[dstIndex], 0x80, 1);
        }
        break;
    case 0x79:      // cure undead
        if (dstIsPlayer)
            SetStatus(&m_chars[m_party[dstIndex]], 0x40, 0);
        else
            SetEnemyStatus(&m_enemies[dstIndex], 0x40, 0);
        break;
    case 0x7B:      // raise a fallen ally (party targets only)
        if (dstIsPlayer)
            SetStatus(&m_chars[m_party[dstIndex]], 0x80, 0);
        break;
    }
}

#define DST_CHAR    m_chars[m_party[dstIndex]]
#define DST_ENEMY   m_enemies[dstIndex]

// The hit message and the hit reaction most skills share in the first
// switch of SkillEffect.
#define SKILL_HIT(dmg) \
    t->Message(sender, 0x2712, dmg, 0, srcActor->m_hitKind); \
    if (t->m_state != 0x2723 && t->m_state != 0x2724) \
        t->ShowDamage(dmg, t->m_isParty, 0, 0, 0, 0, 0)
#define SKILL_HIT2(dmg) \
    t->Message(sender, 0x274D, 0, dmg, srcActor->m_hitKind); \
    if (t->m_state != 0x2723 && t->m_state != 0x2724) \
        t->ShowDamage(dmg, t->m_isParty, 0, 0, 0, 0, 0)
// A status bit with a chance in percent.
#define SKILL_STATUS(chance, bit) \
    if (Rand(100) < chance) { \
        if (dstIsPlayer) \
            SetStatus(&DST_CHAR, bit, 1); \
        else \
            SetEnemyStatus(&DST_ENEMY, bit, 1); \
    }

// What skill `skill` does to its target, the twin of
// MagicEffect. `sender` is
// the skill object. The damage, the event flag and the hit message
// (first switch) are skipped for the support skills (class type 2);
// the second switch holds the side effects of every skill.
void CSession::SkillEffect(int srcIndex, int srcIsPlayer, int dstIndex, int dstIsPlayer,
                           int skill, CActor* sender)
{
    CBattleActor* srcActor;
    int attr;
    if (srcIsPlayer) {
        srcActor = m_chars[m_party[srcIndex]].m_battleObj;
        attr = g_itemTable.GetItem(m_chars[m_party[srcIndex]].GetWeapon())->Get(9);
    } else {
        srcActor = m_enemies[srcIndex].m_battleObj;
        attr = m_enemies[srcIndex].m_element;
    }
    // BUG-SKILL-021: test the fighter being hit, not the caster's aimed-at target.
    // Only 사혈_삼릉침술 works on a fallen party member.
    CBattleActor* hitActor = dstIsPlayer ? DST_CHAR.m_battleObj : DST_ENEMY.m_battleObj;
    if (hitActor != nullptr && hitActor->m_state == 0x272B) {
        if (!srcIsPlayer || !dstIsPlayer
            || g_skillTable.GetSkillTypeInfo(skill)->name != "\xbb\xe7\xc7\xf7_\xbb\xef\xb8\xaa\xc4\xa7\xbc\xfa(\xde\xe1\xfa\xec_\xdf\xb2\xd7\xd2\xf6\xdc\xe2\xfa)")
            return;
    }

    CBattleActor* defender = NULL;
    int prevStatus;
    if (dstIsPlayer) {
        defender = DST_CHAR.m_battleObj;
        prevStatus = DST_CHAR.m_status;
        if (defender->m_hitImmuneTicks)
            return;
    } else {
        defender = DST_ENEMY.m_battleObj;
        prevStatus = DST_ENEMY.m_status;
        if (defender->m_hitImmuneTicks)
            return;
    }

    std::string skillName = g_skillTable.GetSkillTypeInfo(skill)->name;

    int totalDamage = 0;
    if (g_skillTable.GetSkillTypeInfo(skill)->classType != 2) {
        totalDamage = SkillDamage(srcIndex, srcIsPlayer, dstIndex, dstIsPlayer, skill);
        // Event flag "__skillattack" + target + skill name.
        if (dstIsPlayer)
            SetSkillAttackFlag(DST_CHAR.m_engName, skillName);
        else
            SetSkillAttackFlag(DST_ENEMY.m_name, skillName);
    }

    if (g_skillTable.GetSkillTypeInfo(skill)->classType != 2) {
        CBattleActor* t;
        if (dstIsPlayer)
            t = DST_CHAR.m_battleObj;
        else
            t = DST_ENEMY.m_battleObj;
        switch (skill) {
        case 0x1A:      // drinks blood: the user gets damage + 1 HP back
            SKILL_HIT(totalDamage);
            m_enemies[srcIndex].m_hp += totalDamage + 1;
            if (m_enemies[srcIndex].m_hp > m_enemies[srcIndex].m_maxHp)
                m_enemies[srcIndex].m_hp = m_enemies[srcIndex].m_maxHp;
            break;
        case 0x1C: case 0x1D: case 0x1E: case 0x54: {
            int flat = 0;
            flat = SkillDamageFlat(srcIndex, srcIsPlayer, dstIndex, dstIsPlayer, skill);
            SKILL_HIT(flat);
            break;
        }
        case 0x1B:
            SKILL_HIT2(totalDamage);
            break;
        case 0x2F: case 0x39: case 0x51:
            SKILL_HIT(totalDamage);
            t->ChangeState(0x2717);
            break;
        case 0x65:
            SKILL_HIT2(totalDamage);
            break;
        case 0x86: {    // no hit; the HP mark always passes (BUG-SKILL-014)
            CBattleActor* a;
            if (dstIsPlayer) {
                if (DST_CHAR.m_battleObj != NULL && DST_CHAR.m_battleObj->m_state != 0x272B
                    // BUG-SKILL-014: the HP test of skill 0x86 is always true.
                    && DST_CHAR.m_hp < DST_CHAR.m_maxHp * 40 / 100) {
                    a = DST_CHAR.m_battleObj;
                    a->ChangeState(0x2718);
                }
            } else if (DST_ENEMY.m_battleObj != NULL && !IsBoss(dstIndex)
                       && (DST_ENEMY.m_aiType == 3 || DST_ENEMY.m_aiType == 2)
                       && DST_ENEMY.m_hp < DST_ENEMY.m_maxHp * 40 / 100) {
                a = DST_ENEMY.m_battleObj;
                a->ChangeState(0x2718);
            }
            break;
        }
        // BUG-SKILL-013: skills 0x87 and 0x91 test the element of enemy 0, not of the target.
        case 0x87:
            if (!dstIsPlayer && m_enemies[dstIndex].m_element == 6) {
                SKILL_HIT(totalDamage);
            }
            break;
        case 0x88: {
            int flat = 0;
            flat = SkillDamageFlat(srcIndex, srcIsPlayer, dstIndex, dstIsPlayer, skill);
            SKILL_HIT(flat);
            break;
        }
        // BUG-SKILL-013: skills 0x87 and 0x91 test the element of enemy 0, not of the target.
        case 0x91:
            if (!dstIsPlayer && m_enemies[dstIndex].m_element == 6)
                t->ChangeState(0x2718);
            else {
                SKILL_HIT(totalDamage);
            }
            break;
        case 0x93:
            SKILL_HIT2(totalDamage);
            break;
        case 0x94:
            SKILL_HIT2(totalDamage);
            break;
        case 0x96:
            t->ChangeState(0x2717);
            break;
        case 0x9A: {    // the side with less total HP is knocked out
            int party = 0;
            int enemy = 0;
            for (int i = 0; i < m_battlePartyCount; i++) {
                if (m_chars[m_party[i]].m_battleObj != NULL
                    && m_chars[m_party[i]].m_battleObj->m_state != 0x272B)
                    party += m_chars[m_party[i]].m_hp;
            }
            for (int j = 0; j < 6; j++) {
                if (m_enemies[j].m_battleObj != NULL)
                    enemy += m_enemies[j].m_hp;
            }
            if (party > enemy) {
                for (int k = 0; k < 6; k++) {
                    if (m_enemies[k].m_battleObj != NULL)
                        SetEnemyStatus(&m_enemies[k], 0x80, 1);
                }
            } else if (party < enemy) {
                for (int k = 0; k < m_battlePartyCount; k++) {
                    if (m_chars[m_party[k]].m_battleObj != NULL
                        && m_chars[m_party[k]].m_battleObj->m_state != 0x272B)
                        SetStatus(&m_chars[m_party[k]], 0x80, 1);
                }
            }
            break;
        }
        case 0x9F:
            if (dstIsPlayer)
                t->ChangeState(0x2718);
            else if (!IsBoss(dstIndex)
                     && (DST_ENEMY.m_aiType == 3 || DST_ENEMY.m_aiType == 2
                         || DST_ENEMY.m_aiType == 0 || DST_ENEMY.m_aiType == 1))
                t->ChangeState(0x2718);
            break;
        case 0xBA:
            SKILL_HIT(totalDamage);
            if (Rand(2))
                t->ChangeState(0x2717);
            break;
        case 0x00:
        case 0x22: case 0x23: case 0x24: case 0x25: case 0x26: case 0x27: case 0x28:
        case 0x29: case 0x2A: case 0x2B: case 0x2C: case 0x2D: case 0x2E: case 0x30:
        case 0x31: case 0x32: case 0x33: case 0x34: case 0x37: case 0x38: case 0x3C:
        case 0x3D: case 0x3E: case 0x3F: case 0x40: case 0x41: case 0x42: case 0x43:
        case 0x45: case 0x46: case 0x49: case 0x4C: case 0x59: case 0x5A: case 0x5B:
        case 0x5C: case 0x5D: case 0x5E: case 0x6A: case 0x6B: case 0x6C: case 0x70:
        case 0x71: case 0x72: case 0x73: case 0x74: case 0x75: case 0x76: case 0x77:
        case 0x78: case 0x79: case 0x7A: case 0x7B: case 0x7C: case 0x83: case 0x85:
        case 0x8B: case 0xA9: case 0xAA: case 0xAB: case 0xAC: case 0xAD: case 0xAE:
        case 0xAF: case 0xB0: case 0xB1: case 0xB2: case 0xB3: case 0xB4: case 0xB5:
        case 0xB6: case 0xB7: case 0xB8: case 0xBB:
            break;
        default:
            SKILL_HIT(totalDamage);
            break;
        }
    }

    switch (skill) {
    case 0x00:
        if (dstIsPlayer) {
            CBattleActor* a = DST_CHAR.m_battleObj;
            a->m_gauge = 0;
        } else {
            CBattleActor* b = DST_ENEMY.m_battleObj;
            b->m_gauge = 0;
        }
        break;
    case 0x03: SKILL_STATUS(15, 0x01); break;
    case 0x04: SKILL_STATUS(15, 0x02); break;
    case 0x05: SKILL_STATUS(10, 0x10); break;
    case 0x06: SKILL_STATUS(10, 0x08); break;
    case 0x07: SKILL_STATUS(20, 0x20); break;
    case 0x08: SKILL_STATUS(10, 0x40); break;
    case 0x15:      // speed to 50 % (party) or 70 % (enemies)
        if (Rand(100) < 20) {
            if (dstIsPlayer) {
                DST_CHAR.m_battlePct3 = 50;
                DST_CHAR.UpdateStats();
            } else if (!IsBoss(dstIndex)) {
                int spd = DST_ENEMY.m_speed;
                DST_ENEMY.m_speed = spd * 70 / 100;
            }
        }
        UpdateBattleSpeeds();
        break;
    case 0x22: SKILL_STATUS(20, 0x01); break;
    case 0x23: SKILL_STATUS(30, 0x01); break;
    case 0x24: SKILL_STATUS(20, 0x02); break;
    case 0x25: SKILL_STATUS(30, 0x02); break;
    case 0x26: SKILL_STATUS(30, 0x04); break;
    case 0x27: SKILL_STATUS(20, 0x10); break;
    case 0x28: SKILL_STATUS(20, 0x08); break;
    case 0x29: SKILL_STATUS(25, 0x20); break;
    case 0x2A: SKILL_STATUS(20, 0x40); break;
    case 0x2B: SKILL_STATUS(10, 0x80); break;
    case 0x2C: SKILL_STATUS(20, 0x80); break;
    case 0x2D: SKILL_STATUS(30, 0x80); break;
    case 0x2E:      // speed to 70 %, no speed recompute
        if (Rand(100) < 50) {
            if (dstIsPlayer) {
                DST_CHAR.m_battlePct3 = 70;
                DST_CHAR.UpdateStats();
            } else if (!IsBoss(dstIndex)) {
                int spd = DST_ENEMY.m_speed;
                DST_ENEMY.m_speed = spd * 70 / 100;
            }
        }
        // BUG-SKILL-020: refresh the turn gauge, as 0x15 does.
        UpdateBattleSpeeds();
        break;
    case 0x2F:      // 50 %: gauge emptied
        if (Rand(100) < 50) {
            if (dstIsPlayer) {
                CBattleActor* a = DST_CHAR.m_battleObj;
                a->m_gauge = 0;
            } else {
                CBattleActor* b = DST_ENEMY.m_battleObj;
                b->m_gauge = 0;
            }
        }
        break;
    case 0x30: SKILL_STATUS(10, 0x10); SKILL_STATUS(10, 0x08); break;
    case 0x31: SKILL_STATUS(10, 0x08); SKILL_STATUS(10, 0x01); break;
    case 0x32: SKILL_STATUS(10, 0x01); SKILL_STATUS(5, 0x10); SKILL_STATUS(5, 0x40); break;
    case 0x33: SKILL_STATUS(10, 0x02); SKILL_STATUS(5, 0x40); SKILL_STATUS(5, 0x08); break;
    case 0x34:      // gauge cut to 30 %
        if (dstIsPlayer) {
            CBattleActor* a = DST_CHAR.m_battleObj;
            a->m_gauge = a->m_gauge * 30 / 100;
        } else {
            CBattleActor* b = DST_ENEMY.m_battleObj;
            b->m_gauge = b->m_gauge * 30 / 100;
        }
        break;
    case 0x37: SKILL_STATUS(25, 0x10); break;
    case 0x38:      // attack and speed to 150 %
        if (dstIsPlayer) {
            DST_CHAR.m_battlePct0 = 150;
            DST_CHAR.m_battlePct3 = 150;
            DST_CHAR.UpdateStats();
        } else {
            int atk = DST_ENEMY.m_attack;
            int spd = DST_ENEMY.m_speed;
            DST_ENEMY.m_attack = atk * 150 / 100;
            DST_ENEMY.m_speed = spd * 150 / 100;
        }
        // BUG-SKILL-020: refresh the turn gauge, as 0x15 does.
        UpdateBattleSpeeds();
        break;
    case 0x39:      // gauge emptied
        if (dstIsPlayer) {
            CBattleActor* a = DST_CHAR.m_battleObj;
            a->m_gauge = 0;
        } else {
            CBattleActor* b = DST_ENEMY.m_battleObj;
            b->m_gauge = 0;
        }
        break;
    case 0x3C:      // message 0x2746, gauge cut to 50 %
        if (dstIsPlayer) {
            CBattleActor* a = DST_CHAR.m_battleObj;
            a->Message(sender, 0x2746, 0, 0, 0);
            a->m_gauge = a->m_gauge * 50 / 100;
        } else {
            CBattleActor* b = DST_ENEMY.m_battleObj;
            b->Message(sender, 0x2746, 0, 0, 0);
            b->m_gauge = b->m_gauge * 50 / 100;
        }
        break;
    case 0x3D: SKILL_STATUS(50, 0x01); break;
    case 0x3E: SKILL_STATUS(10, 0x08); SKILL_STATUS(10, 0x10); break;
    case 0x3F: SKILL_STATUS(30, 0x40); break;
    case 0x40:      // attack to 200 %, the +0x6C stat to 70 %
        if (dstIsPlayer) {
            DST_CHAR.m_battlePct0 = 200;
            DST_CHAR.m_battlePct1 = 70;
            DST_CHAR.UpdateStats();
        } else {
            int atk = DST_ENEMY.m_attack;
            int defense = DST_ENEMY.m_stat6C;
            DST_ENEMY.m_attack = atk * 200 / 100;
            DST_ENEMY.m_stat6C = defense * 70 / 100;
        }
        break;
    case 0x41:      // 20 % status 0x80, else 20 % status 2
        if (Rand(100) < 20) {
            if (dstIsPlayer)
                SetStatus(&DST_CHAR, 0x80, 1);
            else
                SetEnemyStatus(&DST_ENEMY, 0x80, 1);
        } else SKILL_STATUS(20, 0x02);
        break;
    case 0x42: SKILL_STATUS(40, 0x08); break;
    case 0x43:      // gauge emptied
        if (dstIsPlayer) {
            CBattleActor* a = DST_CHAR.m_battleObj;
            a->m_gauge = 0;
        } else {
            CBattleActor* b = DST_ENEMY.m_battleObj;
            b->m_gauge = 0;
        }
        break;
    case 0x44:      // gauge cut to 50 %
        if (dstIsPlayer) {
            CBattleActor* a = DST_CHAR.m_battleObj;
            a->m_gauge = a->m_gauge * 50 / 100;
        } else {
            CBattleActor* b = DST_ENEMY.m_battleObj;
            b->m_gauge = b->m_gauge * 50 / 100;
        }
        break;
    case 0x45:      // gauge emptied
        if (dstIsPlayer) {
            CBattleActor* a = DST_CHAR.m_battleObj;
            a->m_gauge = 0;
        } else {
            CBattleActor* b = DST_ENEMY.m_battleObj;
            b->m_gauge = 0;
        }
        break;
    case 0x46: SKILL_STATUS(25, 0x08); break;
    case 0x47: SKILL_STATUS(20, 0x10); break;
    case 0x49:      // 50 % speed to 70 %, 50 % status 1
        if (Rand(100) < 50) {
            if (dstIsPlayer) {
                DST_CHAR.m_battlePct3 = 70;
                DST_CHAR.UpdateStats();
            } else if (!IsBoss(dstIndex)) {
                int spd = DST_ENEMY.m_speed;
                DST_ENEMY.m_speed = spd * 70 / 100;
            }
        }
        SKILL_STATUS(50, 0x01);
        // BUG-SKILL-020: refresh the turn gauge, as 0x15 does.
        UpdateBattleSpeeds();
        break;
    case 0x4A: SKILL_STATUS(10, 0x10); SKILL_STATUS(10, 0x08); break;
    case 0x4B: SKILL_STATUS(10, 0x40); SKILL_STATUS(10, 0x08); break;
    case 0x4C: {    // pickpocket: an enemy takes up to 19 % of the money,
                    // a party member steals up to 39 % more
        char buf[128];
        int gold;
        if (dstIsPlayer) {
            gold = g_session.m_money * Rand(20) / 100;
            g_session.m_money -= gold;
            if (gold > 0) {
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate.
                sprintf(buf, "\xc0\xfb\xbf\xa1\xb0\xd4 %d\xb1\xe6\xb5\xe5\xb8\xa6 \xbb\xa9\xbe\xd2\xb0\xe5\xbd\xc0\xb4\xcf\xb4\xd9.", gold);    // "적에게 %d길드를 빼았겼습니다."
#else
                sprintf(buf, Translate("\xc0\xfb\xbf\xa1\xb0\xd4 %d\xb1\xe6\xb5\xe5\xb8\xa6 \xbb\xa9\xbe\xd2\xb0\xe5\xbd\xc0\xb4\xcf\xb4\xd9."), gold);    // "적에게 %d길드를 빼았겼습니다."
#endif
                srcActor->ShowCaption(buf);
            } else {
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate.
                sprintf(buf, "\xbc\xd2\xb8\xc5\xc4\xa1\xb1\xe2 \xbd\xc7\xc6\xd0", gold);    // "소매치기 실패"
#else
                sprintf(buf, Translate("\xbc\xd2\xb8\xc5\xc4\xa1\xb1\xe2 \xbd\xc7\xc6\xd0"), gold);    // "소매치기 실패"
#endif
                srcActor->ShowCaption(buf);
            }
        } else {
            gold = g_session.m_money * Rand(40) / 100;
            g_session.m_money += gold;
            if (gold > 0) {
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate.
                sprintf(buf, "\xc0\xfb\xbf\xa1\xb0\xd4\xbc\xad %d\xb1\xe6\xb5\xe5\xb8\xa6 \xb0\xa1\xc1\xae\xbf\xd4\xbd\xc0\xb4\xcf\xb4\xd9.", gold);    // "적에게서 %d길드를 가져왔습니다."
#else
                sprintf(buf, Translate("\xc0\xfb\xbf\xa1\xb0\xd4\xbc\xad %d\xb1\xe6\xb5\xe5\xb8\xa6 \xb0\xa1\xc1\xae\xbf\xd4\xbd\xc0\xb4\xcf\xb4\xd9."), gold);    // "적에게서 %d길드를 가져왔습니다."
#endif
                srcActor->ShowCaption(buf);
            } else {
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate.
                sprintf(buf, "\xbc\xd2\xb8\xc5\xc4\xa1\xb1\xe2 \xbd\xc7\xc6\xd0", gold);    // "소매치기 실패"
#else
                sprintf(buf, Translate("\xbc\xd2\xb8\xc5\xc4\xa1\xb1\xe2 \xbd\xc7\xc6\xd0"), gold);    // "소매치기 실패"
#endif
                srcActor->ShowCaption(buf);
            }
        }
        break;
    }
    case 0x58: SKILL_STATUS(30, 0x02); break;
    // BUG-SKILL-015: the healing skills restore a share of the current HP, not of the maximum.
    case 0x59:
        if (dstIsPlayer) {
            DST_CHAR.m_hp += DST_CHAR.m_maxHp * 30 / 100;
            if (DST_CHAR.m_hp > DST_CHAR.m_maxHp)
                DST_CHAR.m_hp = DST_CHAR.m_maxHp;
        } else {
            DST_ENEMY.m_hp += DST_ENEMY.m_maxHp * 30 / 100;
            if (DST_ENEMY.m_hp > DST_ENEMY.m_maxHp)
                DST_ENEMY.m_hp = DST_ENEMY.m_maxHp;
        }
        break;
    // BUG-SKILL-015: the healing skills restore a share of the current HP, not of the maximum.
    case 0x5A:
        if (dstIsPlayer) {
            DST_CHAR.m_hp += DST_CHAR.m_maxHp / 2;
            if (DST_CHAR.m_hp > DST_CHAR.m_maxHp)
                DST_CHAR.m_hp = DST_CHAR.m_maxHp;
        } else {
            DST_ENEMY.m_hp += DST_ENEMY.m_maxHp / 2;
            if (DST_ENEMY.m_hp > DST_ENEMY.m_maxHp)
                DST_ENEMY.m_hp = DST_ENEMY.m_maxHp;
        }
        break;
    // BUG-SKILL-015: the healing skills restore a share of the current HP, not of the maximum.
    case 0x5B:
        if (dstIsPlayer) {
            DST_CHAR.m_hp += DST_CHAR.m_maxHp * 80 / 100;
            if (DST_CHAR.m_hp > DST_CHAR.m_maxHp)
                DST_CHAR.m_hp = DST_CHAR.m_maxHp;
        } else {
            DST_ENEMY.m_hp += DST_ENEMY.m_maxHp * 70 / 100;
            if (DST_ENEMY.m_hp > DST_ENEMY.m_maxHp)
                DST_ENEMY.m_hp = DST_ENEMY.m_maxHp;
        }
        break;
    // BUG-SKILL-015: the healing skills restore a share of the current HP, not of the maximum.
    case 0x5C:
        if (dstIsPlayer) {
            DST_CHAR.m_hp += DST_CHAR.m_maxHp * 40 / 100;
            if (DST_CHAR.m_hp > DST_CHAR.m_maxHp)
                DST_CHAR.m_hp = DST_CHAR.m_maxHp;
        } else {
            DST_ENEMY.m_hp += DST_ENEMY.m_maxHp * 40 / 100;
            if (DST_ENEMY.m_hp > DST_ENEMY.m_maxHp)
                DST_ENEMY.m_hp = DST_ENEMY.m_maxHp;
        }
        break;
    // BUG-SKILL-015: the healing skills restore a share of the current HP, not of the maximum.
    case 0x5D:
        if (dstIsPlayer) {
            DST_CHAR.m_hp += DST_CHAR.m_maxHp * 70 / 100;
            if (DST_CHAR.m_hp > DST_CHAR.m_maxHp)
                DST_CHAR.m_hp = DST_CHAR.m_maxHp;
        } else {
            DST_ENEMY.m_hp += DST_ENEMY.m_maxHp / 2;
            if (DST_ENEMY.m_hp > DST_ENEMY.m_maxHp)
                DST_ENEMY.m_hp = DST_ENEMY.m_maxHp;
        }
        break;
    case 0x5E:      // cures every status but 0x80
        if (dstIsPlayer) {
            SetStatus(&DST_CHAR, 0x01, 0);
            SetStatus(&DST_CHAR, 0x02, 0);
            SetStatus(&DST_CHAR, 0x04, 0);
            SetStatus(&DST_CHAR, 0x08, 0);
            SetStatus(&DST_CHAR, 0x10, 0);
            SetStatus(&DST_CHAR, 0x20, 0);
            SetStatus(&DST_CHAR, 0x40, 0);
        } else {
            SetEnemyStatus(&DST_ENEMY, 0x01, 0);
            SetEnemyStatus(&DST_ENEMY, 0x02, 0);
            SetEnemyStatus(&DST_ENEMY, 0x04, 0);
            SetEnemyStatus(&DST_ENEMY, 0x08, 0);
            SetEnemyStatus(&DST_ENEMY, 0x10, 0);
            SetEnemyStatus(&DST_ENEMY, 0x20, 0);
            SetEnemyStatus(&DST_ENEMY, 0x40, 0);
        }
        break;
    case 0x6A:
        if (dstIsPlayer)
            SetStatus(&DST_CHAR, 0x08, 1);
        else
            SetEnemyStatus(&DST_ENEMY, 0x08, 1);
        break;
    case 0x6B:
        if (dstIsPlayer)
            SetStatus(&DST_CHAR, 0x20, 1);
        else
            SetEnemyStatus(&DST_ENEMY, 0x20, 1);
        break;
    case 0x6C:      // full HP and MP (BP)
        if (dstIsPlayer) {
            DST_CHAR.m_hp = DST_CHAR.m_maxHp;
            DST_CHAR.m_mp = DST_CHAR.m_maxMp;
        } else {
            DST_ENEMY.m_hp = DST_ENEMY.m_maxHp;
            DST_ENEMY.m_bp = DST_ENEMY.m_maxBp;
        }
        break;
    case 0x70:      // status 1; on enemies only AI types 0-3
        if (dstIsPlayer)
            SetStatus(&DST_CHAR, 0x01, 1);
        else if (DST_ENEMY.m_aiType == 3 || DST_ENEMY.m_aiType == 2
                 || DST_ENEMY.m_aiType == 0 || DST_ENEMY.m_aiType == 1)
            SetEnemyStatus(&DST_ENEMY, 0x01, 1);
        break;
    case 0x74: case 0x75: case 0x76: case 0x77: case 0x7B:
        SupportSkill(srcIndex, srcIsPlayer, dstIndex, dstIsPlayer, skill);
        break;
    case 0x79: {    // cure undead
        CBattleActor* a;
        if (dstIsPlayer)
            a = DST_CHAR.m_battleObj;
        else
            a = DST_ENEMY.m_battleObj;
        a->Message(NULL, 0x2735, 0xC, 0, 0);
        SupportSkill(srcIndex, srcIsPlayer, dstIndex, dstIsPlayer, skill);
        break;
    }
    case 0x71:      // cure statuses 1, 2 and 4
        if (dstIsPlayer) {
            SetStatus(&DST_CHAR, 0x01, 0);
            SetStatus(&DST_CHAR, 0x02, 0);
            SetStatus(&DST_CHAR, 0x04, 0);
        } else {
            SetEnemyStatus(&DST_ENEMY, 0x01, 0);
            SetEnemyStatus(&DST_ENEMY, 0x02, 0);
            SetEnemyStatus(&DST_ENEMY, 0x04, 0);
        }
        break;
    case 0x73:
        if (dstIsPlayer)
            SetStatus(&DST_CHAR, 0x04, 1);
        else
            SetEnemyStatus(&DST_ENEMY, 0x04, 1);
        break;
    case 0x78: {    // stun guard; the effect message always goes to a
                    // party member's actor
        if (dstIsPlayer)
            DST_CHAR.m_flag6FC = 1;
        CBattleActor* a = DST_CHAR.m_battleObj;
        a->Message(NULL, 0x2735, 0xC, 0, 0);
        break;
    }
    case 0x7A: {    // fire guard (+0x6F8)
        if (dstIsPlayer)
            DST_CHAR.m_flag6F8 = 1;
        CBattleActor* a = DST_CHAR.m_battleObj;
        a->Message(NULL, 0x2735, 0xC, 0, 0);
        break;
    }
    case 0x7C: {    // mug: an enemy takes up to 24 % of the money; a party
                    // member steals an item from an AI-type-3 enemy, else
                    // up to 49 % of its gold reward
        char buf[128];
        int gold;
        int id;
        if (dstIsPlayer) {
            gold = g_session.m_money * Rand(25) / 100;
            if (g_session.m_money < gold) {
                g_session.m_money = 0;
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate.
                sprintf(buf, "\xc0\xfb\xbf\xa1\xb0\xd4 \xb8\xf0\xb5\xe7 \xbc\xd2\xc1\xf6\xb1\xdd\xc0\xbb \xbb\xa9\xbe\xd2\xb0\xe5\xbd\xc0\xb4\xcf\xb4\xd9.");
#else
                sprintf(buf, Translate("\xc0\xfb\xbf\xa1\xb0\xd4 \xb8\xf0\xb5\xe7 \xbc\xd2\xc1\xf6\xb1\xdd\xc0\xbb \xbb\xa9\xbe\xd2\xb0\xe5\xbd\xc0\xb4\xcf\xb4\xd9."));
#endif
            } else {
                g_session.m_money -= gold;
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate.
                sprintf(buf, "\xc0\xfb\xbf\xa1\xb0\xd4 %d\xb1\xe6\xb5\xe5\xb8\xa6 \xbb\xa9\xbe\xd2\xb0\xe5\xbd\xc0\xb4\xcf\xb4\xd9.", gold);
#else
                sprintf(buf, Translate("\xc0\xfb\xbf\xa1\xb0\xd4 %d\xb1\xe6\xb5\xe5\xb8\xa6 \xbb\xa9\xbe\xd2\xb0\xe5\xbd\xc0\xb4\xcf\xb4\xd9."), gold);
#endif
            }
            if (gold > 0)
                srcActor->ShowCaption(buf);
        } else if (DST_ENEMY.m_aiType == 3) {
            int r = Rand(10);
            if (r < 3) {
            id = g_itemTable.FindKey("\xc5\xa9\xb7\xce\xb3\xaa\xc0\xd3");    // "크로나임"
            g_session.AddToInventory(id, 1);
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate.
            sprintf(buf, "\xc0\xfb\xbf\xa1\xb0\xd4\xbc\xad \xc5\xa9\xb7\xce\xb3\xaa\xc0\xd3\xc0\xbb \xc8\xc9\xc3\xc4\xbf\xd4\xbd\xc0\xb4\xcf\xb4\xd9.");
#else
            sprintf(buf, Translate("\xc0\xfb\xbf\xa1\xb0\xd4\xbc\xad \xc5\xa9\xb7\xce\xb3\xaa\xc0\xd3\xc0\xbb \xc8\xc9\xc3\xc4\xbf\xd4\xbd\xc0\xb4\xcf\xb4\xd9."));
#endif
            } else if (r < 6) {
            id = g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb");    // "디스말"
            g_session.AddToInventory(id, 1);
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate.
            sprintf(buf, "\xc0\xfb\xbf\xa1\xb0\xd4\xbc\xad \xb5\xf0\xbd\xba\xb8\xbb\xc0\xbb \xc8\xc9\xc3\xc4\xbf\xd4\xbd\xc0\xb4\xcf\xb4\xd9.");
#else
            sprintf(buf, Translate("\xc0\xfb\xbf\xa1\xb0\xd4\xbc\xad \xb5\xf0\xbd\xba\xb8\xbb\xc0\xbb \xc8\xc9\xc3\xc4\xbf\xd4\xbd\xc0\xb4\xcf\xb4\xd9."));
#endif
            } else if (r < 9) {
            id = g_itemTable.FindKey("\xc8\xd6\xbf\xbb");    // "휘옐"
            g_session.AddToInventory(id, 1);
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate.
            sprintf(buf, "\xc0\xfb\xbf\xa1\xb0\xd4\xbc\xad \xc8\xd6\xbf\xbb\xc0\xbb \xc8\xc9\xc3\xc4\xbf\xd4\xbd\xc0\xb4\xcf\xb4\xd9.");
#else
            sprintf(buf, Translate("\xc0\xfb\xbf\xa1\xb0\xd4\xbc\xad \xc8\xd6\xbf\xbb\xc0\xbb \xc8\xc9\xc3\xc4\xbf\xd4\xbd\xc0\xb4\xcf\xb4\xd9."));
#endif
            } else {
            id = g_itemTable.FindKey("\xbf\xa1\xb8\xa3\xc4\xc9\xbd\xa6\xc5\xd7\xb8\xa3");    // "에르케쉐테르"
            g_session.AddToInventory(id, 1);
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate.
            sprintf(buf, "\xc0\xfb\xbf\xa1\xb0\xd4\xbc\xad \xbf\xa1\xb8\xa3\xc4\xc9\xbd\xa6\xc5\xd7\xb8\xa3\xc0\xbb \xc8\xc9\xc3\xc4\xbf\xd4\xbd\xc0\xb4\xcf\xb4\xd9.");
#else
            sprintf(buf, Translate("\xc0\xfb\xbf\xa1\xb0\xd4\xbc\xad \xbf\xa1\xb8\xa3\xc4\xc9\xbd\xa6\xc5\xd7\xb8\xa3\xc0\xbb \xc8\xc9\xc3\xc4\xbf\xd4\xbd\xc0\xb4\xcf\xb4\xd9."));
#endif
            }
            srcActor->ShowCaption(buf);
        } else {
            gold = DST_ENEMY.m_goldGain * Rand(50) / 100;
            // BUG-SKILL-016 / BUG-SKILL-019: stolen money is not capped at 999999, or the
            // dropped amount is worked out after the cap.
            if (g_session.m_money + gold > 999999) {
                int dropped = g_session.m_money + gold - 999999;
                g_session.m_money = 999999;
#if defined(ARC_FAMILY_2001)
                sprintf(buf, "\xc0\xfb\xbf\xa1\xb0\xd4\xbc\xad %d\xb1\xe6\xb5\xe5\xb8\xa6 \xb0\xa1\xc1\xae\xbf\xd4\xc1\xf6\xb8\xb8, %d\xb1\xe6\xb5\xe5\xb8\xa6 \xc8\xea\xb7\xc8\xbd\xc0\xb4\xcf\xb4\xd9.",
                    gold, dropped);
#else
                sprintf(buf, Translate("\xc0\xfb\xbf\xa1\xb0\xd4\xbc\xad %d\xb1\xe6\xb5\xe5\xb8\xa6 \xb0\xa1\xc1\xae\xbf\xd4\xc1\xf6\xb8\xb8, %d\xb1\xe6\xb5\xe5\xb8\xa6 \xc8\xea\xb7\xc8\xbd\xc0\xb4\xcf\xb4\xd9."),
                    gold, dropped);
#endif
#if 0
                sprintf(buf, Translate("\xc0\xfb\xbf\xa1\xb0\xd4\xbc\xad %d\xb1\xe6\xb5\xe5\xb8\xa6 \xb0\xa1\xc1\xae\xbf\xd4\xbd\xc0\xb4\xcf\xb4\xd9."), gold);
#endif
            } else {
                g_session.m_money += gold;
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate.
                sprintf(buf, "\xc0\xfb\xbf\xa1\xb0\xd4\xbc\xad %d\xb1\xe6\xb5\xe5\xb8\xa6 \xb0\xa1\xc1\xae\xbf\xd4\xbd\xc0\xb4\xcf\xb4\xd9.", gold);
#else
                sprintf(buf, Translate("\xc0\xfb\xbf\xa1\xb0\xd4\xbc\xad %d\xb1\xe6\xb5\xe5\xb8\xa6 \xb0\xa1\xc1\xae\xbf\xd4\xbd\xc0\xb4\xcf\xb4\xd9."), gold);
#endif
            }
            if (gold > 0)
                srcActor->ShowCaption(buf);
        }
        break;
    }
    case 0x83:      // party attack to 110 %; an enemy target is unchanged
        if (dstIsPlayer) {
            DST_CHAR.m_battlePct0 = 110;
            DST_CHAR.UpdateStats();
        } else {
            int atk = DST_ENEMY.m_attack;
            DST_ENEMY.m_attack = atk;
        }
        break;
    case 0x87:      // heal 25 % of the maximum HP, twice with the surgical
                    // gloves ("\xbc\xf6\xbc\xfa\xc0\xe5\xb0\xa9") on the caster; knocks out an undead target
        // BUG-SKILL-017: index target enemy by dstIndex (not dstIsPlayer) and check surgical gloves on caster (srcIndex).
        if (dstIsPlayer) {
            DST_CHAR.m_hp += DST_CHAR.m_maxHp / 4;
            if (srcIsPlayer
                && (g_itemTable.GetItem(m_chars[m_party[srcIndex]].GetAccessory1())->m_key == "\xbc\xf6\xbc\xfa\xc0\xe5\xb0\xa9"
                    || g_itemTable.GetItem(m_chars[m_party[srcIndex]].GetAccessory2())->m_key == "\xbc\xf6\xbc\xfa\xc0\xe5\xb0\xa9"))
                DST_CHAR.m_hp += DST_CHAR.m_maxHp / 4;
            if (DST_CHAR.m_hp > DST_CHAR.m_maxHp)
                DST_CHAR.m_hp = DST_CHAR.m_maxHp;
            if (prevStatus & 0x40)
                SetStatus(&DST_CHAR, 0x80, 1);
        } else if (DST_ENEMY.m_aiType == 2
                   || DST_ENEMY.m_aiType == 3) {
            DST_ENEMY.m_hp += DST_ENEMY.m_maxHp / 4;
            if (srcIsPlayer
                && (g_itemTable.GetItem(m_chars[m_party[srcIndex]].GetAccessory1())->m_key == "\xbc\xf6\xbc\xfa\xc0\xe5\xb0\xa9"
                    || g_itemTable.GetItem(m_chars[m_party[srcIndex]].GetAccessory2())->m_key == "\xbc\xf6\xbc\xfa\xc0\xe5\xb0\xa9"))
                DST_ENEMY.m_hp += DST_ENEMY.m_maxHp / 4;
            if (DST_ENEMY.m_hp > DST_ENEMY.m_maxHp)
                DST_ENEMY.m_hp = DST_ENEMY.m_maxHp;
            if (prevStatus & 0x40)
                SetEnemyStatus(&DST_ENEMY, 0x80, 1);
        }
        break;
    case 0x8A:      // break the armour: party MP to 0; a human-type or
                    // monster-type enemy loses its barrier (BP and max BP)
        // BUG-SKILL-017: index target enemy by dstIndex, not dstIsPlayer.
        if (dstIsPlayer)
            DST_CHAR.m_mp = 0;
        else if (DST_ENEMY.m_aiType == 2
                 || DST_ENEMY.m_aiType == 3) {
            DST_ENEMY.m_bp = 0;
            DST_ENEMY.m_maxBp = 0;
        }
        break;
    case 0x8B: {    // instant death: the target's actor goes to 0x2718
        CBattleActor* a;
        if (dstIsPlayer) {
            if (DST_CHAR.m_battleObj && DST_CHAR.m_battleObj->m_state != 0x272B) {
                a = DST_CHAR.m_battleObj;
                a->ChangeState(0x2718);
            }
        } else if (DST_ENEMY.m_battleObj && !IsBoss(dstIndex)
                   && (DST_ENEMY.m_aiType == 3
                       || DST_ENEMY.m_aiType == 2
                       // BUG-SKILL-017: index target enemy by dstIndex, not dstIsPlayer.
                       || DST_ENEMY.m_aiType == 0
                       || DST_ENEMY.m_aiType == 1)) {
            a = DST_ENEMY.m_battleObj;
            a->ChangeState(0x2718);
        }
        break;
    }
    case 0x99:
        if (dstIsPlayer)
            SetStatus(&DST_CHAR, 0x10, 1);
        else
            SetEnemyStatus(&DST_ENEMY, 0x10, 1);
        break;
    case 0xA2: {    // the gauge (AP) of the whole target side to 0
        CBattleActor* a;
        if (dstIsPlayer) {
            for (int i = 0; i < m_battlePartyCount; i++) {
                if (m_chars[m_party[i]].m_battleObj
                    && m_chars[m_party[i]].m_battleObj->m_state != 0x272B) {
                    a = m_chars[m_party[i]].m_battleObj;
                    a->m_gauge = 0;
                }
            }
        } else {
            for (int j = 0; j < 6; j++) {
                if (m_enemies[j].m_battleObj) {
                    a = m_enemies[j].m_battleObj;
                    a->m_gauge = 0;
                }
            }
        }
        break;
    }
    case 0xA9:
        SKILL_STATUS(20, 8);
        break;
    case 0xAA:
        SKILL_STATUS(20, 0x20);
        break;
    case 0xAB:      // 20 %: luck to 0 (the fifth base stat of a party member)
        if (Rand(100) < 20) {
            CBattleActor* a;
            if (dstIsPlayer) {
                DST_CHAR.m_base5 = 0;
                DST_CHAR.UpdateStats();
                a = DST_CHAR.m_battleObj;
            } else {
                DST_ENEMY.m_luck = 0;
                a = DST_ENEMY.m_battleObj;
            }
            a->Message(NULL, 0x2735, 0xC, 0, 0);
        }
        break;
    case 0xAC:      // gravity: party speed to 50 %; an enemy gets -50 % of
                    // its #spd, a negative speed (bug)
        if (dstIsPlayer) {
            DST_CHAR.m_battlePct3 = 50;
            DST_CHAR.UpdateStats();
        } else {
            int spd = g_monsterTable.GetMonsterTypeInfo(g_monsterTable.Find(DST_ENEMY.m_type.c_str())).spd;
            // BUG-SKILL-018: skills 0xAC and 0xAE give an enemy a negative speed.
            DST_ENEMY.m_speed = spd * 50 / 100;
        }
        // BUG-SKILL-020: refresh the turn gauge, as 0xAE does.
        UpdateBattleSpeeds();
        break;
    case 0xAD:
        if (dstIsPlayer)
            SetStatus(&DST_CHAR, 8, 1);
        else
            SetEnemyStatus(&DST_ENEMY, 8, 1);
        break;
    case 0xAE:      // slow: as 0xAC, bosses excepted, then the speeds are
                    // refreshed (bug)
        if (dstIsPlayer) {
            DST_CHAR.m_battlePct3 = 50;
            DST_CHAR.UpdateStats();
        } else if (!IsBoss(dstIndex)) {
            int spd = g_monsterTable.GetMonsterTypeInfo(g_monsterTable.Find(DST_ENEMY.m_type.c_str())).spd;
            // BUG-SKILL-018: skills 0xAC and 0xAE give an enemy a negative speed.
            DST_ENEMY.m_speed = spd * 50 / 100;
        }
        UpdateBattleSpeeds();
        break;
    case 0xAF:
        if (dstIsPlayer)
            SetStatus(&DST_CHAR, 2, 1);
        else
            SetEnemyStatus(&DST_ENEMY, 2, 1);
        break;
    case 0xB6:
        if (dstIsPlayer)
            SetStatus(&DST_CHAR, 0x10, 1);
        else
            SetEnemyStatus(&DST_ENEMY, 0x10, 1);
        break;
    case 0xB7:
        if (dstIsPlayer)
            SetStatus(&DST_CHAR, 0x20, 1);
        else
            SetEnemyStatus(&DST_ENEMY, 0x20, 1);
        break;
    case 0xBA:      // gauge emptied
        if (dstIsPlayer) {
            CBattleActor* a = DST_CHAR.m_battleObj;
            a->m_gauge = 0;
        } else {
            CBattleActor* b = DST_ENEMY.m_battleObj;
            b->m_gauge = 0;
        }
        break;
    case 0xBB:
        SKILL_STATUS(70, 2);
        break;
    case 0xBC:
        if (dstIsPlayer)
            SetStatus(&DST_CHAR, 8, 1);
        else
            SetEnemyStatus(&DST_ENEMY, 8, 1);
        break;
#if defined(ARC_FAMILY_2001)
    // Without a default, VC6 keeps the last
    // copy of a merged tail; default: break; keeps the first. The original
    // keeps case 0x5A's enemy hp+=hp/2 and has 0x5D jump to it.
    default:
        break;
#endif
    }

    // A heal skill on an undead target knocks it out.
    switch (skill) {
    case 0x59: case 0x5A: case 0x5B: case 0x5C: case 0x5D: case 0x6C: case 0x77:
        if (prevStatus & 0x40) {
            if (dstIsPlayer)
                SetStatus(&DST_CHAR, 0x80, 1);
            else
                SetEnemyStatus(&DST_ENEMY, 0x80, 1);
        }
    }

    // A holy weapon against an undead target.
    if (attr == 5 && (prevStatus & 0x40))
        defender->Message(NULL, 0x2739, 0, 0, 0);
}

#undef SKILL_HIT
#undef SKILL_HIT2
#undef SKILL_STATUS
#undef DST_CHAR
#undef DST_ENEMY

// The cast frame of a fighter's skill, the twin of CastMagic. The party and the enemy side have
// their own lists of multi-object skills; the rest are placed by the
// target kind of the record. On the enemy side one more object is always
// made after the switch.
#define NEW_SKILL(user, target) g_gameFrame->GetWorld()->CreateSkill(user, target, skill)
#define SKILL_GROUND(x, z) g_gameFrame->GetWorld()->m_ground->GetHeight(x, z)

void CSession::CastSkill(int index, int isPlayer)
{
    CBattleActor* actor = NULL;
    if (isPlayer) {
        int id = m_party[index];
        actor = m_chars[id].m_battleObj;
        int skill = actor->m_skillId;
        if (actor->m_target != NULL) {
            if (actor->m_target->m_isParty) {
                // A knocked-out party member can only receive
                // 사혈_삼릉침술(瀉血_三稜針術).
                if (actor->m_target->m_state == BATTLE_STATE_DOWN) {
                    if (g_skillTable.GetSkillTypeInfo(skill)->name != "\xbb\xe7\xc7\xf7_\xbb\xef\xb8\xaa\xc4\xa7\xbc\xfa(\xde\xe1\xfa\xec_\xdf\xb2\xd7\xd2\xf6\xdc\xe2\xfa)")
                        return;
                }
            } else if (actor->m_target->m_state == BATTLE_STATE_DOWN) {
                return;
            }
        }
        CBattleActor* dst = actor->m_target;
        switch (skill) {
        case 0x89: {
            for (int i = 0; i < 5; i++) {
                CBattleSkill* m = NEW_SKILL(actor, dst);
                m->m_pos.x = actor->m_pos.x;
                m->m_pos.z = actor->m_pos.z;
                m->m_pos.y = dst->m_pos.y - 10.0f;
                m->m_17C = i * 10;
            }
            break;
        }
        case 0x94: {
            for (int k = 0; k < 7; k++) {
                CBattleSkill* m = NEW_SKILL(actor, dst);
                switch (k) {
                case 0:
                    m->m_pos.x = dst->m_pos.x - 20.0f;
                    m->m_pos.z = dst->m_pos.z + 40.0f;
                    break;
                case 1:
                    m->m_pos.x = dst->m_pos.x + 0.0f;
                    m->m_pos.z = dst->m_pos.z + 40.0f;
                    break;
                case 2:
                    m->m_pos.x = dst->m_pos.x + 10.0f;
                    m->m_pos.z = dst->m_pos.z + 20.0f;
                    break;
                case 3:
                    m->m_pos.x = dst->m_pos.x + 0.0f;
                    m->m_pos.z = dst->m_pos.z + 10.0f;
                    break;
                case 4:
                    m->m_pos.x = dst->m_pos.x + 0.0f;
                    m->m_pos.z = dst->m_pos.z - 10.0f;
                    break;
                case 5:
                    m->m_pos.x = dst->m_pos.x - 5.0f;
                    m->m_pos.z = dst->m_pos.z - 30.0f;
                    break;
                case 6:
                    m->m_pos.x = dst->m_pos.x + 0.0f;
                    m->m_pos.z = dst->m_pos.z - 50.0f;
                    break;
                }
                m->m_pos.y = dst->m_pos.y - 10.0f;
                m->m_17C = k;
            }
            break;
        }
        case 0xA0: {
            int zOff;
            for (int i = 0; i < 15; i++) {
                int xOff = Rand(61) - 30;
                if (xOff > 0)
                    xOff += 15;
                else
                    xOff -= 15;
                zOff = Rand(61) - 30;
                if (zOff > 0)
                    zOff += 15;
                else
                    zOff -= 15;
                CBattleSkill* m = NEW_SKILL(actor, dst);
                m->m_pos.x = xOff + dst->m_pos.x;
                m->m_pos.z = zOff + dst->m_pos.z;
                m->m_pos.y = dst->m_pos.y - 5.0f;
                m->m_17C = Rand(30);
            }
            break;
        }
        case 0xB0:
            g_session.SpawnRecall(index, isPlayer, 0);
            break;
        case 0xB1:
            g_session.SpawnRecall(index, isPlayer, 1);
            break;
        case 0xB2:
            g_session.SpawnRecall(index, isPlayer, 2);
            break;
        case 0xB3:
            g_session.SpawnRecall(index, isPlayer, 3);
            break;
        case 0xB4:
            g_session.SpawnRecall(index, isPlayer, 4);
            break;
        case 0xB5:
            g_session.SpawnRecall(index, isPlayer, 5);
            break;
        default:
            // The other skills are placed by their target kind.
            if (g_skillTable.GetSkillTypeInfo(skill)->targetType == 1) {        // all allies
                for (int i = 0; i < m_battlePartyCount; i++) {
                    if (m_chars[m_party[i]].m_battleObj) {
                        CBattleActor* t = m_chars[m_party[i]].m_battleObj;
                        NEW_SKILL(actor, t);
                    }
                }
            } else if (g_skillTable.GetSkillTypeInfo(skill)->targetType == 3) { // all enemies
                for (int i = 0; i < 6; i++) {
                    if (m_enemies[i].m_battleObj) {
                        CBattleActor* t = m_enemies[i].m_battleObj;
                        NEW_SKILL(actor, t);
                    }
                }
            } else if (g_skillTable.GetSkillTypeInfo(skill)->targetType == 0
                    || g_skillTable.GetSkillTypeInfo(skill)->targetType == 2) {  // one fighter
                CBattleActor* t = actor->m_target;
                NEW_SKILL(actor, t);
            } else if (g_skillTable.GetSkillTypeInfo(skill)->targetType == 4) { // a point
                CBattleSkill* m = NEW_SKILL(actor, dst);
                m->m_pos.x = actor->m_destX;
                m->m_pos.z = actor->m_destZ;
                m->m_pos.y = SKILL_GROUND(actor->m_destX, actor->m_destZ);
            } else if (g_skillTable.GetSkillTypeInfo(skill)->targetType == 5) { // the centre
                CBattleActor* t = actor->m_target;
                NEW_SKILL(actor, t);
            } else if (g_skillTable.GetSkillTypeInfo(skill)->targetType == 6) { // the environment
                CBattleActor* t = actor->m_target;
                NEW_SKILL(actor, t);
            }
        }
    } else {
        actor = m_enemies[index].m_battleObj;
        if (actor->m_target != NULL && actor->m_target->m_state == BATTLE_STATE_DOWN)
            return;
        CBattleActor* dst = actor->m_target;
        int skill = actor->m_skillId;
        switch (skill) {
        case 0x1F: {
            for (int i = 0; i < 2; i++) {
                CBattleSkill* m = NEW_SKILL(actor, dst);
                m->m_pos.x = actor->m_pos.x;
                m->m_pos.z = actor->m_pos.z;
                m->m_pos.y = dst->m_pos.y - 10.0f;
                m->m_17C = i;
            }
            break;
        }
        case 0x48: case 0x49: {
            for (int i = 0; i < 16; i++) {
                CBattleSkill* m = NEW_SKILL(actor, dst);
                m->m_pos.x = actor->m_pos.x;
                m->m_pos.z = actor->m_pos.z;
                m->m_pos.y = dst->m_pos.y;
                m->m_17C = i;
            }
            break;
        }
        case 0x50: {
            for (int i = 0; i < 7; i++) {
                CBattleSkill* m = NEW_SKILL(actor, dst);
                m->m_pos.x = actor->m_pos.x;
                m->m_pos.z = actor->m_pos.z;
                m->m_pos.y = dst->m_pos.y;
                m->m_17C = i;
            }
            break;
        }
        case 0x53: {
            for (int i = 0; i < 5; i++) {
                CBattleSkill* m = NEW_SKILL(actor, dst);
                m->m_pos.x = actor->m_pos.x;
                m->m_pos.z = actor->m_pos.z;
                m->m_pos.y = dst->m_pos.y - 10.0f;
                m->m_17C = i;
            }
            break;
        }
        case 0x3A: case 0x56: case 0x57: case 0x58: {
            for (int i = 0; i < 3; i++) {
                CBattleSkill* m = NEW_SKILL(actor, dst);
                m->m_pos.x = actor->m_pos.x;
                m->m_pos.z = actor->m_pos.z;
                m->m_pos.y = dst->m_pos.y - 10.0f;
                m->m_17C = i;
            }
            break;
        }
        case 0xB8: {
            for (int i = 0; i < 8; i++) {
                CBattleSkill* m = NEW_SKILL(actor, dst);
                m->m_pos.x = Rand(31) + dst->m_pos.x - 15.0f;
                m->m_pos.z = Rand(31) + dst->m_pos.z - 15.0f;
                m->m_pos.y = Rand(31) + dst->m_pos.y - 15.0f;
                m->m_17C = Rand(10);
            }
            break;
        }
        default:
            if (g_skillTable.GetSkillTypeInfo(skill)->targetType == 1) {        // all allies
                for (int i = 0; i < 6; i++) {
                    if (m_enemies[i].m_battleObj) {
                        CBattleActor* t = m_enemies[i].m_battleObj;
                        NEW_SKILL(actor, t);
                    }
                }
            } else if (g_skillTable.GetSkillTypeInfo(skill)->targetType == 3) { // all enemies
                for (int i = 0; i < m_battlePartyCount; i++) {
                    if (m_chars[m_party[i]].m_battleObj) {
                        CBattleActor* t = m_chars[m_party[i]].m_battleObj;
                        NEW_SKILL(actor, t);
                    }
                }
            } else if (g_skillTable.GetSkillTypeInfo(skill)->targetType == 0
                    || g_skillTable.GetSkillTypeInfo(skill)->targetType == 2) {  // one fighter
                CBattleActor* t = actor->m_target;
                NEW_SKILL(actor, t);
            } else if (g_skillTable.GetSkillTypeInfo(skill)->targetType == 4) { // a point
                CBattleSkill* m = NEW_SKILL(actor, dst);
                m->m_pos.x = actor->m_destX;
                m->m_pos.z = actor->m_destZ;
                m->m_pos.y = SKILL_GROUND(actor->m_destX, actor->m_destZ);
            } else if (g_skillTable.GetSkillTypeInfo(skill)->targetType == 5) { // the centre
                CBattleActor* t = actor->m_target;
                NEW_SKILL(actor, t);
            } else if (g_skillTable.GetSkillTypeInfo(skill)->targetType == 6) { // the environment
                CBattleActor* t = actor->m_target;
                NEW_SKILL(actor, t);
            }
        }
        // One more object for every enemy skill.
        NEW_SKILL(actor, dst);
    }
    switch (actor->m_skillId) {
    case 0xB8:
        return;     // the death burst shows no name
    }
#if defined(ARC_FAMILY_2001)
    // The 2001 family does not translate (the argument is passed as is).
    actor->ShowCaption(g_skillTable.GetSkillTypeInfo(actor->m_skillId)->name.c_str());
#else
    actor->ShowCaption(Translate(g_skillTable.GetSkillTypeInfo(actor->m_skillId)->name.c_str()));
#endif
}

// A skill object reached a fighter. An illusion only
// shows the hit.
void CSession::SkillHit(int srcIndex, int srcIsPlayer, int dstIndex, int dstIsPlayer,
                        int skill, CActor* sender, int illusion)
{
    if (illusion)
        return;
    SkillEffect(srcIndex, srcIsPlayer, dstIndex, dstIsPlayer, skill, sender);
}

// Fourteen empty methods with no callers, in the
// same pattern of four and three int arguments as the spell file
// (battle_formula.cpp).
void CSession::Empty5EFED7(int a, int b, int c, int d) {}
void CSession::Empty5EFEE4(int a, int b, int c, int d) {}
void CSession::Empty5EFEF1(int a, int b, int c) {}
void CSession::Empty5EFEFE(int a, int b, int c) {}
void CSession::Empty5EFF0B(int a, int b, int c, int d) {}
void CSession::Empty5EFF18(int a, int b, int c) {}
void CSession::Empty5EFF25(int a, int b, int c) {}
void CSession::Empty5EFF32(int a, int b, int c, int d) {}
void CSession::Empty5EFF3F(int a, int b, int c, int d) {}
void CSession::Empty5EFF4C(int a, int b, int c) {}
void CSession::Empty5EFF59(int a, int b, int c) {}
void CSession::Empty5EFF66(int a, int b, int c, int d) {}
void CSession::Empty5EFF73(int a, int b, int c) {}
void CSession::Empty5EFF80(int a, int b, int c) {}

// A plain weapon hit (the attack frame of a fighter). HitTest decides miss, hit or critical; MeleeDamage gives
// the amount. Both branches of the splash-weapon
// test do the same thing.
void CSession::MeleeHit(int srcIndex, int srcIsPlayer, int dstIndex, int dstIsPlayer,
                        int kind, CActor* sender, int illusion)
{
    if (illusion)
        return;
    CBattleActor* src = NULL;
    CBattleActor* dst = NULL;
    if (srcIsPlayer) {
        int c = m_party[srcIndex];
        src = m_chars[c].m_battleObj;
    } else
        src = m_enemies[srcIndex].m_battleObj;
    if (dstIsPlayer) {
        int c = m_party[dstIndex];
        dst = m_chars[c].m_battleObj;
    } else
        dst = m_enemies[dstIndex].m_battleObj;
    m_hitResult = HitTest(srcIndex, srcIsPlayer, dstIndex, dstIsPlayer);
    if (m_hitResult) {
        int damage = MeleeDamage(srcIndex, srcIsPlayer, dstIndex, dstIsPlayer);
        if (m_hitResult == 2)       // critical
            src->Message(NULL, 0x2740, 0, 0, 0);
        if (srcIsPlayer)
            m_chars[m_party[srcIndex]].m_gauge = 0;
        if (srcIsPlayer) {
            if (IsSplashWeapon(m_chars[m_party[srcIndex]].m_weapon)) {
                dst->Message(sender, MSG_MELEE_HIT, damage, 0, 0);
                if (dst->m_state != 0x2723 && dst->m_state != 0x2724)
                    dst->ShowDamage(damage, dst->m_isParty, 0, 0, 0, 0, 0);
            } else {
                dst->Message(sender, MSG_MELEE_HIT, damage, 0, 0);
                if (dst->m_state != 0x2723 && dst->m_state != 0x2724)
                    dst->ShowDamage(damage, dst->m_isParty, 0, 0, 0, 0, 0);
            }
        } else {
            dst->Message(sender, MSG_MELEE_HIT, damage, 0, 0);
            if (dst->m_state != 0x2723 && dst->m_state != 0x2724)
                dst->ShowDamage(damage, dst->m_isParty, 0, 0, 0, 0, 0);
        }
    } else
        src->Message(NULL, 0x273F, 0, 0, 0);    // a miss
}

// Four more empty methods with two int arguments.
void CSession::Empty5F0222(int a, int b) {}
void CSession::Empty5F022F(int a, int b) {}
void CSession::Empty5F023C(int a, int b) {}
void CSession::Empty5F0249(int a, int b) {}

// Teach character `charId` the skill called `name` (the
// level-up grants and equipment). A magic user is skipped silently.
void CSession::LearnSkill(int charId, std::string name)
{
    if (m_chars[charId].m_usesMagic != 0)
        return;
    int skill = g_skillTable.Find(name.c_str());
    if (skill != -1) {
        m_chars[charId].m_learned[skill] = 1;
        return;
    } else {
        // "This player cannot have this skill."
        ShowError("\xc0\xcc\xc7\xc3\xb7\xb9\xc0\xcc\xbe\xee\xb0\xa1 \xb0\xa1\xc1\xfa\xbc\xf6\xc0\xd6\xb4\xc2 \xbd\xba\xc5\xb3\xc0\xcc \xbe\xc6\xb4\xd5\xb4\xcf\xb4\xd9.");    // "이플레이어가 가질수있는 스킬이 아닙니다."
    }
}

// Forget the skill called `name` (the unequip routine). An
// unknown name gives index -1 and clears the gauge (bug).
void CSession::ForgetSkill(int charId, std::string name)
{
    if (m_chars[charId].m_usesMagic != 0) {
        // "Not a skill user"
        ShowError("\xbd\xba\xc5\xb3\xb8\xc7\xc0\xcc \xbe\xc6\xb4\xd5\xb4\xcf\xb4\xd9");    // "스킬맨이 아닙니다"
        return;
    }
    // BUG-SKILL-001: forgetting an unknown skill writes m_learned[-1].
    int skillId = g_skillTable.Find(name.c_str());
    if (skillId >= 0)
        m_chars[charId].m_learned[skillId] = 0;
}

// The skill with the highest #power that the fighter can use, or
// -1. No callers. A party member's skills are the zero-terminated list
// (Session.h); an enemy's are its skill entries (flag 0).
int CSession::StrongestSkill(int index, int isPlayer)
{
    if (isPlayer) {
        int c = m_party[index];
        int power;
        int choice;
        int id;
        int i;
        if (m_chars[c].m_usesMagic != 0)
            // "Oops, a magic user." The search carries on regardless.
            ShowError("\xbe\xd1 \xb8\xc5\xc1\xf7\xb8\xc7\xc0\xd4\xb4\xcf\xb4\xd9.");    // "앗 매직맨입니다."
        power = 0;
        choice = -1;
        for (i = 0; (id = m_chars[c].m_abilityList[i]) != 0; i++) {
            if (g_skillTable.GetSkillTypeInfo(id)->power > power
                && CanUseSkill(index, id)) {
                power = g_skillTable.GetSkillTypeInfo(id)->power;
                choice = id;
            }
        }
        return choice;
    } else {
        int power;
        int choice;
        int i;
        power = 0;
        choice = -1;
        for (i = 0; i < 5; i++) {
            if (!m_enemies[index].m_isMagic[i]
                && m_enemies[index].m_abilityId[i] != -1
                && g_skillTable.GetSkillTypeInfo(m_enemies[index].m_abilityId[i])->power > power) {
                power = g_skillTable.GetSkillTypeInfo(m_enemies[index].m_abilityId[i])->power;
                choice = m_enemies[index].m_abilityId[i];
            }
        }
        return choice;
    }
}

// The same for the lowest #power. Unlike the spell version both
// branches start from 10000.
int CSession::WeakestSkill(int index, int isPlayer)
{
    if (isPlayer) {
        int c = m_party[index];
        int power;
        int choice;
        int id;
        int i;
        if (m_chars[c].m_usesMagic != 0)
            // "Oops, a magic user." The search carries on regardless.
            ShowError("\xbe\xd1 \xb8\xc5\xc1\xf7\xb8\xc7\xc0\xd4\xb4\xcf\xb4\xd9.");    // "앗 매직맨입니다."
        power = 10000;
        choice = -1;
        for (i = 0; (id = m_chars[c].m_abilityList[i]) != 0; i++) {
            if (g_skillTable.GetSkillTypeInfo(id)->power < power
                && CanUseSkill(index, id)) {
                power = g_skillTable.GetSkillTypeInfo(id)->power;
                choice = id;
            }
        }
        return choice;
    } else {
        int power;
        int choice;
        int i;
        power = 10000;
        choice = -1;
        for (i = 0; i < 5; i++) {
            if (!m_enemies[index].m_isMagic[i]
                && m_enemies[index].m_abilityId[i] != -1
                && g_skillTable.GetSkillTypeInfo(m_enemies[index].m_abilityId[i])->power < power) {
                power = g_skillTable.GetSkillTypeInfo(m_enemies[index].m_abilityId[i])->power;
                choice = m_enemies[index].m_abilityId[i];
            }
        }
        return choice;
    }
}

// Skill attack: the fighter's attack plus the skill's #power,
// or times #power percent when the power was written as a percentage.
// Unlike MagicAttack there is no curse step.
int CSession::SkillAttack(int index, int isPlayer, int skill)
{
    int atk = 0;
    if (isPlayer) {
        int c = m_party[index];
        if (g_skillTable.GetSkillTypeInfo(skill)->powerSign) {
            atk += m_chars[c].m_attack;
            atk *= g_skillTable.GetSkillTypeInfo(skill)->power;
            atk /= 100;
        } else {
            atk += m_chars[c].m_attack;
            atk += g_skillTable.GetSkillTypeInfo(skill)->power;
        }
    } else {
        if (g_skillTable.GetSkillTypeInfo(skill)->powerSign) {
            atk += m_enemies[index].m_attack;
            atk *= g_skillTable.GetSkillTypeInfo(skill)->power;
            atk /= 100;
        } else {
            atk += m_enemies[index].m_attack;
            atk += g_skillTable.GetSkillTypeInfo(skill)->power;
        }
    }
    return atk;
}

// The damage of attack skill `skill` from one fighter on
// another. The plan of
// MagicDamage with the physical defence. The level boost of an enemy
// attacker is worked out but never applied (bug), and the
// random spread is -20 % .. -10 % (bug).
int CSession::SkillDamage(int srcIndex, int srcIsPlayer, int dstIndex, int dstIsPlayer,
                          int skill)
{
    int result;
    int defLevel;
    int atk;            // the skill attack
    int vicDefence;     // the target's defence
    int attrib;         // the skill's #attr
    float fromY;        // the attacker's height
    int flag;           // set when the gap reached the table end (not read)
    int atkBoost;       // computed, never used
    int atkLevel;
    int vicElement;     // the target's element
    int defBonus;       // percent applied to the target's defence
    float dstHeight;

    flag = 0;
    result = 0;
    atkLevel = GetLevel(srcIndex, srcIsPlayer);
    defLevel = GetLevel(dstIndex, dstIsPlayer);
    atkBoost = 100;
    defBonus = 100;
    if (!srcIsPlayer && dstIsPlayer && atkLevel > defLevel) {
        int gap = atkLevel - defLevel - 1;
        if (gap >= 25)
            gap = 24;
        atkBoost += m_levelFactor[gap];
    }
    if (!dstIsPlayer && srcIsPlayer && defLevel > atkLevel) {
        int gap = defLevel - atkLevel - 1;
        if (gap >= 25) {
            gap = 24;
            flag = 1;
        }
        defBonus += m_levelFactor[gap];
    }
    atk = SkillAttack(srcIndex, srcIsPlayer, skill);
    vicDefence = PhysDefense(dstIndex, dstIsPlayer) * defBonus / 100;
    {
        int dstLv;
        int srcLv;
        if (srcIsPlayer)
            srcLv = m_chars[m_party[srcIndex]].m_level;
        else
            srcLv = m_enemies[srcIndex].m_level;
        if (dstIsPlayer)
            dstLv = m_chars[m_party[dstIndex]].m_level;
        else
            dstLv = m_enemies[dstIndex].m_level;
        result = BaseDamage(atk, srcLv, vicDefence, dstLv, srcIsPlayer, dstIsPlayer);
    }
    if (result < 0)
        result = 0;
    attrib = g_skillTable.GetSkillTypeInfo(skill)->attr;
    vicElement = DefenseElement(dstIndex, dstIsPlayer);
    result = ElementDamage(result, attrib, vicElement);
    fromY = GetHeight(srcIndex, srcIsPlayer);
    dstHeight = GetHeight(dstIndex, dstIsPlayer);
    result = HeightSpread(result, fromY, dstHeight);
    // BUG-SKILL-002: skill damage reads a party flag for enemy targets.
    if (dstIsPlayer && m_chars[m_party[dstIndex]].m_flag6F8 && attrib == 3)
        result /= 2;
    // BUG-SKILL-012: the enemy level boost is worked out but not applied to skill damage.
    result = result * atkBoost / 100;
    if (!srcIsPlayer) {
        result /= 3;
        if (!dstIsPlayer)
            result *= 3;
    }
    // BUG-SKILL-011: the skill damage spread only ever lowers the damage.
    result = result + Rand(result / 5) - result / 10;
    return result ? result : 1;
}

// The same without the level and defence steps: the skill
// attack itself is the base. Called from SkillEffect.
int CSession::SkillDamageFlat(int srcIndex, int srcIsPlayer, int dstIndex, int dstIsPlayer,
                              int skill)
{
    int result;
    int attrib;
    float fromY;
    int vicElement;
    float dstHeight;

    result = 0;
    result += SkillAttack(srcIndex, srcIsPlayer, skill);
    if (result < 0)
        result = 0;
    attrib = g_skillTable.GetSkillTypeInfo(skill)->attr;
    vicElement = DefenseElement(dstIndex, dstIsPlayer);
    result = ElementDamage(result, attrib, vicElement);
    fromY = GetHeight(srcIndex, srcIsPlayer);
    dstHeight = GetHeight(dstIndex, dstIsPlayer);
    result = HeightSpread(result, fromY, dstHeight);
    // BUG-SKILL-002: skill damage reads a party flag for enemy targets.
    if (dstIsPlayer && m_chars[m_party[dstIndex]].m_flag6F8 && attrib == 3)
        result /= 2;
    if (!srcIsPlayer) {
        result /= 3;
        if (!dstIsPlayer)
            result *= 3;
    }
    // BUG-SKILL-011: the skill damage spread only ever lowers the damage.
    result = result + Rand(result / 5) - result / 10;
    return result ? result : 1;
}

// Does the fighter have the skill? A party member must have
// learned it; an enemy must carry it in one of its skill entries.
int CSession::HasSkill(int index, int isPlayer, int skill)
{
    int i;
    if (isPlayer)
        return m_chars[m_party[index]].m_learned[skill];
    for (i = 0; i < 5; i++)
        if (!m_enemies[index].m_isMagic[i] && m_enemies[index].m_abilityId[i] == skill)
            return 1;
    return 0;
}

// Has character `charId` learned `skill`? Always 0 when
// `check` is 0.
int CSession::KnowsSkill(int charId, int check, int skill)
{
    if (check)
        return m_chars[charId].m_learned[skill];
    return 0;
}

// 1 for the bosses and special enemies, by their monster record
// name (m_type, not the display name m_name). The item and skill effects
// skip their instant effects on them.
int CSession::IsBoss(int enemyIndex)
{
    if (m_enemies[enemyIndex].m_type == "\xbe\xc6\xc4\xc9\xb3\xaa\xc5\xe6"    // 아케나톤
        || m_enemies[enemyIndex].m_type == "\xbd\xba\xc6\xbc\xbe\xc8_\xbe\xc6\xbd\xac\xc5\xb8\xb5\xe5"    // 스티안_아쉬타드
        || m_enemies[enemyIndex].m_type == "\xb1\xd7\xb6\xfb\xb5\xa5"    // 그랑데
        || m_enemies[enemyIndex].m_type == "\xc5\xa9\xb8\xae\xbd\xba\xc3\xae_\xbd\xb6\xc3\xf7"    // 크리스챤_슐츠
        || m_enemies[enemyIndex].m_type == "\xbe\xc6\xba\xf1\xc5\xcd\xbd\xba_\xc7\xec\xb8\xae\xc6\xbc\xc1\xf6_\xb5\xce\xb8\xf1"    // 아비터스_헤리티지_두목
        || m_enemies[enemyIndex].m_type == "\xbb\xfe\xb1\xd7\xb6\xf3_\xb8\xb6\xb8\xa3\xc5\xa9\xb7\xe9\xb5\xe5"    // 샤그라_마르크룬드
        || m_enemies[enemyIndex].m_type == "\xba\xf3\xc5\xd7\xb8\xa3\xbc\xe8\xb8\xa3\xb1\xd7"    // 빈테르쇠르그
        || m_enemies[enemyIndex].m_type == "\xb3\xaa\xb0\xa1\xbd\xac_\xbe\xc6\xb8\xa3\xbc\xbc\xbd\xba"    // 나가쉬_아르세스
        || m_enemies[enemyIndex].m_type == "\xb4\xd9\xb4\xcf\xbf\xa4_\xc8\xc4\xb7\xb9\xb5\xe5\xb8\xaf\xbc\xd5"    // 다니엘_후레드릭손
        || m_enemies[enemyIndex].m_type == "\xbf\xa5\xc6\xe6\xc0\xfa_\xb6\xf7\xbd\xba\xc5\xb8\xc0\xce"    // 엠펜저_람스타인
        || m_enemies[enemyIndex].m_type == "\xbe\xc6\xb7\xd0_\xbf\xa1\xb9\xd0"    // 아론_에밀
        || m_enemies[enemyIndex].m_type == "\xc4\xed\xbd\xba\xc4\xda_\xbf\xa1\xb9\xd0"    // 쿠스코_에밀
        || m_enemies[enemyIndex].m_type == "\xbf\xa4\xb8\xae\xc0\xda\xba\xa3\xbd\xba_\xb9\xd9\xbc\xd2\xb8\xae"    // 엘리자베스_바소리
        || m_enemies[enemyIndex].m_type == "\xba\xa3\xbe\xee\xb8\xd5"    // 베어먼
        || m_enemies[enemyIndex].m_type == "\xbe\xc7\xbc\xbf_\xb7\xe7\xb5\xf0_\xc6\xe7"    // 악셀_루디_펠
        || m_enemies[enemyIndex].m_type == "\xb3\xeb\xc0\xce""1"    // 노인1
        || m_enemies[enemyIndex].m_type == "\xb3\xeb\xc0\xce""2"    // 노인2
        || m_enemies[enemyIndex].m_type == "\xb3\xeb\xc0\xce""3"    // 노인3
        || m_enemies[enemyIndex].m_type == "\xb3\xeb\xc0\xce""4"    // 노인4
        || m_enemies[enemyIndex].m_type == "\xb3\xeb\xc0\xce""5"    // 노인5
        || m_enemies[enemyIndex].m_type == "\xb3\xeb\xc0\xce""6"    // 노인6
        || m_enemies[enemyIndex].m_type == "\xb7\xb9\xc0\xcc\xb1\xd7\xb6\xf5\xc3\xf7"    // 레이그란츠
        || m_enemies[enemyIndex].m_type == "\xc0\xa9\xb5\xe5\xbf\xa4\xb7\xb9\xb8\xe0\xc5\xbb"    // 윈드엘레멘탈
        || m_enemies[enemyIndex].m_type == "\xbf\xf6\xc5\xcd\xbf\xa4\xb7\xb9\xb8\xe0\xc5\xbb"    // 워터엘레멘탈
        || m_enemies[enemyIndex].m_type == "\xbe\xee\xbd\xba\xbf\xa4\xb7\xb9\xb8\xe0\xc5\xbb"    // 어스엘레멘탈
        || m_enemies[enemyIndex].m_type == "\xc8\xad\xc0\xcc\xbe\xee\xbf\xa4\xb7\xb9\xb8\xe0\xc5\xbb"    // 화이어엘레멘탈
        || m_enemies[enemyIndex].m_type == "\xb0\xed\xb9\xae\xb0\xfc""1"    // 고문관1
        || m_enemies[enemyIndex].m_type == "\xb0\xed\xb9\xae\xb0\xfc""2"    // 고문관2
        || m_enemies[enemyIndex].m_type == "\xb0\xed\xb9\xae\xb0\xfc""3"    // 고문관3
        || m_enemies[enemyIndex].m_type == "\xb0\xed\xb9\xae\xb0\xfc""4"    // 고문관4
        || m_enemies[enemyIndex].m_type == "\xb4\xc1\xb4\xeb\xc0\xce\xb0\xa3"    // 늑대인간
        || m_enemies[enemyIndex].m_type == "\xb1\xab\xb9\xb0\xb0\xc5\xba\xcf"    // 괴물거북
        || m_enemies[enemyIndex].m_type == "\xb0\xa1\xb5\xf0\xbe\xc8"    // 가디안
        || m_enemies[enemyIndex].m_type == "\xb8\xde\xbd\xc3\xbe\xc6"    // 메시아
        || m_enemies[enemyIndex].m_type == "\xba\xf1\xbf\xe4\xb8\xa5""1"    // 비요른1
        || m_enemies[enemyIndex].m_type == "\xba\xf1\xbf\xe4\xb8\xa5""2"    // 비요른2
        || m_enemies[enemyIndex].m_type == "\xba\xf1\xbf\xe4\xb8\xa5""3"    // 비요른3
        || m_enemies[enemyIndex].m_type == "\xba\xf1\xc8\xa6\xb4\xf5"    // 비홀더
        || m_enemies[enemyIndex].m_type == "\xb0\xa1\xb0\xed\xc0\xcf"    // 가고일
        || m_enemies[enemyIndex].m_type == "\xbd\xba\xc7\xce\xc5\xa9\xbd\xba"    // 스핑크스
        || m_enemies[enemyIndex].m_type == "\xc1\xf6\xb3\xd7"    // 지네
        || m_enemies[enemyIndex].m_type == "\xc8\xb2\xc3\xe6"    // 황충
        || m_enemies[enemyIndex].m_type == "\xc6\xbc\xbe\xc6\xb8\xb6\xbd\xba"    // 티아마스
        || m_enemies[enemyIndex].m_type == "\xbb\xe7\xb5\xb5_\xc4\xae"    // 사도_칼
        || m_enemies[enemyIndex].m_type == "\xbb\xe7\xb5\xb5_\xc3\xa2"    // 사도_창
        || m_enemies[enemyIndex].m_type == "\xc0\xaf\xb7\xc9\xb1\xe2\xbb\xe7_\xc3\xa2"    // 유령기사_창
        || m_enemies[enemyIndex].m_type == "\xc0\xaf\xb7\xc9\xb1\xe2\xbb\xe7_\xc4\xae"    // 유령기사_칼
        || m_enemies[enemyIndex].m_type == "\xc1\xa6\xb3\xeb\xbb\xe7")    // 제노사
        return 1;
    return 0;
}
