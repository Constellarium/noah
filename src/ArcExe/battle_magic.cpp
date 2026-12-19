// battle_magic.cpp - CBattleMagic is one cast spell in battle. The
// battle creates it with CArcturusContext::CreateMagic for the magic
// command. The object shows the spell's effects and decides who is hit
// and when: simple spells hit their target on the first frame, others
// move, circle, rain down or spread, and many hit only when their effect
// sends message 0x3C at the animation's hit frame. The damage itself is
// computed elsewhere (CSession::MagicHit).
//
// CBattleMagicSpike is a helper for the spells 0x14-0x16: it lifts the
// ground vertex nearest to the target (shared by four cells), holds it
// and lowers it again, then puts the old heights back.

#include "Common.h"
#include <math.h>
#include "BattleMagic.h"
#include "Session.h"
#include "Magic.h"
#include "ArcturusFrame.h"
#include "3dContext.h"
#include "Ground.h"
#include "Math3d.h"
#include "RC.h"
#include "App.h"

// The effect pair of every spell: [0] the main effect, [1] the second
// one. 209 (0xD1) is the "no second effect" filler.
// An array of 8-byte structs, not int[62][2]: VC6 gives a .data section
// holding an 8-byte struct 8-byte alignment, and the original's table
// is 8-aligned; an int[62][2] would not be.
CMagicEffectPair g_magicEffects[62] = {
    {  245,  209 }, {  246,  209 }, {  247,  209 }, {  253,  209 },    // 0x00
    {  254,  209 }, {  255,  209 }, {  256,  209 }, {  257,  209 },    // 0x04
    {  242,  245 }, {  243,  246 }, {  244,  247 }, {  248,  241 },    // 0x08
    {  250,  209 }, {  251,  209 }, {  252,  209 }, {  209,  209 },    // 0x0C
    {  209,  249 }, {  211,  209 }, {  212,  209 }, {  211,  209 },    // 0x10
    {  209,  209 }, {  209,  209 }, {  209,  209 }, {  213,  209 },    // 0x14
    {  214,  209 }, {  215,  216 }, {  217,  218 }, {  219,  209 },    // 0x18
    {  220,  209 }, {  222,  209 }, {  223,  209 }, {  224,  209 },    // 0x1C
    {  225,  209 }, {  226,  209 }, {  228,  209 }, {  229,  209 },    // 0x20
    {  230,  209 }, {  231,  209 }, {  230,  209 }, {  232,  209 },    // 0x24
    {  233,  209 }, {  234,  209 }, {  235, 1069 }, { 1003, 1004 },    // 0x28
    {  237,  230 }, { 1005, 1006 }, {  239,  230 }, {  230,  216 },    // 0x2C
    {  259,  209 }, {  260,  209 }, {  261,  209 }, {  262,  209 },    // 0x30
    {  263,  209 }, {  264,  209 }, {  209,  209 }, {  266,  209 },    // 0x34
    {  266,  209 }, {  267,  209 }, {  268,  209 }, {  269,  209 },    // 0x38
    {  270,  209 }, {  209,  209 },                                    // 0x3C
};

CBattleMagic::CBattleMagic()
{
    m_spell = -1;
    m_tick = 0;
    m_screenX = 320;
    m_screenY = 240;
    m_spike = NULL;
    m_delay = 0;
    m_countdown = 10000;
    m_hits = 0;
    m_lifetime = 2300;
    m_illusion = 0;
    m_point.Set(0, 0, 0);
    m_rot.Set(0, 0, 0);
    m_phase = 0;
    m_1A4 = 0;
}

// A spell that still holds a ground spike tells it to forget its owner;
// the spike then lowers the ground on its own.
CBattleMagic::~CBattleMagic()
{
    if (m_spike) {
        m_spike->Message(0, 0x3F, 0, 0, 0);
        m_spike = NULL;
    }
}

