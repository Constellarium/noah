// session_formula.cpp - using an item in battle
// (CSession::ThrowItem, CSession::UseItem and its handlers).
//
// A fighter's item action has two halves. On the item frame of the
// animation, ThrowItem pays for the item and launches the thrown object
// (a CBattleItem, battle_item.cpp). When that object arrives, it calls
// UseItem, which applies the item's effect. UseItem picks a handler by
// the user's side and by the item's target kind (stat 16):
//   0, 2  one fighter    -> ...ToParty or ...ToEnemy, by the target's side
//   1     the whole party, 3 all enemies
//   4     an area, 5 unspecified, 6 the environment (never written: the
//         party versions only print an error, the enemy versions are empty)
// Each single-target handler then works by the item's type (m_type):
//   7  recovery (HP, BP and the skill pools)   8  cure a status bit
//   9  attack item (damage, may set a status)  10 stat bonus (Upitem)
//   11 permanent stat raise (Upitem2)          12 stat penalty (Downitem)

#include "Common.h"
#include "App.h"
#include "BattleActor.h"
#include "ArcturusFrame.h"
#include "3dContext.h"
#include "Item.h"
#include "PlaneConsts.h"
#include "MenuLists.h"
#include "Session.h"

#define BATTLE_STATE_GUARD    0x2723    // guarding
#define BATTLE_STATE_PARRY  0x2724      // parrying
#define MSG_HIT               0x2712    // "you are hit", parameter = damage
#define MSG_KO                0x2739    // knocked out at once
#define MSG_BLOCKED           0x274E    // the hit was blocked by a shield

// the item frame of a fighter's item action. The item is taken
// from the party inventory, the thrown object is created, and the item
// name is shown over the fighter.
void CSession::ThrowItem(int index, int isPlayer)
{
    CBattleActor* actor = NULL;
    if (isPlayer) {
        int id = m_party[index];
        actor = m_chars[id].m_battleObj;
        CBattleActor* targetObj = actor->m_target;
        int itemId = actor->m_skillId;
        if (actor->m_target != NULL) {
            if (actor->m_target->m_isParty) {
                // A knocked-out party member can only receive the
                // revive item (sage, "\xbc\xbc\xc0\xcc\xc1\xf6").
                if (actor->m_target->m_state == BATTLE_STATE_DOWN) {
                    if (g_itemTable.GetItem(itemId)->m_key != "\xbc\xbc\xc0\xcc\xc1\xf6")
                        return;
                }
            } else if (actor->m_target->m_state == BATTLE_STATE_DOWN) {
                return;
            }
        }
        RemoveItem(itemId, 1);
        g_gameFrame->GetWorld()->CreateItem(actor, targetObj, itemId);
    } else {
        // The enemy branch also takes the item from the party inventory.
        // Its only caller (the party AI) never takes this
        // branch, so this has no effect in the game.
        actor = m_enemies[index].m_battleObj;
        if (actor->m_target != NULL && actor->m_target->m_state == BATTLE_STATE_DOWN)
            return;
        CBattleActor* targetObj = actor->m_target;
        int itemId = actor->m_skillId;
        RemoveItem(itemId, 1);
        g_gameFrame->GetWorld()->CreateItem(actor, targetObj, itemId);
    }
#if defined(ARC_FAMILY_2001)
    // The 2001 family uses the item key (+0x04); its ITM has no m_name.
    actor->ShowCaption(g_itemTable.GetItem(actor->m_skillId)->m_key.c_str());
#else
    actor->ShowCaption(g_itemTable.GetItem(actor->m_skillId)->m_name.c_str());
#endif
}

