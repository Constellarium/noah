// world_skill.cpp - CBattleBullet, the shot of a ranged weapon attack.
//
// It flies from the shooter to the target at 1.5
// units per tick and applies an ordinary weapon hit (CSession::MeleeHit)
// when it arrives, or after 120 ticks. Celine's arrows also hit every
// enemy they pass, once every 15 ticks.
//

#include "Common.h"
#include "BattleBullet.h"
// Item.h before Session.h: the original emits CItemTable::GetItem
// before CCharRecord::GetWeapon.
#include "Item.h"
#include "Session.h"
#include "Wave.h"
#include "PlaneConsts.h"

CBattleBullet::CBattleBullet()
{
    m_kind = 0;
    m_tick = 0;
    m_screenX = 320;
    m_screenY = 240;
    m_illusion = 0;
}

CBattleBullet::~CBattleBullet()
{
}

// Called once after new: start at the shooter and remember both fighters
// by (index, side), so that a fighter who leaves the battle is noticed.
void CBattleBullet::Init(CBattleActor* src, CBattleActor* dst, int kind)
{
    m_pos = src->m_pos;
    m_srcIndex = src->m_slot;
    m_srcIsPlayer = src->m_isParty;
    if (m_srcIsPlayer)
        m_ownerSlot = src->m_slot;
    m_dstIndex = dst->m_slot;
    m_dstIsPlayer = dst->m_isParty;
    m_kind = kind;
    m_illusion = dst->m_hasIllusion;
}