// Called once after new: start at the user, remember both fighters by
// (index, side), and show the opening effects.
void CBattleMagic::Init(CBattleActor* user, CBattleActor* target, int spell, int delay)
{
    m_pos = user->m_pos;
    m_srcIndex = user->m_slot;
    m_srcIsPlayer = user->m_isParty;
    if (m_srcIsPlayer)
        m_ownerSlot = user->m_slot;
    m_dstIndex = target->m_slot;
    m_dstIsPlayer = target->m_isParty;
    m_spell = spell;
    m_delay = delay;
    m_illusion = target->m_hasIllusion;

    switch (m_spell) {
    case 0xB:
        // The effect on the spell and one on the caster.
        SpawnEffect(g_magicEffects[m_spell].e[0]);
        user->SpawnEffect(g_magicEffects[m_spell].e[1]);
        break;
    case 8:
    case 9:
    case 0xA:
        // Only when cast on oneself; otherwise the update starts the
        // effects at frame 120.
        if (m_srcIndex == m_dstIndex && m_srcIsPlayer == m_dstIsPlayer)
            SpawnEffect(g_magicEffects[m_spell].e[0]);
        break;
    case 0x10:
        if (m_srcIndex == m_dstIndex && m_srcIsPlayer == m_dstIsPlayer)
            SpawnEffect(g_magicEffects[m_spell].e[0]);
        else
            SpawnEffect(g_magicEffects[m_spell].e[1]);
        break;
    case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 7:
    case 0xC: case 0xD: case 0xE: case 0xF:
    case 0x11: case 0x12: case 0x13: case 0x14: case 0x15: case 0x16:
    case 0x17: case 0x18: case 0x19: case 0x1A: case 0x1B: case 0x1C:
    case 0x1D: case 0x1E: case 0x22: case 0x24: case 0x26: case 0x28:
    case 0x2A: case 0x30: case 0x34: case 0x35: case 0x36: case 0x37:
    case 0x38: case 0x39: case 0x3A: case 0x3B: case 0x3C:
        SpawnEffect(g_magicEffects[m_spell].e[0]);
        break;
    case 0x31:
    case 0x32:
    case 0x33: {
        // An effect that flies from the user to the target.
        CArcturusEffect* eff = SpawnEffect(g_magicEffects[m_spell].e[0]);
        eff->m_targetPos = target->m_pos;
        m_pos = user->m_pos;
        break;
    }
    case 0x25:
        m_lifetime = -1;
        SpawnEffect(g_magicEffects[m_spell].e[0]);
        break;
    case 0x1F: case 0x20: case 0x21: case 0x23: case 0x27: case 0x29:
    case 0x2B: case 0x2C: case 0x2D: case 0x2E: case 0x2F:
        // These start their effects later, in the update.
        break;
    }
}

// Slot 6: the spell is not drawn (its effects are); only its screen
// position is updated, for the effects that are placed by it.
void CBattleMagic::Draw(CRC* rc, CMatrix* view)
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