// the thrown item has arrived; apply it. Nothing happens for
// an illusion (a copy made by a skill), or when the target went down
// meanwhile (except the revive item on a party member).
void CSession::UseItem(int srcIndex, int srcIsPlayer, int dstIndex, int dstIsPlayer,
                       int item, CActor* sender, int illusion)
{
    if (illusion)
        return;

    if (srcIsPlayer) {
        int id = m_party[srcIndex];
        CBattleActor* userObj = m_chars[id].m_battleObj;
        if (userObj->m_target != NULL) {
            if (userObj->m_target->m_isParty) {
                if (userObj->m_target->m_state == BATTLE_STATE_DOWN) {
                    if (g_itemTable.GetItem(item)->m_key != "\xbc\xbc\xc0\xcc\xc1\xf6")
                        return;
                }
            } else if (userObj->m_target->m_state == BATTLE_STATE_DOWN) {
                return;
            }
        }
        int targetKind = g_itemTable.m_items[item]->Get(16);
        switch (targetKind) {
        case 0:
        case 2:
            if (dstIsPlayer)
                UseItemPartyToParty(srcIndex, dstIndex, item);
            else
                UseItemPartyToEnemy(srcIndex, dstIndex, item);
            break;
        case 1:
            UseItemPartyToAllParty(srcIndex, item);
            break;
        case 3:
            UseItemPartyToAllEnemies(srcIndex, item);
            break;
        case 4:
            // BUG-BATTLE-023: an area item gets the x coordinate twice.
            { posInfo p(userObj->m_destX, userObj->m_destZ); UseItemPartyToArea(srcIndex, item, p); }
            break;
        case 5:
            UseItemPartyToUnspecified(srcIndex, item);
            break;
        case 6:
            UseItemPartyToEnvironment(srcIndex, item);
            break;
        }
    } else {
        CBattleActor* userObj = m_enemies[srcIndex].m_battleObj;
        if (userObj->m_target != NULL) {
            if (userObj->m_target->m_state == BATTLE_STATE_DOWN)
                return;
        } else {
            return;
        }
        int targetKind = g_itemTable.m_items[item]->Get(16);
        switch (targetKind) {
        case 0:
        case 2:
            if (dstIsPlayer)
                UseItemEnemyToParty(srcIndex, dstIndex, item);
            else
                UseItemEnemyToEnemy(srcIndex, dstIndex, item);
            break;
        case 1:
            UseItemEnemyToAllParty(srcIndex, item);
            break;
        case 3:
            UseItemEnemyToAllEnemies(srcIndex, item);
            break;
        case 4:
            // The same bug.
            { posInfo p(userObj->m_destX, userObj->m_destX); UseItemEnemyToArea(srcIndex, item, p); }
            break;
        case 5:
            UseItemEnemyToUnspecified(srcIndex, item);
            break;
        case 6:
            UseItemEnemyToEnvironment(srcIndex, item);
            break;
        }
    }

    // Refresh the item menu (counts may have changed).
    g_items.Build(g_items.m_category, 0);

    // Event flags for the scripts: "__itemuse" + user + item, and for an
    // attack item "__itemattack" + target + item.
    if (srcIsPlayer)
        SetItemUseFlag(m_chars[m_party[srcIndex]].m_engName, g_itemTable.m_items[item]->m_key);
    else
        SetItemUseFlag(m_enemies[srcIndex].m_name, g_itemTable.m_items[item]->m_key);

    if (g_itemTable.m_items[item]->m_type == 9) {
        if (dstIsPlayer)
            SetItemAttackFlag(m_chars[m_party[dstIndex]].m_engName, g_itemTable.m_items[item]->m_key);
        else
            SetItemAttackFlag(m_enemies[dstIndex].m_name, g_itemTable.m_items[item]->m_key);
    }
}