// One tick of flight. Returns false when the bullet is done; the battle
// then removes it.
bool CBattleBullet::Update()
{
    CBattleActor* user = g_session.GetBattleObject(m_srcIndex, m_srcIsPlayer);
    CBattleActor* victim = g_session.GetBattleObject(m_dstIndex, m_dstIsPlayer);
    int weapon;
    int i;
    CBattleActor* pEnemy;

    if (victim == NULL || user == NULL)
        return false;
    if (m_illusion) {
        victim = victim->m_illusion;
        if (victim == NULL)
            return false;
    }
    m_screenX = user->m_screenX;
    m_screenY = user->m_screenY;

    // An empty switch on the kind: the per-kind code was never written
    // (or was removed). VC6 still stores the switch value in a temporary.
    switch (m_kind) {
    }

    if (m_tick == 0) {
        // First tick: pick the arrow's look. Only Celine (the archer)
        // has one per bow; every other shooter gets effect 0x44.
        if (g_session.m_chars[g_session.m_party[m_srcIndex]].m_name == "\xbc\xbf\xb8\xb0") {
            weapon = g_session.m_chars[g_session.m_party[m_srcIndex]].GetWeapon();
            // BUG-BATTLE-020: Celine's arrow lookup compared c_str() pointers instead of strings.
            if (g_itemTable.GetItem(weapon)->m_key == "\xb0\xa2\xb1\xc3")                   // horn bow
                SpawnEffect(0x420);
            else if (g_itemTable.GetItem(weapon)->m_key == "\xb0\xad\xb3\xeb")              // crossbow
                SpawnEffect(0x421);
            else if (g_itemTable.GetItem(weapon)->m_key == "\xb0\xed\xb8\xae\xc5\xe4\xbd\xba")  // gorytos
                SpawnEffect(0x422);
            else if (g_itemTable.GetItem(weapon)->m_key == "\xb1\xd7\xb7\xb9\xc0\xcc\xc6\xae\xba\xb8\xbf\xec")  // great bow
                SpawnEffect(0x423);
            else if (g_itemTable.GetItem(weapon)->m_key == "\xb4\xeb\xbf\xec\xc0\xfc")      // feathered arrow
                SpawnEffect(0x424);
            else if (g_itemTable.GetItem(weapon)->m_key == "\xb7\xd5\xba\xb8\xbf\xec")      // long bow
                SpawnEffect(0x425);
            else if (g_itemTable.GetItem(weapon)->m_key == "\xb7\xe7\xb5\xe5\xb6\xf3\xc0\xc7\xc8\xb0")  // Rudra's bow
                SpawnEffect(0x426);
            else if (g_itemTable.GetItem(weapon)->m_key == "\xba\xbc\xb7\xce\xb1\xd7\xb4\xd9")  // Vologda
                SpawnEffect(0x427);
            else if (g_itemTable.GetItem(weapon)->m_key == "\xbb\xe7\xc1\xf6\xc5\xb8")      // sagitta
                SpawnEffect(0x428);
            else if (g_itemTable.GetItem(weapon)->m_key == "\xbc\xda\xba\xb8\xbf\xec")      // short bow
                SpawnEffect(0x429);
            else if (g_itemTable.GetItem(weapon)->m_key == "\xc0\xaf\xbf\xb1\xc0\xfc")      // willow-leaf arrow
                SpawnEffect(0x42A);
            else if (g_itemTable.GetItem(weapon)->m_key == "\xc4\xc4\xc6\xf7\xc1\xf6\xc6\xae\xba\xb8\xbf\xec")  // composite bow
                SpawnEffect(0x42B);
            else if (g_itemTable.GetItem(weapon)->m_key == "\xc5\xa9\xb7\xb9\xbc\xbe\xc6\xae")  // crescent
                SpawnEffect(0x42C);
            else
                SpawnEffect(0x429);
        } else {
            SpawnEffect(0x44);
        }
        m_speed = 1.5f;
        m_pos.y = user->m_pos.y - 7.0f;     // chest height (y grows downwards)
    }

    // Steer towards the target and move, unless the next step would
    // overshoot it.
    FaceTo(victim->m_pos.x, victim->m_pos.z);
    Walk(m_speed);
    if (Distance2d(victim->m_pos.x, victim->m_pos.z) >= m_speed) {
        m_pos.x += m_vel.x;
        m_pos.z += m_vel.z;
    }
    Fall(0.05f);

    // Arrived (within five steps), or flown too long: hit and finish.
    if (Distance2d(victim->m_pos.x, victim->m_pos.z) <= m_speed * 5.0f || m_tick > 120) {
        g_session.MeleeHit(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer,
                           m_kind, this, m_illusion);
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xc8\xb0\xb8\xc2\xb1\xe2.wav");
#else
        PlayWave("bomtgi.wav");
#endif
        return false;
    }

    // Celine's arrow pierces: every 15 ticks it hits each other enemy
    // within 15 units.
    if (m_tick % 15 == 0
        && g_session.m_chars[g_session.m_party[m_srcIndex]].m_name == "\xbc\xbf\xb8\xb0") {
        for (i = 0; i < 6; i++) {
            // Skip empty slots, the knocked out (0x272B), the gone
            // (0x2760) and 0x2718, and the bullet's own target.
            if (g_session.m_enemies[i].m_battleObj != NULL
                && g_session.m_enemies[i].m_battleObj->m_state != 0x272B
                && g_session.m_enemies[i].m_battleObj->m_state != 0x2760
                && g_session.m_enemies[i].m_battleObj->m_state != 0x2718) {
                pEnemy = g_session.m_enemies[i].m_battleObj;
                if (g_session.m_enemies[m_dstIndex].m_battleObj != pEnemy
                    && pEnemy->Distance3d(m_pos.x, m_pos.y, m_pos.z) < 15.0f)
                    g_session.MeleeHit(m_srcIndex, m_srcIsPlayer, pEnemy->m_slot, pEnemy->m_isParty,
                                       m_kind, this, m_illusion);
            }
        }
    }

    m_tick++;
    return true;
}

// Slot 10: a bullet has no animation of its own; its look is the effect
// spawned on the first tick.
void CBattleBullet::Slot10()
{
}

// Slot 5. 0x2713 is the target's reply to a hit (a = damage): show a hit
// spark sized by the damage on the target.
void CBattleBullet::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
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