// Slot 4, once per frame. Returns false when the spell is over; the
// battle then deletes it.
//
// Coordinates: y grows downwards, so "above the ground" is a smaller y.
// The local names were chosen for the stack layout (VC6 orders /Od
// locals by a hash of the name).
bool CBattleMagic::Update()
{
    CBattleMagic*      dropMagic;   // 0x2E: one of the drops
    int                j;
    CBattleMagic*      newWave;     // 0x2C: one of the waves
    CArcturusEffect*   effect;
    int                any;         // 0x19: anybody hit
    CBattleMagicSpike* newSpike;
    float              water;       // 0xF: the map's water level
    float              floor;       // 0xF: the ground at the field centre
    float              mapWater;
    CBattleActor*      victim;
    CBattleActor*      user;

    user = g_session.GetBattleObject(m_srcIndex, m_srcIsPlayer);
    victim = g_session.GetBattleObject(m_dstIndex, m_dstIsPlayer);
    if (!victim || !user) {
        // A fighter has left the battle. Spells with a lasting effect on
        // the scene undo it first.
        if (m_spell == 0xF) {
            mapWater = g_gameFrame->GetWorld()->m_saved34;
            g_gameFrame->GetWorld()->m_34 = mapWater;
        } else if (m_spell == 0x18) {
            g_gameFrame->m_fxCounter = 0;
            g_gameFrame->m_quakeTime = 0;
            g_gameFrame->m_fxMode = 0;
        }
        return false;
    }
    if (m_illusion) {
        victim = victim->m_illusion;
        if (!victim)
            return false;
    }

    switch (m_spell) {
    // The simple spells: the hit on the first frame, and the spell
    // object stays on the target (its effects are drawn there). Each
    // spell has its own copy of the same code.
    case 0:
        if (m_tick == 0)
            g_session.MagicHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer,
                               m_spell, this, m_illusion);
        m_pos = victim->m_pos;
        break;
    case 1:
        if (m_tick == 0)
            g_session.MagicHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer,
                               m_spell, this, m_illusion);
        m_pos = victim->m_pos;
        break;
    case 2:
        if (m_tick == 0)
            g_session.MagicHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer,
                               m_spell, this, m_illusion);
        m_pos = victim->m_pos;
        break;
    case 3:
        if (m_tick == 0)
            g_session.MagicHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer,
                               m_spell, this, m_illusion);
        m_pos = victim->m_pos;
        break;
    case 4:
        if (m_tick == 0)
            g_session.MagicHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer,
                               m_spell, this, m_illusion);
        m_pos = victim->m_pos;
        break;
    case 5:
        if (m_tick == 0)
            g_session.MagicHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer,
                               m_spell, this, m_illusion);
        m_pos = victim->m_pos;
        break;
    case 6:
        if (m_tick == 0)
            g_session.MagicHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer,
                               m_spell, this, m_illusion);
        m_pos = victim->m_pos;
        break;
    case 7:
        if (m_tick == 0)
            g_session.MagicHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer,
                               m_spell, this, m_illusion);
        m_pos = victim->m_pos;
        break;
    case 8:
    case 9:
    case 0xA:
        // The hit and the second effect come at frame 120.
        if (m_tick == 120)
            g_session.MagicHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer,
                               m_spell, this, m_illusion);
        m_pos = victim->m_pos;
        if (m_tick == 120)
            SpawnEffect(g_magicEffects[m_spell].e[1]);
        break;
    case 0xB:
        // Hits through message 0x3C.
        if (m_tick == 0)
            m_pos = victim->m_pos;
        break;
    case 0xC:
        break;
    case 0xD:
        break;
    case 0xE:
        if (m_tick == 0)
            g_session.MagicHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer,
                               m_spell, this, m_illusion);
        m_pos = victim->m_pos;
        break;
    case 0xF:
        // The flood: over 600 frames the water rises from the map's
        // level to 6 units above the ground at the field centre (the
        // value falls, since y grows downwards), stays there until
        // frame 1200 and goes back by frame 1800.
        floor = g_gameFrame->GetWorld()->m_ground->GetHeight(g_gameFrame->m_game.m_centerX,
                                                              g_gameFrame->m_game.m_centerZ);
        water = g_gameFrame->GetWorld()->m_saved34;
        if (m_tick <= 600)
            g_gameFrame->GetWorld()->m_34 =
                water - (m_tick * 0.01f + (water - floor) * m_tick / 600.0f);
        else if (m_tick <= 1200)
            g_gameFrame->GetWorld()->m_34 = -6.0f + floor;
        else
            g_gameFrame->GetWorld()->m_34 =
                water - ((1800 - m_tick) * 0.01f + (water - floor) * (1800 - m_tick) / 600.0f);
        if (m_tick >= 1800)
            return false;
        break;
    case 0x10:
        m_pos = victim->m_pos;
        break;
    case 0x11:
        if (m_tick == 0)
            g_session.MagicHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer,
                               m_spell, this, m_illusion);
        m_pos = victim->m_pos;
        break;
    case 0x12:
        if (m_tick == 0)
            g_session.MagicHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer,
                               m_spell, this, m_illusion);
        m_pos = victim->m_pos;
        break;
    case 0x13:
        if (m_tick == 0)
            g_session.MagicHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer,
                               m_spell, this, m_illusion);
        m_pos = victim->m_pos;
        break;
    case 0x14:
    case 0x15:
    case 0x16:
        // Raise a ground spike under the target after the delay.
        if (m_tick == m_delay) {
            newSpike = new CBattleMagicSpike;
            if (newSpike->Init(this)) {
                GetWorld()->m_battle.push_back(newSpike);
            } else {
                delete newSpike;
                newSpike = NULL;
            }
        }
        break;
    case 0x17:
        // One hit on the whole opposing side.
        if (m_tick == 0) {
            if (Splash(1000.0f, m_srcIsPlayer == 0, 0, false))
                m_hits++;
        }
        break;
    case 0x18:
        // The same, with a screen quake of 450 frames; ends at frame 180.
        if (m_tick == 0) {
            if (Splash(1000.0f, m_srcIsPlayer == 0, 0, false))
                m_hits++;
            g_gameFrame->m_fxMode = 4;
            g_gameFrame->m_quakeAxis = 0;
            g_gameFrame->m_quakeScale = 1.0f;
            g_gameFrame->m_quakeTime = 450;
            m_pos = victim->m_pos;
        }
        if (m_tick >= 180) {
            g_gameFrame->m_fxCounter = 0;
            g_gameFrame->m_quakeTime = 0;
            g_gameFrame->m_fxMode = 0;
            return false;
        }
        break;
    case 0x19:
        // A cloud that hits everybody near it every 30 frames and is
        // gone after its first hit.
        if (m_tick > 1000)
            return false;
        if (m_tick % 30 == 0) {
            any = 0;
            if (Splash(15.0f, 1, 0, false))
                any = 1;
            if (Splash(15.0f, 0, 0, false))
                any = 1;
            if (any)
                return false;
        }
        break;
    case 0x1C:
        // Unlike 0x19, the clouds 0x1A-0x1C ignore the results and do
        // not end at their first hit: they keep hitting every 30 frames
        // for 1000 frames. 0x1C also leaves bosses out. Whether this
        // difference is intended is not known.
        if (m_tick > 1000)
            return false;
        if (m_tick % 30 == 0) {
            Splash(15.0f, 1, 0, false);
            Splash(15.0f, 0, 0, true);
        }
        break;
    case 0x1A:
    case 0x1B:
        if (m_tick > 1000)
            return false;
        if (m_tick % 30 == 0) {
            Splash(15.0f, 1, 0, false);
            Splash(15.0f, 0, 0, false);
        }
        break;
    case 0x1D:
        // Circles the target (radius 10, 10 degrees a frame) and ends
        // at its first hit.
        m_rot.y += 10.0f;
        if (m_rot.y >= 360.0f)
            m_rot.y -= 360.0f;
        m_pos.x = victim->m_pos.x + cos(DegToRad(m_rot.y)) * 10.0;
        m_pos.z = victim->m_pos.z + sin(DegToRad(m_rot.y)) * 10.0;
        m_pos.y = victim->m_pos.y - 5.0f;
        if (m_tick % 30 == 0) {
            if (Splash(15.0f, user->m_isParty == 0, 0, false))
                return false;
        }
        break;
    case 0x1E:
        if (m_tick == 0) {
            Splash(25.0f, 1, 0, false);
            Splash(25.0f, 0, 0, false);
        }
        break;
    case 0x1F:
    case 0x20:
        // Falls from above after the delay, faster and faster, and
        // splashes when it reaches the ground.
        if (m_tick == m_delay)
            SpawnEffect(g_magicEffects[m_spell].e[0]);
        if (m_tick >= m_delay) {
            if (m_countdown)
                m_countdown--;
            if (!m_countdown)
                return false;
            if (m_countdown > 50) {
#if defined(ARC_FAMILY_2001)
                // In the 2001 family the velocity is the left operand.
                float dy = m_vel.y;
                m_pos.y += dy;
#else
                m_pos.y += m_vel.y;
#endif
                m_vel.y += 0.2f;
                if (m_vel.y > 2.3f)
                    m_vel.y = 2.3f;
                if (GetWorld()->m_ground->GetHeight(m_pos.x, m_pos.z) - 2.0f < m_pos.y) {
                    Splash(50.0f, user->m_isParty == 0, 0, false);
                    effect = SpawnEffect(0xD8);
                    if (m_spell == 0x1F)
                        effect->m_scale = 1.0f;
                    else
                        effect->m_scale = 2.5f;
                    m_countdown = 20;
                }
            }
        }
        break;
    case 0x21:
        // Here the spell stays where the target stood at the hit.
        if (m_tick == 0) {
            g_session.MagicHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer,
                               m_spell, this, m_illusion);
            m_pos = victim->m_pos;
        }
        break;
    case 0x22:
        if (m_tick == 0)
            m_pos = victim->m_pos;
        break;
    case 0x23:
        if (m_tick == m_delay)
            SpawnEffect(g_magicEffects[m_spell].e[0]);
        break;
    case 0x24:
        // Runs along the ground from the user to where the target stood
        // and ends after three hits (message 0x3C).
        if (m_tick == 0) {
            m_pos = user->m_pos;
            m_point = victim->m_pos;
        }
        if (m_hits >= 3)
            return false;
        FaceTo(m_point.x, m_point.z);
        Walk(0.3f);
        m_pos.x += m_vel.x;
        m_pos.z += m_vel.z;
        m_pos.y = g_gameFrame->GetWorld()->m_ground->GetHeight(m_pos.x, m_pos.z);
        break;
    case 0x25:
        break;
    case 0x26:
        if (m_hits >= 3)
            return false;
        break;
    case 0x27:
        if (m_tick == 0) {
            m_pos = user->m_pos;
            m_point = victim->m_pos;
        }
        if (m_tick % 15 == 0)
            SpawnEffect(g_magicEffects[m_spell].e[0]);
        if (Distance2d(m_point.x, m_point.z) < 0.7)
            return false;
        FaceTo(m_point.x, m_point.z);
        Walk(0.45f);
        m_pos.x += m_vel.x;
        m_pos.z += m_vel.z;
        m_pos.y = g_gameFrame->GetWorld()->m_ground->GetHeight(m_pos.x, m_pos.z);
        break;
    case 0x28:
        break;
    case 0x29:
        // A spiral around m_point with a growing radius (m_rot.z).
        if (m_tick == m_delay)
            SpawnEffect(g_magicEffects[m_spell].e[0]);
        if (m_tick > m_delay) {
            m_rot.z += Rand(2) / 10.0f + 0.6f;
            m_rot.x += m_speed / (m_rot.z != 0.0f ? m_rot.z : 1.0f);
            m_pos.x = m_point.x - sin(DegToRad(m_rot.x)) * m_rot.z;
            m_pos.z = m_point.z + cos(DegToRad(m_rot.x)) * m_rot.z;
            m_pos.y = g_gameFrame->GetWorld()->m_ground->GetHeight(m_pos.x, m_pos.z) - 12.0f;
            FaceTo(m_point.x, m_point.z);
            m_rot.y += 180.0f;
            if (m_rot.y >= 360.0f)
                m_rot.y -= 360.0f;
        }
        break;
    case 0x2A:
        Walk(2.75f);
        m_pos += m_vel;
        if (m_tick % 6 == 0)
            SpawnEffect(g_magicEffects[m_spell].e[1]);
        break;
    case 0x2B:
        // Walks forwards while its heading swings between -89 and 89
        // degrees around m_baseAngle.
        if (m_tick < m_delay)
            break;
        if (m_tick == m_delay)
            SpawnEffect(g_magicEffects[m_spell].e[m_phase]);
        if (m_tick > m_delay && m_tick % 6 == 0)
            SpawnEffect((m_phase != 0) + 0x42E);
        m_rot.z += m_angleStep;
        m_rot.y = m_baseAngle + m_rot.z;
        // Compound += / -=: RotP's Processor Pack compiler then loads the left
        // value after sin/cos (no qword temp); SP5 (DVD) and RTM (China) emit the
        // same code for this and for the x = x + ... form.
        m_pos.x += sin(DegToRad(m_rot.y)) * 0.6f;
        m_pos.z -= cos(DegToRad(m_rot.y)) * 0.6f;
        if (m_rot.z <= -89.0f || m_rot.z >= 89.0f)
            m_angleStep *= -1.0f;
        if (m_tick >= m_delay + 300)
            return false;
        break;
    case 0x2C:
        switch (m_phase) {
        case 0:
            // The swinging source: every 10 frames it sends out a wave
            // (a new spell in phase 1) 40 units ahead.
            if (m_tick == m_delay)
                SpawnEffect(g_magicEffects[m_spell].e[0]);
            if (m_tick < m_delay + 430 && m_tick % 10 == 0) {
                newWave = g_gameFrame->GetWorld()->CreateMagic(user, user, m_spell);
                newWave->m_phase = 1;
                newWave->m_pos.x = m_pos.x + sin(DegToRad(m_rot.y)) * 40.0;
                newWave->m_pos.z = m_pos.z - cos(DegToRad(m_rot.y)) * 40.0;
                newWave->m_pos.y = m_pos.y;
                newWave->m_rot.y = m_rot.y;
            }
            m_rot.z += m_angleStep;
            m_rot.y = m_baseAngle + m_rot.z;
            if (m_rot.z <= -80.0f || m_rot.z >= 80.0f)
                m_angleStep *= -1.0f;
            if (m_tick >= m_delay + 500)
                return false;
            break;
        case 1:
            // A wave: runs straight on until it hits or 400 frames pass.
            if (m_tick == 0)
                SpawnEffect(g_magicEffects[m_spell].e[1]);
            Walk(1.0f);
            m_pos += m_vel;
            if (m_hits != 0 || m_tick > 400)
                return false;
            break;
        }
        break;
    case 0x2D:
        // Walks in a widening circle.
        if (m_tick < m_delay)
            break;
        if (m_tick == m_delay)
            SpawnEffect(g_magicEffects[m_spell].e[m_phase]);
        if (m_tick > m_delay && m_tick % 6 == 0)
            SpawnEffect((m_phase != 0) + 0x430);
        m_radius += 0.008f;
        m_rot.y += 3.0f;
        // Compound += / -=: RotP's Processor Pack compiler then loads the left
        // value after sin/cos (no qword temp); SP5 (DVD) and RTM (China) emit the
        // same code for this and for the x = x + ... form.
        m_pos.x += sin(DegToRad(m_rot.y)) * m_radius;
        m_pos.z -= cos(DegToRad(m_rot.y)) * m_radius;
        if (m_tick >= m_delay + 500)
            return false;
        break;
    case 0x2E:
        switch (m_phase) {
        case 0:
            // Throws three drops (new spells in phase 1) at the delay.
            if (m_tick == m_delay) {
                SpawnEffect(g_magicEffects[m_spell].e[0]);
                for (j = 0; j < 3; j++) {
                    dropMagic = g_gameFrame->GetWorld()->CreateMagic(user, user, m_spell);
                    dropMagic->m_pos = m_pos;
                    dropMagic->m_phase = 1;
                    dropMagic->m_vel.y = -(float)(Rand(100) + 200) / 100.0f;
                    dropMagic->m_vel.x = Rand(100) / 100.0f - 0.5f;
                    dropMagic->m_vel.z = Rand(100) / 100.0f - 0.5f;
                }
            }
            if (m_tick >= m_delay + 150)
                return false;
            break;
        case 1:
            // A drop: flies in an arc and bounces off the ground.
            if (m_tick == 0)
                SpawnEffect(g_magicEffects[m_spell].e[1]);
            m_vel.y += 0.05f;
            m_pos += m_vel;
            if (g_gameFrame->GetWorld()->m_ground->GetHeight(m_pos.x, m_pos.z) <= m_pos.y)
                m_vel.y = -m_vel.y;
            if (m_tick >= 120)
                return false;
            break;
        }
        break;
    case 0x2F:
        if (m_tick == m_delay) {
            m_countdown = 50;
            Splash(25.0f, m_srcIsPlayer == 0, 0, false);
            SpawnEffect(g_magicEffects[m_spell].e[1]);
        }
        if (m_countdown)
            m_countdown--;
        if (!m_countdown)
            return false;
        break;
    case 0x30:
        if (m_tick == 0)
            m_pos = victim->m_pos;
        break;
    case 0x31:
        break;
    case 0x32:
        break;
    case 0x33:
        break;
    case 0x34:
        break;
    case 0x35:
        break;
    case 0x36:
        // Here the spell stays where the target stood at the hit.
        if (m_tick == 0) {
            g_session.MagicHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer,
                               m_spell, this, m_illusion);
            m_pos = victim->m_pos;
        }
        break;
    case 0x37:
        // Here the spell stays where the target stood at the hit.
        if (m_tick == 0) {
            g_session.MagicHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer,
                               m_spell, this, m_illusion);
            m_pos = victim->m_pos;
        }
        break;
    case 0x38:
        // Here the spell stays where the target stood at the hit.
        if (m_tick == 0) {
            g_session.MagicHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer,
                               m_spell, this, m_illusion);
            m_pos = victim->m_pos;
        }
        break;
    case 0x39:
        // The water ball: rises, flies 85 units above the ground to the
        // field centre, then dives at the target.
        switch (m_phase) {
        case 0:
            m_pos.y -= 1.0f;
            if (m_pos.y < m_point.y) {
                m_phase = 1;
                m_point.x = g_gameFrame->m_game.m_centerX;
                m_point.z = g_gameFrame->m_game.m_centerZ;
                m_point.y = g_gameFrame->GetWorld()->m_ground->GetHeight(
                                g_gameFrame->m_game.m_centerX, g_gameFrame->m_game.m_centerZ) - 85.0f;
                m_vel.y = 0;
                m_tick = 0;
            }
            break;
        case 1:
            FaceTo(m_point.x, m_point.z);
            Walk(1.2f);
            m_pos.x += m_vel.x;
            m_pos.z += m_vel.z;
            m_pos.y = g_gameFrame->GetWorld()->m_ground->GetHeight(m_pos.x, m_pos.z) - 85.0f;
            if (Distance2d(m_point.x, m_point.z) < 3.4f && m_tick > 60) {
                m_phase = 2;
                m_vel.y = 0;
            }
            break;
        case 2:
            FaceTo(victim->m_pos.x, victim->m_pos.z);
            Walk(1.2f);
            m_vel.y += 0.12f;
            m_pos.x += m_vel.x;
            m_pos.z += m_vel.z;
            m_pos.y += m_vel.y;
            if (Splash(12.0f, m_dstIsPlayer, 0, false))
                m_hits++;
            if (g_gameFrame->GetWorld()->m_ground->GetHeight(m_pos.x, m_pos.z) < m_pos.y)
                return false;
            break;
        default:
            ShowError("Invalid m_type \xbf\xf6\xc5\xcd\xba\xbc");
            break;
        }
        break;
    case 0x3A:
        break;
    case 0x3B:
        // Circles around on the ground with a slowly growing radius.
        m_radius += 0.008f;
        m_rot.y += 3.0f;
        // Compound += / -=: RotP's Processor Pack compiler then loads the left
        // value after sin/cos (no qword temp); SP5 (DVD) and RTM (China) emit the
        // same code for this and for the x = x + ... form.
        m_pos.x += sin(DegToRad(m_rot.y)) * m_radius;
        m_pos.z -= cos(DegToRad(m_rot.y)) * m_radius;
        m_pos.y = g_gameFrame->GetWorld()->m_ground->GetHeight(m_pos.x, m_pos.z);
        break;
    case 0x3C:
        break;
    default:
        ShowError("Invalid Magic In CBattleMagic::OnProcess()");
        Trace(m_spell);
        break;
    }

    if (m_lifetime != -1 && m_tick > m_lifetime)
        return false;
    m_tick++;
    return true;
}

