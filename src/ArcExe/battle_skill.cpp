// battle_skill.cpp - CBattleSkill is one skill (special move) in battle.
// The battle creates it with CArcturusContext::CreateSkill from the skill
// factory. Like CBattleMagic it shows the effects and decides
// who is hit and when; the hit itself is CSession::SkillHit.

#include "Common.h"
#include <math.h>
#include "BattleSkill.h"
#include "Session.h"
#include "Skill.h"
#include "ArcturusFrame.h"
#include "Wave.h"
#include "BattleMagic.h"
#include "RC.h"
#include "Math3d.h"

CBattleSkill::CBattleSkill()
{
    m_skill = -1;
    m_tick = 0;
    m_screenX = 320;
    m_screenY = 240;
    m_illusion = 0;
}

// Slot 6: the skill is not drawn (its effects are); only its screen
// position is updated, for the effects that are placed by it.
void CBattleSkill::Draw(CRC* rc, CMatrix* view)
{
    CVector v;
    float   inv;

    v.Transform(m_pos, *view);
    if (v.z < CLIP_NEAR + 2.0f)
        v.z = CLIP_NEAR + 2.0f;
    inv = 1.0f / (v.z - 2.0f);
    m_screenX = (int)(v.x * inv * rc->m_projScaleX + rc->m_centerX);
    m_screenY = (int)(v.y * inv * rc->m_proj08 + rc->m_centerY);
}

CBattleSkill::~CBattleSkill()
{
}

// Called once after new: start at the user, remember both fighters by
// (index, side), and preload the effects some skills show on the first
// frame.
void CBattleSkill::Init(CBattleActor* user, CBattleActor* target, int skill)
{
    m_pos = user->m_pos;
    m_srcIndex = user->m_slot;
    m_srcIsPlayer = user->m_isParty;
    if (m_srcIsPlayer)
        m_ownerSlot = user->m_slot;
    m_dstIndex = target->m_slot;
    m_dstIsPlayer = target->m_isParty;
    m_skill = skill;
    m_illusion = target->m_hasIllusion;

    switch (m_skill) {
    case 3: case 4: case 0x20: case 0x2B: case 0x2C: case 0x2D:
        target->SpawnEffect(0x3FC);
        break;
    case 9: case 0x38:
        target->SpawnEffect(0x3FA);
        break;
    case 0xA:
        target->SpawnEffect(0x3FA);
        target->SpawnEffect(0x3FA);
        break;
    case 0xB:
        target->SpawnEffect(0x3FA);
        target->SpawnEffect(0x3FA);
        target->SpawnEffect(0x3FA);
        break;
    case 0x12:
        SpawnEffect(0x41F);
        break;
    case 0x13:
        SpawnEffect(0x41F);
        SpawnEffect(0x41E);
        break;
    case 0x14:
        SpawnEffect(0x41F);
        SpawnEffect(0x41E);
        target->SpawnEffect(0x3F9);
        break;
    case 0x19:
        SpawnEffect(0x41E);
        target->SpawnEffect(0x3F9);
        break;
    case 0x29:
        target->Message(0, 0x2735, 3, 0, 0);
        break;
    case 0x3C:
        SpawnEffect(0xD6);
        break;
    case 0x3E:
        target->Message(0, 0x2735, 6, 0, 0);
        break;
    case 0x49:
        SpawnEffect(0x3FF);
        break;
    case 0xA8:
        target->SpawnEffect(0x3FF);
        break;
    case 0x59: case 0x5A: case 0x5B:
        target->SpawnEffect(0xF5);
        break;
    case 0x5C:
        target->SpawnEffect(0xF2);
        break;
    case 0x5D:
        target->SpawnEffect(0x101);
        break;
    case 0x64: case 0x6E:
        SpawnEffect(0x3F9);
        break;
    case 0x6A:
        SpawnEffect(0x3F5);
        break;
    case 0x6B:
        SpawnEffect(0x3F6);
        break;
    case 0x6C:
        target->SpawnEffect(0xF7);
        break;
    case 0x70:
        SpawnEffect(0x3F7);
        break;
    case 0x71:
        SpawnEffect(0x3F8);
        break;
    case 0x72:
        SpawnEffect(0x3F7);
        break;
    case 0x73:
        SpawnEffect(0x3F7);
        break;
    case 0x88:
        SpawnEffect(0xCC);
        break;
    case 0x8A:
        SpawnEffect(0xCC);
        SpawnEffect(0xD5);
        break;
    case 0x8F:
        SpawnEffect(0x41E);
        break;
    case 0x91:
        SpawnEffect(0x3FC);
        break;
    }
}