// a party member uses an item on a party member (possibly
// themself). partyId and targetSlot are party slots.
void CSession::UseItemPartyToParty(int partyId, int targetSlot, int itemId)
{
    int userId = m_party[partyId];
    int targetId = m_party[targetSlot];
    // Param() keeps two rows of pool values; a skill user reads the
    // second row.
    int isSkill = 1 - m_chars[targetId].m_usesMagic;
    ITM* itemObj = g_itemTable.m_items[itemId];

    // Surgical gloves in either accessory slot of the user double the
    // effect of most items.
    int doses = 1;
    if (g_itemTable.GetItem(m_chars[m_party[partyId]].GetAccessory1())->m_key == "\xbc\xf6\xbc\xfa\xc0\xe5\xb0\xa9"
        || g_itemTable.GetItem(m_chars[m_party[partyId]].GetAccessory2())->m_key == "\xbc\xf6\xbc\xfa\xc0\xe5\xb0\xa9")
        doses = 2;

    // Eight items are handled by name before the type switch.
    if (g_itemTable.GetItem(itemId)->m_key == "\xb8\xe0\xb5\xf9\xc5\xf8") {
        // Mending tool: a fifth of the maximum BP.
        m_chars[targetId].m_mp += m_chars[targetId].m_maxMp / 5;
        if (m_chars[targetId].m_mp > m_chars[targetId].m_maxMp)
            m_chars[targetId].m_mp = m_chars[targetId].m_maxMp;
    } else if (g_itemTable.GetItem(itemId)->m_key == "\xb8\xae\xc6\xe4\xbe\xee\xc5\xb0\xc6\xae") {
        // Repair kit: the whole BP.
        m_chars[targetId].m_mp += m_chars[targetId].m_maxMp;
        if (m_chars[targetId].m_mp > m_chars[targetId].m_maxMp)
            m_chars[targetId].m_mp = m_chars[targetId].m_maxMp;
    } else if (g_itemTable.GetItem(itemId)->m_key == "\xb9\xb0\xc0\xc7\xba\xf1\xbe\xe0") {
        // The four elixirs give 70 % of one skill pool, and only to the
        // characters that have that element: water is Ai's second pool,
        // earth the third pool and fire the first pool of Ai and Sizz,
        // wind Sizz's second pool.
        if (m_chars[targetId].m_engName == "ai") {
            m_chars[targetId].m_sp2 += m_chars[targetId].m_maxSp2 * 7 / 10;
            if (m_chars[targetId].m_sp2 > m_chars[targetId].m_maxSp2)
                m_chars[targetId].m_sp2 = m_chars[targetId].m_maxSp2;
        }
    } else if (g_itemTable.GetItem(itemId)->m_key == "\xb6\xa5\xc0\xc7\xba\xf1\xbe\xe0") {
        if (m_chars[targetId].m_engName == "ai"
            || m_chars[targetId].m_engName == "sizz"
            || m_chars[targetId].m_engName == "sizz2") {
            m_chars[targetId].m_sp3 += m_chars[targetId].m_maxSp3 * 7 / 10;
            if (m_chars[targetId].m_sp3 > m_chars[targetId].m_maxSp3)
                m_chars[targetId].m_sp3 = m_chars[targetId].m_maxSp3;
        }
    } else if (g_itemTable.GetItem(itemId)->m_key == "\xba\xd2\xc0\xc7\xba\xf1\xbe\xe0") {
        if (m_chars[targetId].m_engName == "ai"
            || m_chars[targetId].m_engName == "sizz"
            || m_chars[targetId].m_engName == "sizz2") {
            m_chars[targetId].m_sp1 += m_chars[targetId].m_maxSp1 * 7 / 10;
            if (m_chars[targetId].m_sp1 > m_chars[targetId].m_maxSp1)
                m_chars[targetId].m_sp1 = m_chars[targetId].m_maxSp1;
        }
    } else if (g_itemTable.GetItem(itemId)->m_key == "\xb9\xd9\xb6\xf7\xc0\xc7\xba\xf1\xbe\xe0") {
        if (m_chars[targetId].m_engName == "sizz"
            || m_chars[targetId].m_engName == "sizz2") {
            m_chars[targetId].m_sp2 += m_chars[targetId].m_maxSp2 * 7 / 10;
            if (m_chars[targetId].m_sp2 > m_chars[targetId].m_maxSp2)
                m_chars[targetId].m_sp2 = m_chars[targetId].m_maxSp2;
        }
    } else if (g_itemTable.GetItem(itemId)->m_key == "\xbf\xa4\xb7\xb9\xb8\xe0\xc5\xbb\xc3\xad\xc0\xfa") {
        // Elemental charger: half of each of the three skill pools.
        m_chars[targetId].m_sp1 += m_chars[targetId].m_maxSp1 / 2;
        if (m_chars[targetId].m_sp1 > m_chars[targetId].m_maxSp1)
            m_chars[targetId].m_sp1 = m_chars[targetId].m_maxSp1;
        m_chars[targetId].m_sp2 += m_chars[targetId].m_maxSp2 / 2;
        if (m_chars[targetId].m_sp2 > m_chars[targetId].m_maxSp2)
            m_chars[targetId].m_sp2 = m_chars[targetId].m_maxSp2;
        m_chars[targetId].m_sp3 += m_chars[targetId].m_maxSp3 / 2;
        if (m_chars[targetId].m_sp3 > m_chars[targetId].m_maxSp3)
            m_chars[targetId].m_sp3 = m_chars[targetId].m_maxSp3;
    } else if (g_itemTable.GetItem(itemId)->m_key == "\xbc\xba\xbc\xf6") {
        // Holy water: clears the status bits 0x10 and 0x08.
        SetStatus(&m_chars[targetId], 0x10, 0);
        SetStatus(&m_chars[targetId], 0x08, 0);
    } else {
        switch (itemObj->m_type) {
        case 7:
            // Recovery: BP, the three skill pools and HP, each times
            // doses and capped at its maximum. Nothing for a target with
            // the status bit 0x80.
            if (!(m_chars[targetId].m_status & 0x80)) {
                m_chars[targetId].m_mp += itemObj->Get(6) * doses;
                if (m_chars[targetId].m_mp > m_chars[targetId].m_maxMp)
                    m_chars[targetId].m_mp = m_chars[targetId].m_maxMp;
                m_chars[targetId].m_sp1 += itemObj->Param(isSkill * 3 + 1) * doses;
                if (m_chars[targetId].m_sp1 > m_chars[targetId].m_maxSp1)
                    m_chars[targetId].m_sp1 = m_chars[targetId].m_maxSp1;
                m_chars[targetId].m_sp2 += itemObj->Param(isSkill * 3 + 2) * doses;
                if (m_chars[targetId].m_sp2 > m_chars[targetId].m_maxSp2)
                    m_chars[targetId].m_sp2 = m_chars[targetId].m_maxSp2;
                m_chars[targetId].m_sp3 += itemObj->Param(isSkill * 3 + 3) * doses;
                if (m_chars[targetId].m_sp3 > m_chars[targetId].m_maxSp3)
                    m_chars[targetId].m_sp3 = m_chars[targetId].m_maxSp3;
                m_chars[targetId].m_hp += itemObj->Get(25) * doses;
                if (m_chars[targetId].m_hp > m_chars[targetId].m_maxHp)
                    m_chars[targetId].m_hp = m_chars[targetId].m_maxHp;
            }
            break;
        case 8: {
            // Cure: clear the status bit (stat 17, 1-based) and, for a
            // skill user, refill the three skill pools.
            int bit = itemObj->Get(17);
            if (bit) {
                int one = 1;
                SetStatus(&m_chars[targetId], one << (bit - 1), 0);
            }
            if (isSkill) {
                m_chars[targetId].m_sp1 += itemObj->Param(2) * doses;
                if (m_chars[targetId].m_sp1 > m_chars[targetId].m_maxSp1)
                    m_chars[targetId].m_sp1 = m_chars[targetId].m_maxSp1;
                m_chars[targetId].m_sp2 += itemObj->Param(3) * doses;
                if (m_chars[targetId].m_sp2 > m_chars[targetId].m_maxSp2)
                    m_chars[targetId].m_sp2 = m_chars[targetId].m_maxSp2;
                m_chars[targetId].m_sp3 += itemObj->Param(4) * doses;
                if (m_chars[targetId].m_sp3 > m_chars[targetId].m_maxSp3)
                    m_chars[targetId].m_sp3 = m_chars[targetId].m_maxSp3;
            }
            break;
        }
        case 9: {
            // Attack item: damage by element (the party has no element)
            // and by height.
            int atkElem = itemObj->Get(9);
            int defElement = 0;
            int damage = itemObj->Get(18);
            damage = ElementDamage(damage, atkElem, defElement);
            float srcHeight = GetHeight(partyId, 1);
            float dstHeight = GetHeight(targetSlot, 1);
            damage = HeightBonus(damage, srcHeight, dstHeight);
            if (m_chars[targetId].m_battleObj == NULL)
                break;
            // A large shield on the target stops the item.
            if (g_itemTable.GetItem(m_chars[m_party[targetSlot]].GetShield())->m_key == "\xb6\xf3\xc1\xf6\xbd\xaf\xb5\xe5") {
                m_chars[targetId].m_battleObj->Message(m_chars[userId].m_battleObj, MSG_BLOCKED, 0, 0, 0);
            } else {
                m_chars[targetId].m_battleObj->Message(m_chars[userId].m_battleObj, MSG_HIT, damage, 0, 0);
                if (m_chars[targetId].m_battleObj->m_state != BATTLE_STATE_GUARD
                    && m_chars[targetId].m_battleObj->m_state != BATTLE_STATE_PARRY)
                    m_chars[targetId].m_battleObj->ShowDamage(damage, m_chars[targetId].m_battleObj->m_isParty, 0, 0, 0, 0, 0);
            }
            // A holy item (element 5) knocks out an undead target
            // (status statusBit 0x40) at once.
            if (atkElem == 5 && (m_chars[targetId].m_status & 0x40))
                m_chars[targetId].m_battleObj->Message(NULL, MSG_KO, 0, 0, 0);
            int statusBit = itemObj->Get(17);
            if (statusBit) {
                int one = 1;
                SetStatus(&m_chars[targetId], one << (statusBit - 1), 1);
            }
            break;
        }
        case 10:
            // Upitem: a stat bonus.
            m_chars[targetId].m_itemBonus0 += itemObj->Param(0) * doses;
            m_chars[targetId].m_itemBonus1 += itemObj->Param(1) * doses;
            m_chars[targetId].m_itemBonus2 += itemObj->Param(2) * doses;
            m_chars[targetId].m_itemBonus3 += itemObj->Param(3) * doses;
            m_chars[targetId].m_itemBonus4 += itemObj->Param(4) * doses;
            m_chars[targetId].UpdateStats();
            break;
        case 11: {
            // Upitem2: clear the status bit, then raise the base stats
            // for good.
            int bit = itemObj->Get(17);
            if (bit) {
                int one = 1;
                SetStatus(&m_chars[targetId], one << (bit - 1), 0);
            }
            m_chars[targetId].m_baseStat0 += itemObj->Param(0) * doses;
            m_chars[targetId].m_baseStat1 += itemObj->Param(1) * doses;
            m_chars[targetId].m_baseStat2 += itemObj->Param(2) * doses;
            m_chars[targetId].m_baseStat3 += itemObj->Param(3) * doses;
            m_chars[targetId].m_baseStat4 += itemObj->Param(4) * doses;
            m_chars[targetId].UpdateLevel();
            break;
        }
        case 12:
            // Downitem: a stat penalty (the gloves do not double it).
            m_chars[targetId].m_itemBonus0 -= itemObj->Param(0);
            m_chars[targetId].m_itemBonus1 -= itemObj->Param(1);
            m_chars[targetId].m_itemBonus2 -= itemObj->Param(2);
            m_chars[targetId].m_itemBonus3 -= itemObj->Param(3);
            m_chars[targetId].m_itemBonus4 -= itemObj->Param(4);
            m_chars[targetId].UpdateStats();
            break;
        }
    }
}