// Slot 10: a spell has no animation of its own.
void CBattleMagic::Slot10()
{
}

// Slot 5. Message 0x3C comes from the spell's effect at its hit frame
// and decides who is hit; 0x3E is the ground spike saying goodbye;
// 0x2713 is the target's reply to a hit (a = damage).
void CBattleMagic::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CBattleActor*   victim;
    CBattleActor*   user;
    CArcturusActor* replier = (CArcturusActor*)sender;

    switch (msg) {
    case 0x2E:
        CBattleObject::Message(sender, msg, a, b, c);
        break;
    case 0x3C:
        user = g_session.GetBattleObject(m_srcIndex, m_srcIsPlayer);
        victim = g_session.GetBattleObject(m_dstIndex, m_dstIsPlayer);
        if (!victim || !user)
            break;
        switch (m_spell) {
        case 0xB:
        case 0x22:
            // Only when the effect is still on the target.
            m_hits++;
            if (victim->Distance3d(m_pos.x, m_pos.y, m_pos.z) < 10.0f)
                g_session.MagicHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer,
                                   m_spell, this, m_illusion);
            break;
        case 0x17: case 0x18: case 0x19: case 0x1A: case 0x1B: case 0x1C:
        case 0x1D:
            // These hit from the update.
            break;
        case 0x24:
        case 0x26:
        case 0x27:
            if (Splash(15.0f, m_dstIsPlayer, 0, false))
                m_hits++;
            break;
        case 0x23:
        case 0x25:
        case 0x29:
            if (Splash(25.0f, m_srcIsPlayer == 0, 0, false))
                m_hits++;
            break;
        case 0x28:
            if (Splash(120.0f, m_srcIsPlayer == 0, 0, false))
                m_hits++;
            break;
        case 0x2A:
            if (Splash(60.0f, m_srcIsPlayer == 0, 0, false))
                m_hits++;
            break;
        case 0x2B:
            if (Splash(20.0f, m_srcIsPlayer == 0, 0, false))
                m_hits++;
            break;
        case 0x2C:
            if (Splash(15.0f, m_srcIsPlayer == 0, 0, false))
                m_hits++;
            break;
        case 0x2D:
            if (Splash(30.0f, m_srcIsPlayer == 0, 0, false))
                m_hits++;
            break;
        case 0x2E:
            if (Splash(15.0f, m_srcIsPlayer == 0, 0, false))
                m_hits++;
            break;
        case 0x2F:
            // Once only.
            if (m_hits == 0) {
                if (Splash(30.0f, m_srcIsPlayer == 0, 0, false))
                    m_hits++;
            }
            break;
        case 0x31:
        case 0x33:
            if (SplashAt(20.0f, m_dstIsPlayer, victim->m_pos, 0, false))
                m_hits++;
            break;
        case 0x32:
            if (SplashAt(25.0f, m_srcIsPlayer == 0, victim->m_pos, 0, false))
                m_hits++;
            break;
        case 0x34:
            if (Splash(30.0f, m_srcIsPlayer == 0, 0, false))
                m_hits++;
            break;
        case 0x3A: {
            // A random point on a 9 x 9 grid (20 units apart) around the
            // field centre.
            CVector pos;

            pos.x = (Rand(9) - 4) * 20 + g_gameFrame->m_game.m_centerX;
            pos.z = (Rand(9) - 4) * 20 + g_gameFrame->m_game.m_centerZ;
            pos.y = g_gameFrame->GetWorld()->m_ground->GetHeight(pos.x, pos.z);
            if (SplashAt(30.0f, m_srcIsPlayer == 0, pos, 0, false))
                m_hits++;
            break;
        }
        case 0x3B:
            if (SplashAt(15.0f, m_srcIsPlayer == 0, m_pos, 0, false))
                m_hits++;
            break;
        case 0x39:
            break;
        case 0xC:
        case 0xD:
        case 0x35:
        case 0x3C:
            // The whole opposing side.
            if (Splash(1000.0f, m_srcIsPlayer == 0, 0, false))
                m_hits++;
            break;
        default:
            switch (g_magicTable.GetMagicTypeInfo(m_spell)->targetType) {
            case 4: {
                // Everybody near the spell, on both sides.
                bool hit = false;

                if (Splash(20.0f, 1, 0, false))
                    hit = true;
                if (Splash(20.0f, 0, 0, false))
                    hit = true;
                if (hit)
                    m_hits++;
                break;
            }
            default:
                m_hits++;
                g_session.MagicHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer,
                                   m_spell, this, m_illusion);
                break;
            }
            break;
        }
        break;
    case 0x3E:
        m_spike = NULL;
        break;
    case 0x2713:
        if (replier == NULL)
            break;
        if (a < 50)
            replier->SpawnEffect(0xCA);
        else if (a < 100)
            replier->SpawnEffect(0xCB);
        else
            replier->SpawnEffect(0xCC);
        break;
    }
}