// Slot 4: one tick of the skill. False ends it.
bool CBattleSkill::Update()
{
    CBattleActor* src = g_session.GetBattleObject(m_srcIndex, m_srcIsPlayer);
    CBattleActor* target = g_session.GetBattleObject(m_dstIndex, m_dstIsPlayer);
    float radius;

    if (!target || !src)
        return false;
    if (m_illusion) {
        target = target->m_illusion;
        if (!target)
            return false;
    }
    m_screenX = src->m_screenX;
    m_screenY = src->m_screenY;
    radius = (float)g_skillTable.GetSkillTypeInfo(m_skill)->range;

    switch (m_skill) {
    case 0:
        m_pos = src->m_pos;
        if (m_tick == 0) {
            Splash((float)g_skillTable.GetSkillTypeInfo(m_skill)->range, m_dstIsPlayer, 0);
            target->SpawnEffect(0x3FF);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x16: case 0x17:
        m_pos = src->m_pos;
        if (m_tick == 0) {
            float dist = target->Distance2d(src->m_pos.x, src->m_pos.z);
            if (radius >= dist) {
                if (g_skillTable.GetSkillTypeInfo(m_skill)->splash)
                    Splash((float)g_skillTable.GetSkillTypeInfo(m_skill)->range, m_dstIsPlayer, 0);
                else
                    g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
                g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
                g_gameFrame->Message(0, 0xD, 2, 0xC, 4);
                SpawnEffect(0x41E);
            } else
                src->Message(0, 0x273F, 0, 0, 0);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x1F: {
        float angle;
        if (m_tick == 0) {
            SpawnEffect(0x7D0);
            m_speed = 1.5f;
            m_pos = src->m_pos;
            m_pos.y = -10.0f;
        }
        FaceTo(target->m_pos.x, target->m_pos.z);
        Walk(m_speed);
        angle = Distance2d(src->m_pos.x, src->m_pos.z) * 9.0f;
        if (angle >= 360.0f)
            angle -= 360.0f;
        if (angle < 0.0f)
            angle += 360.0f;
        if (target->Distance2d(m_pos.x, m_pos.z) >= m_speed) {
            m_pos.x += m_vel.x;
            m_pos.z += m_vel.z;
            // BUG-SKILL-008: angle is in degrees (0-360); convert to radians before calling sin.
            if (m_17C)
                m_pos.y += sin(DegToRad(angle)) * 10.0;
            else
                m_pos.y += -sin(DegToRad(angle)) * 10.0;
        }
        if (target->Distance3d(m_pos.x, m_pos.y, m_pos.z) <= m_speed * 5.0f || m_tick > 120) {
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
            g_gameFrame->Message(0, 0xD, 2, 0xC, 4);
            SpawnEffect(0x41E);
            return false;
        }
        break;
    }
    case 0x24: case 0x25: case 0x26:
        if (m_tick == 0) {
            m_pos = src->m_pos;
            float dist = target->Distance2d(src->m_pos.x, src->m_pos.z);
            if (radius >= dist) {
                g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
                target->SpawnEffect(0x3FC);
            } else
                src->Message(0, 0x273F, 0, 0, 0);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x28:
        if (m_tick == 0) {
            m_pos = src->m_pos;
            float dist = target->Distance2d(src->m_pos.x, src->m_pos.z);
            if (radius >= dist) {
                target->Message(0, 0x2735, 0xD, 0, 0);
                g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            } else
                src->Message(0, 0x273F, 0, 0, 0);
        }
        if (m_tick > 50)
            return false;
        break;
    case 0x2A:
        if (m_tick == 0) {
            target->SpawnEffect(0xE2);
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
        }
        if (m_tick > 50)
            return false;
        break;
    case 0x2F:
        m_pos = src->m_pos;
        if (m_tick == 0) {
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            target->Message(0, 0x2735, 3, 0, 0);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x36:
        if (m_tick == 0) {
            SpawnEffect(0x7D0);
            m_speed = 2.0f;
            m_pos = src->m_pos;
        }
        FaceTo(target->m_pos.x, target->m_pos.z);
        Walk(m_speed);
        if (target->Distance3d(m_pos.x, m_pos.y, m_pos.z) >= m_speed) {
            m_pos.x += m_vel.x;
            m_pos.z += m_vel.z;
        }
        if (target->Distance3d(m_pos.x, m_pos.y, m_pos.z) <= m_speed * 5.0f || m_tick > 120) {
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
            SpawnEffect(0x41E);
            return false;
        }
        break;
    case 0x39:
        m_pos = src->m_pos;
        if (m_tick == 0) {
            float dist = target->Distance2d(src->m_pos.x, src->m_pos.z);
            if (radius >= dist)
                g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            else
                src->Message(0, 0x273F, 0, 0, 0);
        }
        if (m_tick > 50)
            return false;
        break;
    case 0x3A: {
        CVector step;
        float angle;
        CMatrix matrix;
        if (m_tick % 5 == 0) {
            if (m_tick == 0) {
                FaceTo(target->m_pos.x, target->m_pos.z);
                angle = m_rot.y + 180.0f + (m_17C - 1) * 1.5f;
            } else
                angle = m_rot.y + 180.0f;
            if (angle >= 360.0f)
                angle -= 360.0f;
            if (angle < 0.0f)
                angle += 360.0f;
            matrix.SetRotationY(DegToRad(angle));
            step.Rotate(matrix, CVector(0.0f, 0.0f, 5.0f));
            m_pos += step;
            SpawnEffect(0x3FA);
            Splash(10.0f, 1, 0);
        }
        if (m_tick > 60)
            return false;
        break;
    }
    case 0x3B:
        if (m_tick == 0) {
            SpawnEffect(0x7D4);
            m_speed = 2.0f;
            m_pos = src->m_pos;
        }
        FaceTo(target->m_pos.x, target->m_pos.z);
        Walk(m_speed);
        if (target->Distance3d(m_pos.x, m_pos.y, m_pos.z) >= m_speed) {
            m_pos.x += m_vel.x;
            m_pos.z += m_vel.z;
        }
        Splash(10.0f, 1, 0);
        if (target->Distance3d(m_pos.x, m_pos.y, m_pos.z) <= m_speed * 5.0f || m_tick > 120) {
            g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
            SpawnEffect(0x41E);
            return false;
        }
        break;
    case 0x40:
        m_pos = src->m_pos;
        if (m_tick == 0) {
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            target->Message(0, 0x2735, 5, 0, 0);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x45:
        m_pos = src->m_pos;
        if (m_tick == 0) {
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            target->SpawnEffect(0x3FF);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x48: {
        CVector step;
        float angle;
        CMatrix matrix;
        if (m_tick == 0 && m_17C == 15)
            SpawnEffect(0x3F9);
        if (m_tick % 5 == 0 && m_tick >= 10 && m_17C != 15) {
            angle = (m_17C + 1) * 22.5f;
            if (angle >= 360.0f)
                angle -= 360.0f;
            if (angle < 0.0f)
                angle += 360.0f;
            matrix.SetRotationY(DegToRad(angle));
            step.Rotate(matrix, CVector(0.0f, 0.0f, 7.0f));
            m_pos += step;
            SpawnEffect(0x3FF);
        }
        if (m_tick == 50) {
            if (m_17C == 15)
                target->SpawnEffect(0xD8);
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
        }
        if (m_tick > 200)
            return false;
        break;
    }
    case 0x49: {
        CVector step;
        float angle;
        CMatrix matrix;
        if (m_tick == 0 && m_17C == 15)
            SpawnEffect(0x3F9);
        if (m_tick % 5 == 0 && m_tick >= 10 && m_17C != 15) {
            angle = (m_17C + 1) * 22.5f;
            if (angle >= 360.0f)
                angle -= 360.0f;
            if (angle < 0.0f)
                angle += 360.0f;
            matrix.SetRotationY(DegToRad(angle));
            step.Rotate(matrix, CVector(0.0f, 0.0f, 7.0f));
            m_pos += step;
            SpawnEffect(0x3FF);
        }
        if (m_tick == 50)
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
        if (m_tick > 200)
            return false;
        break;
    }
    case 0x4A:
        m_pos = src->m_pos;
        if (m_tick == 0) {
            target->SpawnEffect(0xD8);
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            g_gameFrame->Message(0, 4, 1, 1, 1);
            SpawnEffect(0x41E);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x4B:
        m_pos = src->m_pos;
        if (m_tick == 0) {
            target->Message(0, 0x2735, 6, 0, 0);
            g_gameFrame->Message(0, 4, 1, 1, 1);
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
        }
        // BUG-SKILL-010: end the one-shot skill object after 1000 ticks like sibling cases.
        if (m_tick > 1000)
            return false;
        break;
    case 0x4C:
        if (m_tick == 0) {
            m_pos = src->m_pos;
            float dist = target->Distance2d(src->m_pos.x, src->m_pos.z);
            if (radius >= dist)
                g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            else
                src->Message(0, 0x273F, 0, 0, 0);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x4D:
        m_pos = src->m_pos;
        if (m_tick == 0) {
            float dist = target->Distance2d(src->m_pos.x, src->m_pos.z);
            if (radius >= dist) {
                Splash((float)g_skillTable.GetSkillTypeInfo(m_skill)->range, m_dstIsPlayer, 0);
                target->SpawnEffect(0xD8);
                g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
                SpawnEffect(0x41E);
            } else
                src->Message(0, 0x273F, 0, 0, 0);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x50: {
        CVector step;
        float angle;
        CMatrix matrix;
        if (m_tick % 5 == 0) {
            if (m_tick == 0)
                angle = (m_17C + 1) * 45.0f;
            else
                angle = (m_17C + 1) * 45.0f - m_tick * 4;
            if (angle >= 360.0f)
                angle -= 360.0f;
            if (angle < 0.0f)
                angle += 360.0f;
            matrix.SetRotationY(DegToRad(angle));
            if (m_tick == 0)
                step.Rotate(matrix, CVector(0.0f, 0.0f, 5.0f));
            else
                step.Rotate(matrix, CVector(0.0f, 0.0f, m_tick / 5 * 5));
            m_pos += step;
            SpawnEffect(0x3FF);
            Splash(10.0f, 1, 0);
        }
        if (m_tick > 100)
            return false;
        break;
    }
    case 0x52:
        m_pos = src->m_pos;
        if (m_tick == 0)
            target->SpawnEffect(0x3F9);
        if (m_tick == 20) {
            target->SpawnEffect(0xD8);
            g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
            SpawnEffect(0x41E);
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x53: {
        CVector step;
        float angle;
        CMatrix matrix;
        if (m_tick % 4 == 0) {
            if (m_tick == 0)
                FaceTo(target->m_pos.x, target->m_pos.z);
            angle = m_rot.y + 180.0f + m_tick / 4 * ((m_17C - 2) * 5.0f);
            if (angle >= 360.0f)
                angle -= 360.0f;
            if (angle < 0.0f)
                angle += 360.0f;
            matrix.SetRotationY(DegToRad(angle));
            step.Rotate(matrix, CVector(0.0f, 0.0f, m_tick / 4 * 5));
            m_pos += step;
            SpawnEffect(0x3FF);
        }
        if (m_tick == 50)
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
        if (m_tick > 120)
            return false;
        break;
    }
    case 0x54:
        if (m_tick == 0) {
            SpawnEffect(0x7D4);
            m_speed = 2.0f;
            m_pos = src->m_pos;
        }
        FaceTo(target->m_pos.x, target->m_pos.z);
        Walk(m_speed);
        if (target->Distance3d(m_pos.x, m_pos.y, m_pos.z) >= m_speed) {
            m_pos.x += m_vel.x;
            m_pos.z += m_vel.z;
        }
        if (target->Distance3d(m_pos.x, m_pos.y, m_pos.z) <= m_speed * 5.0f || m_tick > 120) {
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
            SpawnEffect(0x41E);
            return false;
        }
        break;
    case 0x55:
        m_pos = src->m_pos;
        if (m_tick % 10 == 0 && m_tick < 40) {
            target->SpawnEffect(0x7D2);
            g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
            SpawnEffect(0x41E);
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x56: case 0x57: case 0x58: {
        CVector step;
        float angle;
        CMatrix matrix;
        if (m_tick % 4 == 0) {
            if (m_tick == 0) {
                FaceTo(target->m_pos.x, target->m_pos.z);
                angle = m_rot.y + 180.0f + (m_17C - 1) * 5.0f;
            } else
                angle = m_rot.y + 180.0f;
            if (angle >= 360.0f)
                angle -= 360.0f;
            if (angle < 0.0f)
                angle += 360.0f;
            matrix.SetRotationY(DegToRad(angle));
            step.Rotate(matrix, CVector(0.0f, 0.0f, 3.0f));
            m_pos += step;
            switch (m_skill) {
            case 0x56:
                SpawnEffect(0x3FA);
                break;
            case 0x57:
                SpawnEffect(0x3FB);
                break;
            case 0x58:
                SpawnEffect(0x3FC);
                break;
            default:
                SpawnEffect(0x3FF);
                break;
            }
            Splash(10.0f, 1, 0);
            g_gameFrame->Message(0, 4, 1, 1, 2);
        }
        if (m_tick > 60)
            return false;
        break;
    }
    case 0x59: case 0x5A: case 0x5B: case 0x5C: case 0x5D:
        if (m_tick == 0) {
            target->Message(0, 0x2735, 0xC, 0, 0);
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x5F:
        if (m_tick == 0) {
            m_pos = target->m_pos;
            target->SpawnEffect(0xD8);
            Splash(30.0f, 0, 0);
            g_gameFrame->Message(0, 4, 2, 1, 0);
            SpawnEffect(0x3F9);
            SpawnEffect(0x41E);
        }
        if (m_tick > 100)
            return false;
        break;
    case 0x60:
        m_pos = src->m_pos;
        if (m_tick == 0) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xbd\xc3\xc1\xee" "2-\xbd\xd6\xc0\xe5\xc6\xc4\xc6\xf8\xc6\xc4.wav");
#else
            PlayWave("sizz2-ssjapaboom.wav");
#endif
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            g_gameFrame->Message(0, 4, 1, 1, 2);
            target->SpawnEffect(0x3FA);
        }
        if (m_tick > 1000)
            return false;
        break;
        m_tick = 0;
    case 0x64:
        if (m_tick == 0) {
            g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
            g_gameFrame->Message(0, 0xD, 2, 0xC, 1);
            SpawnEffect(0x41E);
            Splash(35.0f, 0, 0);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x66: {
        CVector step;
        CMatrix mat;
        if (m_tick == 0) {
            FaceTo(target->m_pos.x, target->m_pos.z);
            mat.SetRotationY(DegToRad(m_rot.y + 180.0f));
            step.Rotate(mat, CVector(0.0f, 0.0f, 15.0f));
            m_pos += step;
            SpawnEffect(0xD8);
            Splash(30.0f, 0, 0);
            g_gameFrame->Message(0, 4, 1, 1, 2);
            SpawnEffect(0x41E);
        }
        if (m_tick > 100)
            return false;
        break;
    }
    case 0x6A: case 0x6B:
        if (m_tick == 0) {
            SpawnEffect(0x3EF);
            m_vel.y = -0.7f;
            m_inAir = 1;
            m_pos.y = src->m_pos.y - 7.0f;
        }
        if (!m_inAir) {
            m_vel.y = -m_vel.y / 5.0f;
            m_inAir = 1;
        }
        Fall(0.2f);
        if (Distance2d(src->m_destX, src->m_destZ) <= m_speed * 5.0f || m_tick > 120) {
            if (m_tick % 20 == 0 && m_tick > 10) {
                if (Splash(15.0f, 0, 0))
                    return false;
                if (Splash(15.0f, 1, 0))
                    return false;
            }
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x6C:
        if (m_tick == 0) {
            SpawnEffect(0x3F0);
            m_vel.y = -1.5f;
            m_inAir = 1;
            m_pos.y = src->m_pos.y - 7.0f;
        }
        if (!m_inAir) {
            m_vel.y = -m_vel.y / 5.0f;
            m_inAir = 1;
        }
        Fall(0.2f);
        if (Distance2d(src->m_destX, src->m_destZ) <= m_speed * 5.0f || m_tick > 120) {
            if (m_tick % 30 == 0) {
                Splash(15.0f, 0, 0);
                Splash(15.0f, 1, 0);
            }
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x6E:
        if (m_tick == 0) {
            Splash(40.0f, 0, 0);
            g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
            SpawnEffect(0x41E);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x70:
        if (m_tick == 0) {
            m_speed = 3.0f;
            m_vel.y = -0.7f;
            m_inAir = 1;
        }
        FaceTo(target->m_pos.x, target->m_pos.z);
        Walk(m_speed);
        if (target->Distance2d(m_pos.x, m_pos.z) >= m_speed) {
            m_pos.x += m_vel.x;
            m_pos.z += m_vel.z;
        }
        Fall(0.2f);
        if (target->Distance3d(m_pos.x, m_pos.y, m_pos.z) <= m_speed * 5.0f || m_tick > 120)
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
        if (m_tick > 1000)
            return false;
        break;
    case 0x71:
        if (m_tick == 0) {
            m_speed = 3.0f;
            m_vel.y = -0.7f;
            m_inAir = 1;
            m_pos.y = src->m_pos.y + 7.0f;
        }
        if (!m_inAir) {
            m_vel.y = -m_vel.y / 5.0f;
            m_inAir = 1;
        }
        FaceTo(target->m_pos.x, target->m_pos.z);
        Walk(m_speed);
        if (target->Distance2d(m_pos.x, m_pos.z) >= m_speed) {
            m_pos.x += m_vel.x;
            m_pos.z += m_vel.z;
        }
        Fall(0.2f);
        if (target->Distance3d(m_pos.x, m_pos.y, m_pos.z) <= m_speed * 5.0f || m_tick > 120)
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
        if (m_tick > 1000)
            return false;
        break;
    case 0x72:
        if (m_tick == 0) {
            m_vel.y = -0.7f;
            m_inAir = 1;
            m_pos.y = src->m_pos.y + 7.0f;
        }
        if (!m_inAir) {
            m_vel.y = -m_vel.y / 5.0f;
            m_inAir = 1;
        }
        Fall(0.2f);
        if (Distance2d(src->m_destX, src->m_destZ) <= m_speed * 5.0f || m_tick > 120) {
            Splash(10.0f, 0, 0);
            Splash(10.0f, 1, 0);
        }
        if (m_tick > 30 && m_tick % 10 == 0) {
            Splash(10.0f, 0, 0);
            Splash(10.0f, 1, 0);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x73:
        if (m_tick == 0) {
            m_speed = 3.0f;
            m_vel.y = -0.7f;
            m_inAir = 1;
            m_pos.y = src->m_pos.y + 7.0f;
        }
        if (!m_inAir) {
            m_vel.y = -m_vel.y / 5.0f;
            m_inAir = 1;
        }
        FaceTo(target->m_pos.x, target->m_pos.z);
        Walk(m_speed);
        if (target->Distance2d(m_pos.x, m_pos.z) >= m_speed) {
            m_pos.x += m_vel.x;
            m_pos.z += m_vel.z;
        }
        Fall(0.2f);
        if (target->Distance3d(m_pos.x, m_pos.y, m_pos.z) <= m_speed * 5.0f || m_tick > 120)
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
        if (m_tick > 1000)
            return false;
        break;
    case 0x74:
        m_pos = src->m_pos;
        if (m_tick == 0) {
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            target->SpawnEffect(0x3F8);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x75:
        m_pos = src->m_pos;
        if (m_tick == 0) {
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            target->SpawnEffect(0x3F8);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x76:
        m_pos = src->m_pos;
        if (m_tick == 0) {
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            target->SpawnEffect(0x3F8);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x77:
        m_pos = src->m_pos;
        if (m_tick == 0) {
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            target->SpawnEffect(0x3F8);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x7F:
        if (m_tick == 0) {
            m_pos = src->m_pos;
            float dist = target->Distance2d(src->m_pos.x, src->m_pos.z);
            if (radius >= dist) {
                g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
                target->SpawnEffect(0x3FB);
                g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
                g_gameFrame->Message(0, 0xD, 4, 8, 3);
                SpawnEffect(0x41E);
            } else
                src->Message(0, 0x273F, 0, 0, 0);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x80:
        if (m_tick == 0) {
            m_pos = src->m_pos;
            float dist = target->Distance2d(src->m_pos.x, src->m_pos.z);
            if (radius >= dist) {
                g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
                target->SpawnEffect(0x3FB);
                g_gameFrame->Message(0, 4, 1, 1, 2);
                SpawnEffect(0x41E);
            } else
                src->Message(0, 0x273F, 0, 0, 0);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x81:
        if (m_tick == 0) {
            m_pos = src->m_pos;
            float dist = target->Distance2d(src->m_pos.x, src->m_pos.z);
            if (radius >= dist) {
                g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
                target->SpawnEffect(0x3FA);
                g_gameFrame->Message(0, 4, 1, 1, 2);
                SpawnEffect(0x41E);
            } else
                src->Message(0, 0x273F, 0, 0, 0);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x82:
        if (m_tick == 0) {
            m_pos = src->m_pos;
            float dist = target->Distance2d(src->m_pos.x, src->m_pos.z);
            if (radius >= dist) {
                g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
                target->SpawnEffect(0x3FA);
                target->SpawnEffect(0x3FA);
                g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
                SpawnEffect(0x41E);
            } else
                src->Message(0, 0x273F, 0, 0, 0);
        }
        if (m_tick > 20)
            return false;
        break;
    case 0x83:
        m_pos = src->m_pos;
        if (m_tick == 0) {
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            target->SpawnEffect(0xFD);
            g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
            SpawnEffect(0x41E);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x84:
        m_pos = src->m_pos;
        if (m_tick == 0) {
            target->SpawnEffect(0x103);
            target->SpawnEffect(0x103);
            target->SpawnEffect(0x103);
        }
        if (m_tick == 5) {
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            g_gameFrame->Message(0, 0xD, 4, 8, 3);
            g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
            SpawnEffect(0x41E);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x86:
        m_pos = src->m_pos;
        if (m_tick == 0) {
            float dist = target->Distance2d(src->m_pos.x, src->m_pos.z);
            if (radius >= dist) {
                g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
                target->SpawnEffect(0x3FC);
                g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
                SpawnEffect(0x41E);
            } else
                src->Message(0, 0x273F, 0, 0, 0);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x87:
        m_pos = src->m_pos;
        if (m_tick == 0) {
            float dist = target->Distance2d(src->m_pos.x, src->m_pos.z);
            if (radius >= dist) {
                g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
                target->SpawnEffect(0xF2);
                g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
                SpawnEffect(0x41E);
            } else
                src->Message(0, 0x273F, 0, 0, 0);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x89:
        if (m_tick == m_17C) {
            SpawnEffect(0x7D4);
            FaceTo(target->m_pos.x, target->m_pos.z);
            m_rot.y = m_17C / 10 * 72;
        }
        if (m_tick > m_17C && m_tick < m_17C + 30) {
            m_speed = 0.5f;
            m_rot.y = m_17C / 10 * 72;
            Walk(m_speed);
            m_pos.x += m_vel.x;
            m_pos.z += m_vel.z;
            m_rot.y = m_17C / 10 * 72 + (m_tick - m_17C / 10) * 12;
            if (m_rot.y > 360.0f)
                m_rot.y -= 360.0f;
        }
        if (m_tick > m_17C + 30) {
            FaceTo(target->m_pos.x, target->m_pos.z);
            m_speed = 2.5f;
            Walk(m_speed);
            if (target->Distance2d(m_pos.x, m_pos.z) >= m_speed) {
                m_pos.x += m_vel.x;
                m_pos.z += m_vel.z;
            }
            if (target->Distance2d(m_pos.x, m_pos.z) <= m_speed * 5.0f || m_tick > 1000) {
                g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
                g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
                SpawnEffect(0x41E);
                target->SpawnEffect(0x3FB);
                return false;
            }
        }
        if (m_tick > 500)
            return false;
        break;
    case 0x8B:
        // BUG-BATTLE-027: Death Penalty fired on every frame (0..1000), killing its target repeatedly.
        if (m_tick == 0) {
            target->SpawnEffect(0xD3);
            m_pos = src->m_pos;
            float dist = target->Distance2d(src->m_pos.x, src->m_pos.z);
            if (radius >= dist) {
                g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
                SpawnEffect(0x41E);
                g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            } else
                src->Message(0, 0x273F, 0, 0, 0);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x8D:
        m_pos = src->m_pos;
        if (m_tick == 0) {
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
            g_gameFrame->Message(0, 0xD, 4, 8, 1);
            SpawnEffect(0x41E);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x8E: {
        CVector step;
        CMatrix mat;
        if (m_tick == 0) {
            FaceTo(target->m_pos.x, target->m_pos.z);
            mat.SetRotationY(DegToRad(m_rot.y + 180.0f));
            step.Rotate(mat, CVector(0.0f, 0.0f, 5.0f));
            m_pos += step;
            SpawnEffect(0x3FF);
            float dist = target->Distance2d(src->m_pos.x, src->m_pos.z);
            if (radius >= dist) {
                g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
                g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
                SpawnEffect(0x41E);
            } else
                src->Message(0, 0x273F, 0, 0, 0);
        }
        if (m_tick > 0 && m_tick % 5 == 0 && m_tick < 60) {
            mat.SetRotationY(DegToRad(m_rot.y + 180.0f));
            step.Rotate(mat, CVector(0.0f, 0.0f, 5.0f));
            m_pos += step;
            SpawnEffect(0x3FF);
        }
        if (m_tick > 100)
            return false;
        break;
    }
    case 0x8F:
        if (m_tick == 0) {
            g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
            SpawnEffect(0x41E);
            for (int i = 0; i < 6; i++) {
                if (g_session.m_enemies[i].m_battleObj) {
                    CBattleActor* enemy = g_session.m_enemies[i].m_battleObj;
                    if (enemy && enemy->Distance3d(m_pos.x, m_pos.y, m_pos.z) < 35.0f) {
                        g_session.SkillHit(m_srcIndex, m_srcIsPlayer, enemy->m_slot, enemy->m_isParty, m_skill, this, m_illusion);
                        enemy->SpawnEffect(0x108);
                        enemy->SpawnEffect(0x108);
                    }
                }
            }
        }
        if (m_tick > 30)
            return false;
        break;
    case 0x91:
        if (m_tick == 0) {
            m_pos = src->m_pos;
            float dist = target->Distance2d(src->m_pos.x, src->m_pos.z);
            if (radius >= dist) {
                g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
                target->SpawnEffect(0xD3);
                g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
                SpawnEffect(0x41E);
            } else
                src->Message(0, 0x273F, 0, 0, 0);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x92:
        if (m_tick == 0) {
            m_pos = src->m_pos;
            float dist = target->Distance2d(src->m_pos.x, src->m_pos.z);
            if (radius >= dist) {
                g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
                target->SpawnEffect(0xCC);
                g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
                SpawnEffect(0x41E);
            } else
                src->Message(0, 0x273F, 0, 0, 0);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x93:
        if (m_tick == 0) {
            m_pos = src->m_pos;
            float dist = target->Distance2d(src->m_pos.x, src->m_pos.z);
            if (radius >= dist) {
                g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
                target->SpawnEffect(0x3F2);
                g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
                SpawnEffect(0x41E);
            } else
                src->Message(0, 0x273F, 0, 0, 0);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x94:
        if (m_tick == m_17C * 20 && m_tick <= 120) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xba\xf2\xb5\xf0\xc6\xdb" "2.wav");
#else
            PlayWave("bgdife2.wav");
#endif
            SpawnEffect(0x7D4);
            SpawnEffect(0x41E);
            g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
        }
        if (m_tick >= 140) {
            FaceTo(target->m_pos.x, target->m_pos.z);
            m_speed = 2.5f;
            Walk(m_speed);
            if (target->Distance2d(m_pos.x, m_pos.z) >= m_speed) {
                m_pos.x += m_vel.x;
                m_pos.z += m_vel.z;
            }
            if (target->Distance2d(m_pos.x, m_pos.z) <= m_speed * 5.0f || m_tick > 1000) {
                g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
                g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
                g_gameFrame->Message(0, 0xD, 4, 8, 4);
                SpawnEffect(0x41F);
                return false;
            }
        }
        if (m_tick > 300)
            return false;
        break;
    case 0x95:
        if (m_tick == 0) {
            m_pos = src->m_pos;
            float dist = target->Distance2d(src->m_pos.x, src->m_pos.z);
            if (radius >= dist) {
                g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
                target->SpawnEffect(0x3FB);
                target->SpawnEffect(0x103);
                g_gameFrame->Message(0, 0xE, 0xF, 0, 0);
                g_gameFrame->Message(0, 0xD, 4, 0x10, 3);
                SpawnEffect(0x41E);
            } else
                src->Message(0, 0x273F, 0, 0, 0);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x97:
        if (m_tick == 0) {
            g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
            SpawnEffect(0x41E);
            SpawnEffect(0x41F);
            for (int i = 0; i < 6; i++) {
                if (g_session.m_enemies[i].m_battleObj) {
                    CBattleActor* enemy = g_session.m_enemies[i].m_battleObj;
                    if (enemy && enemy->Distance3d(m_pos.x, m_pos.y, m_pos.z) < 50.0f) {
                        g_session.SkillHit(m_srcIndex, m_srcIsPlayer, enemy->m_slot, enemy->m_isParty, m_skill, this, m_illusion);
                        enemy->SpawnEffect(0x103);
                        enemy->SpawnEffect(0x103);
                    }
                }
            }
            SpawnEffect(0x3F9);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x98:
        if (m_tick == 0) {
            m_pos = src->m_pos;
            float dist = target->Distance2d(src->m_pos.x, src->m_pos.z);
            if (radius >= dist) {
                g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
                target->SpawnEffect(0x3FB);
                g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
                SpawnEffect(0x41E);
            } else
                src->Message(0, 0x273F, 0, 0, 0);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x99:
        if (m_tick == 0)
            SpawnEffect(0x41D);
        m_pos.y -= 4.0f;
        if (m_tick == 80) {
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            target->SpawnEffect(0x103);
            g_gameFrame->Message(0, 0xD, 2, 0xC, 4);
            g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
            SpawnEffect(0x41E);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0x9A:
        if (m_tick == 0) {
            g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            SpawnEffect(0x41E);
        }
        // BUG-SKILL-010: end the one-shot skill object after 1000 ticks like sibling cases.
        if (m_tick > 1000)
            return false;
        break;
        m_tick = 0;
    case 0x9D:
        if (m_tick == 0) {
            m_pos = src->m_pos;
            float dist = target->Distance2d(src->m_pos.x, src->m_pos.z);
            if (radius >= dist) {
                g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
                target->SpawnEffect(0x3FA);
                g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
                SpawnEffect(0x41E);
            } else
                src->Message(0, 0x273F, 0, 0, 0);
        }
        // BUG-SKILL-010: end the one-shot skill object after 1000 ticks like sibling cases.
        if (m_tick > 1000)
            return false;
        break;
        m_tick = 0;
    case 0x9E:
        if (m_tick % 10 == 0 && m_tick < 120)
            SpawnEffect(0x41F);
        if (m_tick == 0)
            SpawnEffect(0x402);
        if (m_tick == 20)
            SpawnEffect(0x404);
        if (m_tick == 40)
            SpawnEffect(0x405);
        if (m_tick == 60)
            SpawnEffect(0x403);
        if (m_tick == 80)
            SpawnEffect(0x406);
        if (m_tick == 100) {
            g_gameFrame->Message(0, 0xE, 0xF, 0, 0);
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            SpawnEffect(0x41E);
        }
        if (m_tick >= 100 && m_tick % 5 == 0 && m_tick <= 130)
            SpawnEffect(0x41F);
        if (m_tick > 1000)
            return false;
        break;
    case 0x9F:
        m_pos = src->m_pos;
        if (m_tick == 0) {
            m_pos = src->m_pos;
            float dist = target->Distance2d(src->m_pos.x, src->m_pos.z);
            if (radius >= dist) {
                g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
                target->SpawnEffect(0x103);
                g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
                SpawnEffect(0x41E);
            } else
                src->Message(0, 0x273F, 0, 0, 0);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0xA0:
        m_speed = 1.5f;
        if (m_tick == m_17C) {
            SpawnEffect(0x7D0);
            FaceTo(target->m_pos.x, target->m_pos.z);
        }
        if (m_tick == 70) {
            FaceTo(target->m_pos.x, target->m_pos.z);
            target->Message(0, 0x2735, 3, 0, 0);
        }
        if (m_tick > m_17C + 120) {
            FaceTo(target->m_pos.x, target->m_pos.z);
            Walk(m_speed);
            if (target->Distance2d(m_pos.x, m_pos.z) >= m_speed) {
                m_pos.x += m_vel.x;
                m_pos.z += m_vel.z;
            }
            if (target->Distance2d(m_pos.x, m_pos.z) <= m_speed * 5.0f || m_tick > 300) {
                g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
                g_gameFrame->Message(0, 4, 1, 1, 0);
                SpawnEffect(0x41E);
                return false;
            }
            if (m_tick > 500)
                return false;
        }
        break;
    case 0xA1:
        if (m_tick == 0) {
            CArcturusEffect* eff = target->SpawnEffect(0xE4);
            src->m_pos.y -= 7.0f;
            eff->m_targetPos = src->m_pos;
        }
        if (m_tick >= 30) {
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            g_gameFrame->Message(0, 4, 1, 1, 0);
            SpawnEffect(0x41E);
            target->SpawnEffect(0xD8);
            return false;
        }
        break;
    case 0xA2:
        if (m_tick == 0) {
            SpawnEffect(0x44);
            m_speed = 1.5f;
            m_pos.y = src->m_pos.y + 7.0f;
        }
        FaceTo(target->m_pos.x, target->m_pos.z);
        Walk(m_speed);
        if (target->Distance2d(m_pos.x, m_pos.z) >= m_speed) {
            m_pos.x += m_vel.x;
            m_pos.z += m_vel.z;
        }
        if (target->Distance2d(m_pos.x, m_pos.z) <= m_speed * 5.0f || m_tick > 120) {
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
            SpawnEffect(0x41E);
            return false;
        }
        break;
    case 0xA3:
        m_speed = 3.0f;
        if (m_tick == 0) {
            m_pos.y -= 7.0f;
            m_pos = src->m_pos;
            SpawnEffect(0x3FB);
        }
        FaceTo(target->m_pos.x, target->m_pos.z);
        Walk(m_speed);
        if (target->Distance2d(m_pos.x, m_pos.z) >= m_speed) {
            m_pos.x += m_vel.x;
            m_pos.z += m_vel.z;
        }
        if (target->Distance2d(m_pos.x, m_pos.z) < 5.0f || m_tick > 120) {
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
            SpawnEffect(0x41E);
            return false;
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0xA4:
        if (m_tick == 0) {
            g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
            SpawnEffect(0x41E);
            for (int i = 0; i < 6; i++) {
                if (g_session.m_enemies[i].m_battleObj) {
                    CBattleActor* enemy = g_session.m_enemies[i].m_battleObj;
                    if (enemy && enemy->Distance3d(m_pos.x, m_pos.y, m_pos.z) < 35.0f) {
                        g_session.SkillHit(m_srcIndex, m_srcIsPlayer, enemy->m_slot, enemy->m_isParty, m_skill, this, m_illusion);
                        enemy->SpawnEffect(0xD8);
                    }
                }
            }
        }
        if (m_tick > 30)
            return false;
        break;
    case 0xA5:
        if (m_tick == 0)
            SpawnEffect(0x41D);
        m_pos.y -= 4.0f;
        if (m_tick == 80) {
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            target->SpawnEffect(0x103);
            g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
            SpawnEffect(0x41E);
        }
        if (m_tick > 1000)
            return false;
        break;
        m_tick = 0;
        m_tick = 0;
    case 0xA9:
        m_pos = src->m_pos;
        if (m_tick == 0) {
            m_rot.y = src->m_rot.y;
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            SpawnEffect(0x407);
            target->SpawnEffect(0x3FC);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0xAA:
        m_pos = src->m_pos;
        if (m_tick == 0) {
            m_rot.y = src->m_rot.y;
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            SpawnEffect(0x407);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0xAB:
        m_pos = src->m_pos;
        if (m_tick == 0)
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
        if (m_tick > 1000)
            return false;
        break;
    case 0xAC:
        m_pos = src->m_pos;
        if (m_tick == 0) {
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            target->SpawnEffect(0xD3);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0xAD:
        m_pos = src->m_pos;
        if (m_tick == 0) {
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            target->SpawnEffect(0x3FC);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0xAE:
        m_pos = src->m_pos;
        if (m_tick == 0) {
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            target->SpawnEffect(0x3FD);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0xAF:
        m_pos = src->m_pos;
        if (m_tick == 0) {
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            target->SpawnEffect(0x3FC);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0xB6:
        m_pos = src->m_pos;
        if (m_tick == 0) {
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            target->SpawnEffect(0x3FC);
        }
        if (m_tick > 1000)
            return false;
        break;
    case 0xB7:
        m_pos = src->m_pos;
        if (m_tick == 0)
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
        if (m_tick > 1000)
            return false;
        break;
    case 0xB8:
        if (m_tick == 0)
            g_gameFrame->Message(0, 0xE, 0x1E, 0, 0);
        if (m_tick == m_17C) {
            FaceTo(target->m_pos.x, target->m_pos.z);
            SpawnEffect(0xD8);
        }
        if (m_tick > m_17C + 40)
            return false;
        break;
    case 0xB9:
        if (m_tick == 0) {
            SpawnEffect(0x7D0);
            m_speed = 2.0f;
            m_pos = src->m_pos;
            m_pos.y = -15.0f;
        }
        FaceTo(target->m_pos.x, target->m_pos.z);
        Walk(m_speed);
        if (target->Distance2d(m_pos.x, m_pos.z) >= m_speed) {
            m_pos.x += m_vel.x;
            m_pos.z += m_vel.z;
            m_pos.y += 0.5f;
        }
        if (target->Distance2d(m_pos.x, m_pos.z) <= m_speed * 5.0f || m_tick > 120) {
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
            target->SpawnEffect(0x103);
            SpawnEffect(0x41E);
            return false;
        }
        break;
    case 0xBB:
        if (m_tick == 0) {
            SpawnEffect(0x3FC);
            m_speed = 2.0f;
            m_pos = src->m_pos;
            m_pos.y = -10.0f;
        }
        FaceTo(target->m_pos.x, target->m_pos.z);
        Walk(m_speed);
        // BUG-SKILL-009: measure distance using the skill object's own m_pos.z, not target->m_pos.z.
        if (target->Distance3d(m_pos.x, m_pos.y, m_pos.z) >= m_speed) {
            m_pos.x += m_vel.x;
            m_pos.z += m_vel.z;
        }
        if (target->Distance3d(m_pos.x, m_pos.y, m_pos.z) <= m_speed * 5.0f || m_tick > 120) {
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
            SpawnEffect(0x41E);
            return false;
        }
        break;
    case 0xBC:
        if (m_tick == 0) {
            target->SpawnEffect(0x3FC);
            target->SpawnEffect(0x3FC);
            target->SpawnEffect(0x3FC);
            target->SpawnEffect(0x3FC);
            target->SpawnEffect(0x3FC);
            g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
            SpawnEffect(0x41E);
            g_gameFrame->Message(0, 0xE, 0xA, 0, 0);
            g_gameFrame->Message(0, 0xD, 2, 0xC, 4);
        }
        // no break: falls into the default
    default:
        m_pos = src->m_pos;
        if (m_tick == 0) {
            float dist = target->Distance2d(src->m_pos.x, src->m_pos.z);
            if (radius >= dist) {
                if (g_skillTable.GetSkillTypeInfo(m_skill)->splash)
                    Splash((float)g_skillTable.GetSkillTypeInfo(m_skill)->range, m_dstIsPlayer, 0);
                else
                    g_session.SkillHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer, m_skill, this, m_illusion);
                g_gameFrame->Message(0, 4, 1, 1, 2);
                SpawnEffect(0x41E);
            } else
                src->Message(0, 0x273F, 0, 0, 0);
        }
        if (m_tick > 1000)
            return false;
        break;
    }
    m_tick++;
    return true;
}

void CBattleSkill::Slot10()
{
}

// Hits every fighter of one side (side != 0: the party) within radius of
// the skill, except exclude and anybody knocked out (0x272B) or in state
// 0x2760 or 0x2718. Returns whether anybody was hit.
bool CBattleSkill::Splash(float radius, int side, CBattleActor* exclude)
{
    bool          bHit;
    int           slot;
    int           k;
    CBattleActor* obj;
    CBattleActor* enemy;

    bHit = false;
    if (side) {
        for (k = 0; k < g_session.m_battlePartyCount; k++) {
            if (g_session.m_chars[g_session.m_party[k]].m_battleObj
                && g_session.m_chars[g_session.m_party[k]].m_battleObj->m_state != BATTLE_STATE_DOWN
                && g_session.m_chars[g_session.m_party[k]].m_battleObj->m_state != 0x2760
                && g_session.m_chars[g_session.m_party[k]].m_battleObj->m_state != 0x2718) {
                obj = g_session.m_chars[g_session.m_party[k]].m_battleObj;
                if (exclude != obj && obj->Distance3d(m_pos.x, m_pos.y, m_pos.z) < radius) {
                    g_session.SkillHit(m_srcIndex, m_srcIsPlayer, obj->m_slot, obj->m_isParty,
                                       m_skill, this, m_illusion);
                    bHit = true;
                }
            }
        }
    } else {
        for (slot = 0; slot < 6; slot++) {
            if (g_session.m_enemies[slot].m_battleObj
                && g_session.m_enemies[slot].m_battleObj->m_state != BATTLE_STATE_DOWN
                && g_session.m_enemies[slot].m_battleObj->m_state != 0x2760
                && g_session.m_enemies[slot].m_battleObj->m_state != 0x2718) {
                enemy = g_session.m_enemies[slot].m_battleObj;
                if (exclude != enemy && enemy->Distance3d(m_pos.x, m_pos.y, m_pos.z) < radius) {
                    g_session.SkillHit(m_srcIndex, m_srcIsPlayer, enemy->m_slot,
                                       enemy->m_isParty, m_skill, this, m_illusion);
                    bHit = true;
                }
            }
        }
    }
    return bHit;
}

// Slot 5, the same body as CBattleItem::Message. 0x2713 is the target's
// reply to a hit (a = damage): show a hit spark sized by the damage.
void CBattleSkill::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CArcturusActor* pActor = (CArcturusActor*)sender;

    switch (msg) {
    case 0x2E:
        CBattleObject::Message(sender, msg, a, b, c);
        break;
    case 0x2713:
        if (pActor == NULL)
            break;
        if (a < 50)
            pActor->SpawnEffect(0xCA);
        else if (a < 100)
            pActor->SpawnEffect(0xCB);
        else
            pActor->SpawnEffect(0xCC);
        break;
    }
}