// an item on every party member (the user included).
void CSession::UseItemPartyToAllParty(int partyId, int itemId)
{
    for (int i = 0; i < m_partySize; i++)
        UseItemPartyToParty(partyId, i, itemId);
}

// a party member uses an item on an enemy.
void CSession::UseItemPartyToEnemy(int partyId, int enemyId, int itemId)
{
    int charId = m_party[partyId];
    ITM* itemInfo = g_itemTable.m_items[itemId];
    // The surgical gloves double the effect here too.
    int doses = 1;
    if (g_itemTable.GetItem(m_chars[m_party[partyId]].GetAccessory1())->m_key == "\xbc\xf6\xbc\xfa\xc0\xe5\xb0\xa9"
        || g_itemTable.GetItem(m_chars[m_party[partyId]].GetAccessory2())->m_key == "\xbc\xf6\xbc\xfa\xc0\xe5\xb0\xa9")
        doses = 2;

    switch (itemInfo->m_type) {
    case 7:
        // Recovery: BP and HP, times doses, capped at the maximum.
        m_enemies[enemyId].m_bp += itemInfo->Get(6) * doses;
        if (m_enemies[enemyId].m_bp > m_enemies[enemyId].m_maxBp)
            m_enemies[enemyId].m_bp = m_enemies[enemyId].m_maxBp;
        m_enemies[enemyId].m_hp += itemInfo->Get(25) * doses;
        if (m_enemies[enemyId].m_hp > m_enemies[enemyId].m_maxHp)
            m_enemies[enemyId].m_hp = m_enemies[enemyId].m_maxHp;
        break;
    case 8: {
        int bit = itemInfo->Get(17);
        if (bit) {
            int one = 1;
            SetEnemyStatus(&m_enemies[enemyId], one << (bit - 1), 0);
        }
        break;
    }
    case 9: {
        // Attack item: damage by the element against the enemy's own
        // element, and by height.
        int atkElem = itemInfo->Get(9);
        int defElement = m_enemies[enemyId].m_element;
        int damage = itemInfo->Get(18);
        damage = ElementDamage(damage, atkElem, defElement);
        float srcHeight = GetHeight(partyId, 1);
        float dstHeight = GetHeight(enemyId, 0);
        damage = HeightBonus(damage, srcHeight, dstHeight);
        if (m_enemies[enemyId].m_battleObj == NULL)
            break;
        m_enemies[enemyId].m_battleObj->Message(m_chars[charId].m_battleObj, MSG_HIT, damage, 0, 0);
        if (m_enemies[enemyId].m_battleObj->m_state != BATTLE_STATE_GUARD
            && m_enemies[enemyId].m_battleObj->m_state != BATTLE_STATE_PARRY)
            m_enemies[enemyId].m_battleObj->ShowDamage(damage, m_enemies[enemyId].m_battleObj->m_isParty, 0, 0, 0, 0, 0);
        // A holy item knocks out an undead enemy at once.
        if (atkElem == 5 && (m_enemies[enemyId].m_status & 0x40))
            m_enemies[enemyId].m_battleObj->Message(NULL, MSG_KO, 0, 0, 0);
        int statusBit = itemInfo->Get(17);
        if (statusBit) {
            int one = 1;
            SetEnemyStatus(&m_enemies[enemyId], one << (statusBit - 1), 1);
        }
        break;
    }
    case 10:
        // Upitem: attack, stat 0x6C, speed and luck.
        m_enemies[enemyId].m_attack += itemInfo->Get(0) * doses;
        m_enemies[enemyId].m_stat6C += itemInfo->Get(1) * doses;
        m_enemies[enemyId].m_speed += itemInfo->Get(3) * doses;
        m_enemies[enemyId].m_luck += itemInfo->Get(19) * doses;
        break;
    case 11: {
        // Upitem2: clear the status bit, then the same four stats from
        // other item stats.
        int bit = itemInfo->Get(17);
        if (bit) {
            int one = 1;
            SetEnemyStatus(&m_enemies[enemyId], one << (bit - 1), 0);
        }
        m_enemies[enemyId].m_attack += itemInfo->Get(23) * doses;
        m_enemies[enemyId].m_stat6C += itemInfo->Get(20) * doses;
        m_enemies[enemyId].m_speed += itemInfo->Get(22) * doses;
        m_enemies[enemyId].m_luck += itemInfo->Get(5) * doses;
        break;
    }
    case 12:
        // Downitem: the four stats go down, but not below 0.
        m_enemies[enemyId].m_attack -= itemInfo->Get(0);
        m_enemies[enemyId].m_stat6C -= itemInfo->Get(1);
        m_enemies[enemyId].m_speed -= itemInfo->Get(3);
        m_enemies[enemyId].m_luck -= itemInfo->Get(19);
        if (m_enemies[enemyId].m_attack < 0)
            m_enemies[enemyId].m_attack = 0;
        if (m_enemies[enemyId].m_stat6C < 0)
            m_enemies[enemyId].m_stat6C = 0;
        if (m_enemies[enemyId].m_speed < 0)
            m_enemies[enemyId].m_speed = 0;
        if (m_enemies[enemyId].m_luck < 0)
            m_enemies[enemyId].m_luck = 0;
        break;
    }
}