// Hits every fighter of one side (side != 0: the party) within radius of
// pos, except exclude; skipBosses leaves bosses out (enemy side only).
// Returns whether anybody was hit.
bool CBattleMagic::SplashAt(float radius, int side, CVector pos,
                            CBattleActor* exclude, bool skipBosses)
{
    CBattleActor* enemy;
    CBattleActor* obj;
    int           k;
    bool          bHit;
    int           slot;

    bHit = false;
    if (side) {
        for (k = 0; k < g_session.m_battlePartyCount; k++) {
            if (g_session.m_chars[g_session.m_party[k]].m_battleObj) {
                obj = g_session.m_chars[g_session.m_party[k]].m_battleObj;
                if (exclude != obj && obj->Distance3d(pos.x, pos.y, pos.z) < radius) {
                    g_session.MagicHit(m_srcIndex, m_srcIsPlayer, obj->m_slot, obj->m_isParty,
                                       m_spell, this, m_illusion);
                    bHit = true;
                }
            }
        }
    } else {
        for (slot = 0; slot < 6; slot++) {
            if (g_session.m_enemies[slot].m_battleObj) {
                enemy = g_session.m_enemies[slot].m_battleObj;
                if (!skipBosses || !g_session.IsBoss(enemy->m_slot)) {
                    if (exclude != enemy && enemy->Distance3d(pos.x, pos.y, pos.z) < radius) {
                        g_session.MagicHit(m_srcIndex, m_srcIsPlayer, enemy->m_slot,
                                           enemy->m_isParty, m_spell, this, m_illusion);
                        bHit = true;
                    }
                }
            }
        }
    }
    return bHit;
}

// The same around the spell's own position.
bool CBattleMagic::Splash(float radius, int side, CBattleActor* exclude, bool skipBosses)
{
    CBattleActor* enemy;
    CBattleActor* obj;
    int           k;
    bool          bHit;
    int           slot;

    bHit = false;
    if (side) {
        for (k = 0; k < g_session.m_battlePartyCount; k++) {
            if (g_session.m_chars[g_session.m_party[k]].m_battleObj) {
                obj = g_session.m_chars[g_session.m_party[k]].m_battleObj;
                if (exclude != obj && obj->Distance3d(m_pos.x, m_pos.y, m_pos.z) < radius) {
                    g_session.MagicHit(m_srcIndex, m_srcIsPlayer, obj->m_slot, obj->m_isParty,
                                       m_spell, this, m_illusion);
                    bHit = true;
                }
            }
        }
    } else {
        for (slot = 0; slot < 6; slot++) {
            if (g_session.m_enemies[slot].m_battleObj) {
                enemy = g_session.m_enemies[slot].m_battleObj;
                if (!skipBosses || !g_session.IsBoss(enemy->m_slot)) {
                    if (exclude != enemy && enemy->Distance3d(m_pos.x, m_pos.y, m_pos.z) < radius) {
                        g_session.MagicHit(m_srcIndex, m_srcIsPlayer, enemy->m_slot,
                                           enemy->m_isParty, m_spell, this, m_illusion);
                        bHit = true;
                    }
                }
            }
        }
    }
    return bHit;
}