// an item on every enemy slot in use.
void CSession::UseItemPartyToAllEnemies(int partyId, int itemId)
{
    for (int i = 0; i < 6; i++) {
        if (m_enemies[i].m_battleObj != NULL)
            UseItemPartyToEnemy(partyId, i, itemId);
    }
}

// never written. They only show an error
// with the function's own signature; these strings give the names of the
// whole family.
void CSession::UseItemPartyToArea(int partyId, int itemId, posInfo& pos)
{
    ShowError("void\tCSession :: UseItemPartyToArea\t\t\t(int partyId, int itemId, posInfo &pos)");
}

void CSession::UseItemPartyToUnspecified(int partyId, int itemId)
{
    ShowError("void\tCSession :: UseItemPartyToUnspecified\t(int partyId, int itemId)");
}

void CSession::UseItemPartyToEnvironment(int partyId, int itemId)
{
    ShowError("void\tCSession :: UseItemPartyToEnvironment\t(int partyId, int itemId)");
}

// an enemy uses an item on a party member. Like
// UseItemPartyToParty without the named items and the gloves.
void CSession::UseItemEnemyToParty(int enemyId, int targetSlot, int itemId)
{
    int charId = m_party[targetSlot];
    int isSkill = 1 - m_chars[charId].m_usesMagic;
    ITM* itemInfo = g_itemTable.m_items[itemId];

    switch (itemInfo->m_type) {
    case 7:
        // Recovery: BP, the three skill pools and HP (no doses and no
        // status test here).
        m_chars[charId].m_mp += itemInfo->Get(6);
        if (m_chars[charId].m_mp > m_chars[charId].m_maxMp)
            m_chars[charId].m_mp = m_chars[charId].m_maxMp;
        m_chars[charId].m_sp1 += itemInfo->Param(isSkill * 3 + 1);
        if (m_chars[charId].m_sp1 > m_chars[charId].m_maxSp1)
            m_chars[charId].m_sp1 = m_chars[charId].m_maxSp1;
        m_chars[charId].m_sp2 += itemInfo->Param(isSkill * 3 + 2);
        if (m_chars[charId].m_sp2 > m_chars[charId].m_maxSp2)
            m_chars[charId].m_sp2 = m_chars[charId].m_maxSp2;
        m_chars[charId].m_sp3 += itemInfo->Param(isSkill * 3 + 3);
        if (m_chars[charId].m_sp3 > m_chars[charId].m_maxSp3)
            m_chars[charId].m_sp3 = m_chars[charId].m_maxSp3;
        m_chars[charId].m_hp += itemInfo->Get(25);
        if (m_chars[charId].m_hp > m_chars[charId].m_maxHp)
            m_chars[charId].m_hp = m_chars[charId].m_maxHp;
        break;
    case 8: {
        int bit = itemInfo->Get(17);
        if (bit) {
            int one = 1;
            SetStatus(&m_chars[charId], one << (bit - 1), 0);
        }
        break;
    }
    case 9: {
        // Attack item: no shield test and no holy test on this side.
        int atkElem = itemInfo->Get(9);
        int defElement = 0;
        int damage = itemInfo->Get(18);
        damage = ElementDamage(damage, atkElem, defElement);
        float srcHeight = GetHeight(enemyId, 0);
        float dstHeight = GetHeight(targetSlot, 1);
        damage = HeightBonus(damage, srcHeight, dstHeight);
        if (m_chars[charId].m_battleObj == NULL)
            break;
        m_chars[charId].m_battleObj->Message(m_enemies[enemyId].m_battleObj, MSG_HIT, damage, 0, 0);
        if (m_chars[charId].m_battleObj->m_state != BATTLE_STATE_GUARD
            && m_chars[charId].m_battleObj->m_state != BATTLE_STATE_PARRY)
            m_chars[charId].m_battleObj->ShowDamage(damage, m_chars[charId].m_battleObj->m_isParty, 0, 0, 0, 0, 0);
        int statusBit = itemInfo->Get(17);
        if (statusBit) {
            int one = 1;
            SetStatus(&m_chars[charId], one << (statusBit - 1), 1);
        }
        break;
    }
    case 10:
        m_chars[charId].m_itemBonus0 += itemInfo->Param(0);
        m_chars[charId].m_itemBonus1 += itemInfo->Param(1);
        m_chars[charId].m_itemBonus2 += itemInfo->Param(2);
        m_chars[charId].m_itemBonus3 += itemInfo->Param(3);
        m_chars[charId].m_itemBonus4 += itemInfo->Param(4);
        m_chars[charId].UpdateStats();
        break;
    case 11: {
        int bit = itemInfo->Get(17);
        if (bit) {
            int one = 1;
            SetStatus(&m_chars[charId], one << (bit - 1), 0);
        }
        m_chars[charId].m_baseStat0 += itemInfo->Param(0);
        m_chars[charId].m_baseStat1 += itemInfo->Param(1);
        m_chars[charId].m_baseStat2 += itemInfo->Param(2);
        m_chars[charId].m_baseStat3 += itemInfo->Param(3);
        m_chars[charId].m_baseStat4 += itemInfo->Param(4);
        m_chars[charId].UpdateLevel();
        break;
    }
    case 12:
        m_chars[charId].m_itemBonus0 -= itemInfo->Param(0);
        m_chars[charId].m_itemBonus1 -= itemInfo->Param(1);
        m_chars[charId].m_itemBonus2 -= itemInfo->Param(2);
        m_chars[charId].m_itemBonus3 -= itemInfo->Param(3);
        m_chars[charId].m_itemBonus4 -= itemInfo->Param(4);
        m_chars[charId].UpdateStats();
        break;
    }
}