// ---------------------------------------------------------------------
// CBattleMagicSpike

CBattleMagicSpike::CBattleMagicSpike()
{
    m_owner = NULL;
    m_cells[0] = NULL;
    m_cells[1] = NULL;
    m_cells[2] = NULL;
    m_cells[3] = NULL;
    m_tick = 0;
    m_lift = 0;
    m_liftSpeed = 0;
}

CBattleMagicSpike::~CBattleMagicSpike()
{
    if (m_owner) {
        m_owner->Message(0, 0x3E, 0, 0, 0);
        m_owner = NULL;
    }
    Restore();
}

// Puts the four corner heights back.
void CBattleMagicSpike::Restore()
{
    if (m_cells[0])
        m_cells[0]->height[0] = m_saved[0];
    if (m_cells[1])
        m_cells[1]->height[1] = m_saved[1];
    if (m_cells[2])
        m_cells[2]->height[2] = m_saved[2];
    if (m_cells[3])
        m_cells[3]->height[3] = m_saved[3];
    MeshChanged();
}

// Slot 4. Rises for 20 frames (telling the spell to hit each frame),
// holds until frame 40 (still hitting) and then sinks back.
bool CBattleMagicSpike::Update()
{
    if (!m_owner) {
        Restore();
        return false;
    }
    if (m_tick < 20) {
        m_liftSpeed += 0.34f;
        m_lift += m_liftSpeed;
        m_owner->Message(0, 0x3C, 0, 0, 0);
    } else if (m_tick > 40) {
        m_liftSpeed += 0.34f;
        m_lift -= m_liftSpeed;
    } else {
        m_liftSpeed = 0;
        m_owner->Message(0, 0x3C, 0, 0, 0);
    }
    if (m_lift > 23.0f)
        m_lift = 23.0f;
    if (m_lift < 0.0f) {
        m_lift = 0;
        Restore();
        return false;
    }
    // The one ground vertex that the four cells share.
    m_cells[0]->height[0] = m_cells[1]->height[1] = m_cells[2]->height[2] =
        m_cells[3]->height[3] = m_baseY - m_lift;
    MeshChanged();
    m_tick++;
    return true;
}

// Empty in this build. Called after every change of the cell heights,
// so it was probably meant to refresh the ground mesh.
void CBattleMagicSpike::MeshChanged()
{
}

void CBattleMagicSpike::Slot10()
{
}

// Finds the ground vertex nearest to the spell. Returns false when it
// is on the map's edge.
bool CBattleMagicSpike::Init(CBattleMagic* owner)
{
    float tile;

    m_owner = owner;
    owner->m_spike = this;
    m_pos = m_owner->m_pos;
    tile = (float)GetWorld()->m_ground->m_tileSize;
    m_cellX = (int)(m_pos.x / tile + GetWorld()->m_ground->m_width / 2);
    m_cellZ = (int)(m_pos.z / tile + GetWorld()->m_ground->m_height / 2);
    if (m_cellX < 0 || m_cellZ < 0 ||
        m_cellX + 1 > GetWorld()->m_ground->m_width - 1 ||
        m_cellZ + 1 > GetWorld()->m_ground->m_height - 1)
        return false;
    m_cells[0] = GetWorld()->m_ground->GetCell(m_cellX + 1, m_cellZ + 1);
    m_cells[1] = GetWorld()->m_ground->GetCell(m_cellX, m_cellZ + 1);
    m_cells[2] = GetWorld()->m_ground->GetCell(m_cellX + 1, m_cellZ);
    m_cells[3] = GetWorld()->m_ground->GetCell(m_cellX, m_cellZ);
    m_saved[0] = m_cells[0]->height[0];
    m_saved[1] = m_cells[1]->height[1];
    m_saved[2] = m_cells[2]->height[2];
    m_saved[3] = m_cells[3]->height[3];
    m_baseY = m_pos.y;
    return true;
}

// Slot 5. 0x3F: the spell is gone.
void CBattleMagicSpike::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CArcturusActor* pActor = (CArcturusActor*)sender;

    switch (msg) {
    case 0x2E:
        CBattleObject::Message(sender, msg, a, b, c);
        break;
    case 0x3F:
        m_owner = NULL;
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