// an enemy item on every party member.
void CSession::UseItemEnemyToAllParty(int enemyId, int itemId)
{
    for (int i = 0; i < m_partySize; i++)
        UseItemEnemyToParty(enemyId, i, itemId);
}

// an enemy uses an item on an enemy (itself included).
void CSession::UseItemEnemyToEnemy(int enemyId, int targetId, int itemId)
{
    ITM* itemObj = g_itemTable.m_items[itemId];

    switch (itemObj->m_type) {
    case 7:
        // Recovery: BP and HP, capped at the maximum.
        m_enemies[targetId].m_bp += itemObj->Get(6);
        if (m_enemies[targetId].m_bp > m_enemies[targetId].m_maxBp)
            m_enemies[targetId].m_bp = m_enemies[targetId].m_maxBp;
        m_enemies[targetId].m_hp += itemObj->Get(25);
        if (m_enemies[targetId].m_hp > m_enemies[targetId].m_maxHp)
            m_enemies[targetId].m_hp = m_enemies[targetId].m_maxHp;
        break;
    case 8: {
        int bit = itemObj->Get(17);
        if (bit) {
            int one = 1;
            SetEnemyStatus(&m_enemies[targetId], one << (bit - 1), 0);
        }
        break;
    }
    case 9: {
        // Attack item: damage by the element against the enemy's own
        // element, and by height.
        int atkElem = itemObj->Get(9);
        int defElement = m_enemies[targetId].m_element;
        int damage = itemObj->Get(18);
        damage = ElementDamage(damage, atkElem, defElement);
        float srcHeight = GetHeight(enemyId, 0);
        float dstHeight = GetHeight(targetId, 0);
        damage = HeightBonus(damage, srcHeight, dstHeight);
        if (m_enemies[targetId].m_battleObj == NULL)
            break;
        m_enemies[targetId].m_battleObj->Message(m_enemies[enemyId].m_battleObj, MSG_HIT, damage, 0, 0);
        if (m_enemies[targetId].m_battleObj->m_state != BATTLE_STATE_GUARD
            && m_enemies[targetId].m_battleObj->m_state != BATTLE_STATE_PARRY)
            m_enemies[targetId].m_battleObj->ShowDamage(damage, m_enemies[targetId].m_battleObj->m_isParty, 0, 0, 0, 0, 0);
        int statusBit = itemObj->Get(17);
        if (statusBit) {
            int one = 1;
            SetEnemyStatus(&m_enemies[targetId], one << (statusBit - 1), 1);
        }
        break;
    }
    case 10:
        // Upitem: attack, stat 0x6C, speed and luck.
        m_enemies[targetId].m_attack += itemObj->Get(0);
        m_enemies[targetId].m_stat6C += itemObj->Get(1);
        m_enemies[targetId].m_speed += itemObj->Get(3);
        m_enemies[targetId].m_luck += itemObj->Get(19);
        break;
    case 11: {
        // Upitem2: clear the status bit, then the same four stats from
        // other item stats.
        int bit = itemObj->Get(17);
        if (bit) {
            int one = 1;
            SetEnemyStatus(&m_enemies[targetId], one << (bit - 1), 0);
        }
        m_enemies[targetId].m_attack += itemObj->Get(23);
        m_enemies[targetId].m_stat6C += itemObj->Get(20);
        m_enemies[targetId].m_speed += itemObj->Get(22);
        m_enemies[targetId].m_luck += itemObj->Get(5);
        break;
    }
    case 12:
        // Downitem: the four stats go down, but not below 0.
        m_enemies[targetId].m_attack -= itemObj->Get(0);
        m_enemies[targetId].m_stat6C -= itemObj->Get(1);
        m_enemies[targetId].m_speed -= itemObj->Get(3);
        m_enemies[targetId].m_luck -= itemObj->Get(19);
        if (m_enemies[targetId].m_attack < 0)
            m_enemies[targetId].m_attack = 0;
        if (m_enemies[targetId].m_stat6C < 0)
            m_enemies[targetId].m_stat6C = 0;
        if (m_enemies[targetId].m_speed < 0)
            m_enemies[targetId].m_speed = 0;
        if (m_enemies[targetId].m_luck < 0)
            m_enemies[targetId].m_luck = 0;
        break;
    }
}

// an enemy item on every enemy slot in use.
void CSession::UseItemEnemyToAllEnemies(int enemyId, int itemId)
{
    for (int i = 0; i < 6; i++) {
        if (m_enemies[i].m_battleObj != NULL)
            UseItemEnemyToEnemy(enemyId, i, itemId);
    }
}

// empty.
void CSession::UseItemEnemyToArea(int enemyId, int itemId, posInfo& pos)
{
}

void CSession::UseItemEnemyToUnspecified(int enemyId, int itemId)
{
}

void CSession::UseItemEnemyToEnvironment(int enemyId, int itemId)
{
}
