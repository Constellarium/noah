#include <ctime>
// Session.cpp - the game data (CSession), first part: battle
// speeds, levels, the new-game reset, inventory, names and the event
// flags of the battle scripts.

#include "Common.h"
#include "App.h"
#include "BattleActor.h"
#include "ArcturusFrame.h"
#include "3dContext.h"
#include "Item.h"
#include "Magic.h"
#include "MenuLists.h"
#include "Session.h"
#include "platform/bindings.h"
#include "platform/edition.h"
#include "Skill.h"
#include "SkillList.h"
#include "GameData.h"
#include "Controller.h"
#include "SceneManager.h"
#include "BattleEnemy.h"
#include "ResMgr.h"
#include "TextRes.h"
#include "Tokenizer.h"
#include "Mixer.h"
#include "Wave.h"
#include "Setup.h"
#include "SaveStream.h"
#include "Music.h"
#include "RC.h"

const int g_emptyEquip[8] = { 1, 2, 0, 4, 6, 3, 5, 5 };

// Recompute the battle speed figures: the highest, lowest and
// average speed of the live fighters, then every fighter's distance
// from the average.
void CSession::UpdateBattleSpeeds()
{
    int sum, count, slot;
    m_maxSpeed = 0;
    m_minSpeed = 9999;
    sum = 0;
    count = 0;
    for (slot = 0; slot < 6; slot++) {
        if (m_enemies[slot].m_battleObj != NULL) {
            sum += m_enemies[slot].m_speed;
            if (m_enemies[slot].m_speed < m_minSpeed)
                m_minSpeed = m_enemies[slot].m_speed;
            if (m_enemies[slot].m_speed > m_maxSpeed)
                m_maxSpeed = m_enemies[slot].m_speed;
            count++;
        }
    }
    for (slot = 0; slot < m_battlePartyCount; slot++) {
        CBattleActor* obj = m_chars[m_party[slot]].m_battleObj;
        if (obj != NULL) {
            int state = obj->m_state;
            if (state != BATTLE_STATE_DOWN) {
                sum += m_chars[m_party[slot]].m_speed;
                if (m_chars[m_party[slot]].m_speed < m_minSpeed)
                    m_minSpeed = m_chars[m_party[slot]].m_speed;
                if (m_chars[m_party[slot]].m_speed > m_maxSpeed)
                    m_maxSpeed = m_chars[m_party[slot]].m_speed;
                count++;
            }
        }
    }
    if (count == 0)
        return;
    m_avgSpeed = sum / count;
    for (slot = 0; slot < 6; slot++) {
        if (m_enemies[slot].m_battleObj != NULL)
            m_enemies[slot].UpdateSpeedGap();
    }
    for (slot = 0; slot < m_battlePartyCount; slot++) {
        CBattleActor* obj = m_chars[m_party[slot]].m_battleObj;
        if (obj != NULL) {
            int state = obj->m_state;
            if (state != BATTLE_STATE_DOWN)
                m_chars[m_party[slot]].UpdateSpeedGap();
        }
    }
}

// Own speed minus the average, clamped to -50..150.
void CEnemyRecord::UpdateSpeedGap()
{
    m_speedGap = m_speed - g_session.m_avgSpeed;
    if (m_speedGap > 150)
        m_speedGap = 150;
    if (m_speedGap < -50)
        m_speedGap = -50;
}

int CEnemyRecord::GetSpeedGap()
{
    return m_speedGap;
}

// As the enemy speed gap above, for a character.
void CCharRecord::UpdateSpeedGap()
{
    int speed = m_speed;
    m_speedGap = speed - g_session.m_avgSpeed;
    if (m_speedGap > 150)
        m_speedGap = 150;
    if (m_speedGap < -50)
        m_speedGap = -50;
}

int CCharRecord::GetSpeedGap()
{
    return m_speedGap;
}

// Copy character `src`'s progress onto this one (giveexp). Equipment ids above 6 are real items: they go to the
// inventory and the slot gets the plain default (ids 0-6). Maria2
// (the Act 2 Maria record) loses the earth skill.
void CCharRecord::CopyFrom(CCharRecord* src)
{
    int i;
    for (i = 0; i < 200; i++) {
        m_learned[i] = src->m_learned[i];
        m_abilityList[i] = src->m_abilityList[i];
    }
    m_level = src->m_level;
    m_024 = src->m_024;
    m_hp = src->m_hp;
    m_maxHp = src->m_maxHp;
    m_mp = src->m_mp;
    m_maxMp = src->m_maxMp;
    m_sp1 = src->m_sp1;
    m_maxSp1 = src->m_maxSp1;
    m_sp2 = src->m_sp2;
    m_maxSp2 = src->m_maxSp2;
    m_sp3 = src->m_sp3;
    m_maxSp3 = src->m_maxSp3;
    m_gauge = src->m_gauge;
    m_status = src->m_status;
    m_counterIdle = src->m_counterIdle;
    m_inBattle = src->m_inBattle;
    m_tactic = src->m_tactic;
    m_customTactic = src->m_customTactic;
    m_baseStat0 = src->m_baseStat0;
    m_baseStat1 = src->m_baseStat1;
    m_baseStat2 = src->m_baseStat2;
    m_baseStat3 = src->m_baseStat3;
    m_baseStat4 = src->m_baseStat4;
    m_stat99_0 = src->m_stat99_0;
    m_stat99_1 = src->m_stat99_1;
    m_stat99_2 = src->m_stat99_2;
    m_stat99_3 = src->m_stat99_3;
    m_stat99_4 = src->m_stat99_4;
    m_statStart0 = src->m_statStart0;
    m_statStart1 = src->m_statStart1;
    m_statStart2 = src->m_statStart2;
    m_statStart3 = src->m_statStart3;
    m_statStart4 = src->m_statStart4;
    m_growFrom0 = src->m_growFrom0;
    m_growFrom1 = src->m_growFrom1;
    m_growFrom2 = src->m_growFrom2;
    m_growFrom3 = src->m_growFrom3;
    m_growFrom4 = src->m_growFrom4;
    m_growEvery0 = src->m_growEvery0;
    m_growEvery1 = src->m_growEvery1;
    m_growEvery2 = src->m_growEvery2;
    m_growEvery3 = src->m_growEvery3;
    m_growEvery4 = src->m_growEvery4;
    m_growBy0 = src->m_growBy0;
    m_growBy1 = src->m_growBy1;
    m_growBy2 = src->m_growBy2;
    m_growBy3 = src->m_growBy3;
    m_growBy4 = src->m_growBy4;
    m_exp = src->m_exp;
    m_str = src->m_str;
    m_vit = src->m_vit;
    m_int = src->m_int;
    m_agi = src->m_agi;
    m_base5 = src->m_base5;
    m_battleMod0 = src->m_battleMod0;
    m_battleMod1 = src->m_battleMod1;
    m_battleMod2 = src->m_battleMod2;
    m_battleMod3 = src->m_battleMod3;
    m_battleMod4 = src->m_battleMod4;
    m_attack = src->m_attack;
    m_defense = src->m_defense;
    m_magicPower = src->m_magicPower;
    m_speed = src->m_speed;
    m_speedGap = src->m_speedGap;
    m_critical = src->m_critical;
    m_itemBonus0 = src->m_itemBonus0;
    m_itemBonus1 = src->m_itemBonus1;
    m_itemBonus2 = src->m_itemBonus2;
    m_itemBonus3 = src->m_itemBonus3;
    m_itemBonus4 = src->m_itemBonus4;
    m_battlePct0 = src->m_battlePct0;
    m_battlePct1 = src->m_battlePct1;
    m_battlePct2 = src->m_battlePct2;
    m_battlePct3 = src->m_battlePct3;
    m_battlePct4 = src->m_battlePct4;
    m_weapon = src->m_weapon;
    m_body = src->m_body;
    m_shield = src->m_shield;
    m_equip7F0 = src->m_equip7F0;
    m_equip7F4 = src->m_equip7F4;
    m_neck = src->m_neck;
    m_accessory1 = src->m_accessory1;
    m_accessory2 = src->m_accessory2;
    if (m_weapon > 6) {
        g_session.AddToInventory(m_weapon, 1);
        m_weapon = 2;
    }
    if (m_body > 6) {
        g_session.AddToInventory(m_body, 1);
        m_body = 0;
    }
    if (m_shield > 6) {
        g_session.AddToInventory(m_shield, 1);
        m_shield = 3;
    }
    if (m_equip7F0 > 6) {
        g_session.AddToInventory(m_equip7F0, 1);
        m_equip7F0 = 1;
    }
    if (m_equip7F4 > 6) {
        g_session.AddToInventory(m_equip7F4, 1);
        m_equip7F4 = 4;
    }
    if (m_neck > 6) {
        g_session.AddToInventory(m_neck, 1);
        m_neck = 6;
    }
    if (m_accessory1 > 6) {
        g_session.AddToInventory(m_accessory1, 1);
        m_accessory1 = 5;
    }
    if (m_accessory2 > 6) {
        g_session.AddToInventory(m_accessory2, 1);
        m_accessory2 = 5;
    }
    UpdateLevel();
    if (m_engName == "maria2")
        m_learned[g_skillTable.Find("\xc8\xeb\xbb\xd1\xb8\xae\xb1\xe2")] = 0;
}

// The battle reset: no battle object, no modifiers, the
// percentages back to 100, STONE cleared, then the stats recomputed.
void CCharRecord::ResetBattle()
{
    m_battleObj = NULL;
    m_itemBonus0 = 0;
    m_itemBonus1 = 0;
    m_itemBonus2 = 0;
    m_itemBonus3 = 0;
    m_itemBonus4 = 0;
    m_battlePct0 = 100;
    m_battlePct1 = 100;
    m_battlePct2 = 100;
    m_battlePct3 = 100;
    m_battlePct4 = 100;
    m_battleMod0 = 0;
    m_battleMod1 = 0;
    m_battleMod2 = 0;
    m_battleMod3 = 0;
    m_battleMod4 = 0;
    m_inBattle = 0;
    m_flag6F8 = 0;
    m_flag6FC = 0;
    g_session.SetStatus(this, 0x20, 0);
    UpdateStats();
}

// Put `item` into the slot its type selects on record `c` and
// recompute its level stats (the equipment preview uses a scratch copy;
// nothing goes back to the inventory here). `partySlot` is not used.
void CSession::EquipByType(int partySlot, int item, CCharRecord* c)
{
    int types[8];
    int* slots[8];
    int slot;
    types[0] = 3;
    types[1] = 0;
    types[2] = 2;
    types[3] = 4;
    types[4] = 5;
    types[5] = 1;
    types[6] = 6;
    types[7] = 6;
    slots[0] = c->HeadSlot();
    slots[1] = c->WeaponSlot();
    slots[2] = c->BodySlot();
    slots[3] = c->FeetSlot();
    slots[4] = c->NeckSlot();
    slots[5] = c->ShieldSlot();
    slots[6] = c->Accessory1Slot();
    slots[7] = c->Accessory2Slot();
    for (slot = 0; slot < 8; slot++) {
        if (types[slot] == g_itemTable.m_items[item]->m_type) {
            if (types[slot] == 1) {
                if (g_itemTable.IsWeaponKind(*slots[1])) {
                    *slots[1] = g_emptyEquip[1];
                    *slots[5] = g_emptyEquip[5];
                }
            } else if (types[slot] == 0) {
                if (g_itemTable.IsWeaponKind(*slots[1])) {
                    *slots[1] = g_emptyEquip[1];
                    *slots[5] = g_emptyEquip[5];
                }
                if (g_itemTable.IsWeaponKind(item)) {
                    *slots[1] = item;
                    *slots[5] = item;
                }
            } else if (types[slot] == 6) {
                if (g_itemTable.IsAcc2Kind(*slots[6])) {
                    *slots[6] = g_emptyEquip[6];
                    *slots[7] = g_emptyEquip[7];
                }
                if (g_itemTable.IsAcc2Kind(item)) {
                    *slots[6] = item;
                    *slots[7] = item;
                }
            }
            if (types[slot] == 6) {
                if (!g_itemTable.IsAcc2Kind(item)) {
                    if (*slots[6] == g_emptyEquip[6])
                        *slots[6] = item;
                    else if (*slots[7] == g_emptyEquip[7])
                        *slots[7] = item;
                    else
                        *slots[6] = item;
                }
            } else {
                *slots[slot] = item;
            }
            break;
        }
    }
    c->UpdateLevel();
}

// Work out the level from the experience, then the max HP
// and the five level stats, the level-up grants and the equipment
// stats. Reaching index 99 of the
// experience table shows "Oh My God!!" and reads on past the table.
void CCharRecord::UpdateLevel()
{
    int sum;
    int i;
    sum = 0;
    i = 0;
    do {
        if (i > 98)
            ShowError("Oh My God!!");
        sum += g_session.m_expTable[i];
        i++;
    } while (m_exp >= sum);
    m_level = i;
    m_maxHp = g_session.m_maxHpTable[m_level - 1];
    if (m_hp > m_maxHp)
        m_hp = m_maxHp;
    if (m_level == 99) {
        m_str = m_stat99_0;
        m_vit = m_stat99_1;
        m_int = m_stat99_2;
        m_agi = m_stat99_3;
        m_base5 = m_stat99_4;
    } else {
        m_str = (int)(m_statStart0
            + (m_level - m_growFrom0 < 0 ? 0 : m_level - m_growFrom0)
              / m_growEvery0 * m_growBy0);
        m_vit = (int)(m_statStart1
            + (m_level - m_growFrom1 < 0 ? 0 : m_level - m_growFrom1)
              / m_growEvery1 * m_growBy1);
        m_int = (int)(m_statStart2
            + (m_level - m_growFrom2 < 0 ? 0 : m_level - m_growFrom2)
              / m_growEvery2 * m_growBy2);
        m_agi = (int)(m_statStart3
            + (m_level - m_growFrom3 < 0 ? 0 : m_level - m_growFrom3)
              / m_growEvery3 * m_growBy3);
        m_base5 = (int)(m_statStart4
            + (m_level - m_growFrom4 < 0 ? 0 : m_level - m_growFrom4)
              / m_growEvery4 * m_growBy4);
    }
    m_str += m_baseStat0;
    m_vit += m_baseStat1;
    m_int += m_baseStat2;
    m_agi += m_baseStat3;
    m_base5 += m_baseStat4;
    m_024 = m_028 - 1 + m_level;
    CNameList tmp;
    g_session.LevelSkills(this, &tmp, 0);
    UpdateStats();
}

// The level-up grants. One branch per English name; each is a switch on the level
// whose cases fall through, so every grant at or below the level is
// visited. `kind` is the weapon kind, -1 with no weapon (item 2).
// maria, elluard, tenzi and kreutzer never add to `learned` (no caller
// reads it), and peach and carrot need both 쑥 and 성냥 for four grants.
void CSession::LevelSkills(CCharRecord* c, CNameList* learned, bool all)
{
    int aux;
    int tmp;
    int idx;
    learned->Clear();
    aux = c->m_charId;
    idx = g_itemTable.GetItem(c->GetWeapon())->Get(7);
    if (c->GetWeapon() == 2)
        idx = -1;
    tmp = c->m_level;
    if (all)
        tmp = 99;
    if (c->m_engName == "sizz" || c->m_engName == "sizz2") {
        learned->m_isMagic = 1;
        switch (tmp) {
        case 99: case 98: case 97: case 96: case 95: case 94: case 93: case 92: case 91: case 90:
        case 89: case 88: case 87: case 86: case 85: case 84: case 83: case 82: case 81: case 80:
        case 79: case 78: case 77: case 76: case 75: case 74: case 73: case 72: case 71: case 70:
        case 69: case 68: case 67: case 66: case 65: case 64: case 63: case 62: case 61: case 60:
        case 59: case 58: case 57: case 56: case 55: case 54: case 53: case 52: case 51: case 50:
            if (!KnowsMagic(aux, 1, g_magicTable.Find("\xbd\xba\xc6\xe7_\xb8\xae\xc7\xc3\xb7\xba\xc6\xae"))) {  // 스펠_리플렉트
                g_session.AddMagic(aux, "\xbd\xba\xc6\xe7_\xb8\xae\xc7\xc3\xb7\xba\xc6\xae");  // 스펠_리플렉트
                learned->push_back(g_magicTable.Find("\xbd\xba\xc6\xe7_\xb8\xae\xc7\xc3\xb7\xba\xc6\xae"));  // 스펠_리플렉트
            }
        case 49: case 48: case 47: case 46: case 45: case 44: case 43: case 42:
            if (!KnowsMagic(aux, 1, g_magicTable.Find("\xc5\xac\xb7\xb9\xc0\xcc_\xbb\xe7\xc0\xcc\xc5\xa9\xb7\xd0_\xb8\xb5"))) {  // 클레이_사이크론_링
                g_session.AddMagic(aux, "\xc5\xac\xb7\xb9\xc0\xcc_\xbb\xe7\xc0\xcc\xc5\xa9\xb7\xd0_\xb8\xb5");  // 클레이_사이크론_링
                learned->push_back(g_magicTable.Find("\xc5\xac\xb7\xb9\xc0\xcc_\xbb\xe7\xc0\xcc\xc5\xa9\xb7\xd0_\xb8\xb5"));  // 클레이_사이크론_링
            }
        case 41: case 40: case 39: case 38: case 37: case 36: case 35: case 34: case 33: case 32:
        case 31: case 30: case 29:
            if (!KnowsMagic(aux, 1, g_magicTable.Find("\xbd\xba\xc6\xe7_\xc7\xc1\xb7\xce\xc5\xd8\xc6\xae"))) {  // 스펠_프로텍트
                g_session.AddMagic(aux, "\xbd\xba\xc6\xe7_\xc7\xc1\xb7\xce\xc5\xd8\xc6\xae");  // 스펠_프로텍트
                learned->push_back(g_magicTable.Find("\xbd\xba\xc6\xe7_\xc7\xc1\xb7\xce\xc5\xd8\xc6\xae"));  // 스펠_프로텍트
            }
        case 28: case 27:
            if (!KnowsMagic(aux, 1, g_magicTable.Find("\xbe\xee\xbd\xba_\xbd\xba\xc6\xc4\xc0\xcc\xc5\xa9"))) {  // 어스_스파이크
                g_session.AddMagic(aux, "\xbe\xee\xbd\xba_\xbd\xba\xc6\xc4\xc0\xcc\xc5\xa9");  // 어스_스파이크
                learned->push_back(g_magicTable.Find("\xbe\xee\xbd\xba_\xbd\xba\xc6\xc4\xc0\xcc\xc5\xa9"));  // 어스_스파이크
            }
        case 26:
            if (!KnowsMagic(aux, 1, g_magicTable.Find("\xc0\xcf\xb7\xe7\xc0\xfc"))) {  // 일루전
                g_session.AddMagic(aux, "\xc0\xcf\xb7\xe7\xc0\xfc");  // 일루전
                learned->push_back(g_magicTable.Find("\xc0\xcf\xb7\xe7\xc0\xfc"));  // 일루전
            }
        case 25: case 24:
            if (!KnowsMagic(aux, 1, g_magicTable.Find("\xbe\xee\xbd\xba_\xc4\xf9\xc0\xcc\xc5\xa9"))) {  // 어스_퀘이크
                g_session.AddMagic(aux, "\xbe\xee\xbd\xba_\xc4\xf9\xc0\xcc\xc5\xa9");  // 어스_퀘이크
                learned->push_back(g_magicTable.Find("\xbe\xee\xbd\xba_\xc4\xf9\xc0\xcc\xc5\xa9"));  // 어스_퀘이크
            }
        case 23:
            if (!KnowsMagic(aux, 1, g_magicTable.Find("\xbc\xb1\xb4\xf5_\xbd\xba\xc5\xe8"))) {  // 선더_스톰
                g_session.AddMagic(aux, "\xbc\xb1\xb4\xf5_\xbd\xba\xc5\xe8");  // 선더_스톰
                learned->push_back(g_magicTable.Find("\xbc\xb1\xb4\xf5_\xbd\xba\xc5\xe8"));  // 선더_스톰
            }
        case 22:
            if (!KnowsMagic(aux, 1, g_magicTable.Find("\xb7\xb9\xc0\xcc_\xbd\xba\xb3\xd7\xbe\xee"))) {  // 레이_스네어
                g_session.AddMagic(aux, "\xb7\xb9\xc0\xcc_\xbd\xba\xb3\xd7\xbe\xee");  // 레이_스네어
                learned->push_back(g_magicTable.Find("\xb7\xb9\xc0\xcc_\xbd\xba\xb3\xd7\xbe\xee"));  // 레이_스네어
            }
        case 21: case 20:
            if (!KnowsMagic(aux, 1, g_magicTable.Find("\xbd\xba\xc5\xe6_\xbd\xba\xc6\xc4\xc0\xcc\xc5\xa9"))) {  // 스톤_스파이크
                g_session.AddMagic(aux, "\xbd\xba\xc5\xe6_\xbd\xba\xc6\xc4\xc0\xcc\xc5\xa9");  // 스톤_스파이크
                learned->push_back(g_magicTable.Find("\xbd\xba\xc5\xe6_\xbd\xba\xc6\xc4\xc0\xcc\xc5\xa9"));  // 스톤_스파이크
            }
        case 19:
            if (!KnowsMagic(aux, 1, g_magicTable.Find("\xb3\xeb\xb9\xd9_\xbd\xba\xc5\xe8"))) {  // 노바_스톰
                g_session.AddMagic(aux, "\xb3\xeb\xb9\xd9_\xbd\xba\xc5\xe8");  // 노바_스톰
                learned->push_back(g_magicTable.Find("\xb3\xeb\xb9\xd9_\xbd\xba\xc5\xe8"));  // 노바_스톰
            }
        case 18: case 17:
            if (!KnowsMagic(aux, 1, g_magicTable.Find("\xbc\xd2\xb4\xd0_\xc4\xbf\xc5\xcd"))) {  // 소닉_커터
                g_session.AddMagic(aux, "\xbc\xd2\xb4\xd0_\xc4\xbf\xc5\xcd");  // 소닉_커터
                learned->push_back(g_magicTable.Find("\xbc\xd2\xb4\xd0_\xc4\xbf\xc5\xcd"));  // 소닉_커터
            }
        case 16: case 15:
            if (!KnowsMagic(aux, 1, g_magicTable.Find("\xbb\xf7\xb5\xe5_\xbd\xba\xc6\xc4\xc0\xcc\xc5\xa9"))) {  // 샌드_스파이크
                g_session.AddMagic(aux, "\xbb\xf7\xb5\xe5_\xbd\xba\xc6\xc4\xc0\xcc\xc5\xa9");  // 샌드_스파이크
                learned->push_back(g_magicTable.Find("\xbb\xf7\xb5\xe5_\xbd\xba\xc6\xc4\xc0\xcc\xc5\xa9"));  // 샌드_스파이크
            }
        case 14: case 13:
            if (!KnowsMagic(aux, 1, g_magicTable.Find("\xbc\xbc\xc0\xcc\xc1\xf2"))) {  // 세이즘
                g_session.AddMagic(aux, "\xbc\xbc\xc0\xcc\xc1\xf2");  // 세이즘
                learned->push_back(g_magicTable.Find("\xbc\xbc\xc0\xcc\xc1\xf2"));  // 세이즘
            }
        case 12:
            if (!KnowsMagic(aux, 1, g_magicTable.Find("\xc0\xa9\xb5\xe5_\xb1\xd7\xb6\xf3\xc0\xce\xb4\xf5"))) {  // 윈드_그라인더
                g_session.AddMagic(aux, "\xc0\xa9\xb5\xe5_\xb1\xd7\xb6\xf3\xc0\xce\xb4\xf5");  // 윈드_그라인더
                learned->push_back(g_magicTable.Find("\xc0\xa9\xb5\xe5_\xb1\xd7\xb6\xf3\xc0\xce\xb4\xf5"));  // 윈드_그라인더
            }
        case 11: case 10:
            if (!KnowsMagic(aux, 1, g_magicTable.Find("\xc0\xce\xc5\xa9\xb8\xae\xbd\xba_\xbe\xee\xc6\xae\xb7\xa2\xbc\xc7"))) {  // 인크리스_어트랙션
                g_session.AddMagic(aux, "\xc0\xce\xc5\xa9\xb8\xae\xbd\xba_\xbe\xee\xc6\xae\xb7\xa2\xbc\xc7");  // 인크리스_어트랙션
                learned->push_back(g_magicTable.Find("\xc0\xce\xc5\xa9\xb8\xae\xbd\xba_\xbe\xee\xc6\xae\xb7\xa2\xbc\xc7"));  // 인크리스_어트랙션
            }
        case 9:
            if (!KnowsMagic(aux, 1, g_magicTable.Find("\xc8\xad\xc0\xcc\xbe\xee_\xbb\xfe\xbf\xf6"))) {  // 화이어_샤워
                g_session.AddMagic(aux, "\xc8\xad\xc0\xcc\xbe\xee_\xbb\xfe\xbf\xf6");  // 화이어_샤워
                learned->push_back(g_magicTable.Find("\xc8\xad\xc0\xcc\xbe\xee_\xbb\xfe\xbf\xf6"));  // 화이어_샤워
            }
        case 8: case 7:
            if (!KnowsMagic(aux, 1, g_magicTable.Find("\xc0\xa9\xb5\xe5_\xc4\xbf\xc5\xcd"))) {  // 윈드_커터
                g_session.AddMagic(aux, "\xc0\xa9\xb5\xe5_\xc4\xbf\xc5\xcd");  // 윈드_커터
                learned->push_back(g_magicTable.Find("\xc0\xa9\xb5\xe5_\xc4\xbf\xc5\xcd"));  // 윈드_커터
            }
        case 6:
            if (!KnowsMagic(aux, 1, g_magicTable.Find("\xb5\xf0\xc5\xa9\xb8\xae\xbd\xba_\xb1\xd7\xb6\xf3\xba\xf1\xc6\xbc"))) {  // 디크리스_그라비티
                g_session.AddMagic(aux, "\xb5\xf0\xc5\xa9\xb8\xae\xbd\xba_\xb1\xd7\xb6\xf3\xba\xf1\xc6\xbc");  // 디크리스_그라비티
                learned->push_back(g_magicTable.Find("\xb5\xf0\xc5\xa9\xb8\xae\xbd\xba_\xb1\xd7\xb6\xf3\xba\xf1\xc6\xbc"));  // 디크리스_그라비티
            }
        case 5: case 4: case 3:
            if (!KnowsMagic(aux, 1, g_magicTable.Find("\xc0\xce\xc5\xa9\xb8\xae\xbd\xba_\xb1\xd7\xb6\xf3\xba\xf1\xc6\xbc"))) {  // 인크리스_그라비티
                g_session.AddMagic(aux, "\xc0\xce\xc5\xa9\xb8\xae\xbd\xba_\xb1\xd7\xb6\xf3\xba\xf1\xc6\xbc");  // 인크리스_그라비티
                learned->push_back(g_magicTable.Find("\xc0\xce\xc5\xa9\xb8\xae\xbd\xba_\xb1\xd7\xb6\xf3\xba\xf1\xc6\xbc"));  // 인크리스_그라비티
            }
        }
    } else if (c->m_engName == "maria" || c->m_engName == "maria2") {
        learned->m_isMagic = 0;
        switch (tmp) {
        case 99: case 98: case 97: case 96: case 95: case 94: case 93: case 92: case 91: case 90:
        case 89: case 88: case 87: case 86: case 85: case 84: case 83: case 82: case 81: case 80:
        case 79: case 78: case 77: case 76: case 75: case 74: case 73: case 72: case 71: case 70:
        case 69: case 68: case 67: case 66: case 65: case 64: case 63: case 62: case 61: case 60:
        case 59: case 58: case 57: case 56: case 55:
            if (idx == 2 && !KnowsSkill(aux, 1, g_skillTable.Find("\xc8\xab\xbe\xe0\xc0\xfa(\xfb\xf5\xe5\xb8\xee\xbd)"))) {  // 홍약저(紅躍抵)
                g_session.LearnSkill(aux, "\xc8\xab\xbe\xe0\xc0\xfa(\xfb\xf5\xe5\xb8\xee\xbd)");  // 홍약저(紅躍抵)
            }
        case 54: case 53: case 52: case 51: case 50: case 49: case 48: case 47: case 46: case 45:
        case 44: case 43: case 42: case 41: case 40: case 39: case 38: case 37: case 36: case 35:
        case 34: case 33: case 32: case 31: case 30: case 29: case 28: case 27: case 26: case 25:
        case 24: case 23: case 22: case 21: case 20: case 19: case 18:
            if (idx == 4 && !KnowsSkill(aux, 1, g_skillTable.Find("\xc7\xfc\xb6\xf3\xb9\xda(\xfb\xab\xd4\xfe\xda\xd0)"))) {  // 형라박(螢羅拍)
                g_session.LearnSkill(aux, "\xc7\xfc\xb6\xf3\xb9\xda(\xfb\xab\xd4\xfe\xda\xd0)");  // 형라박(螢羅拍)
            }
        case 17: case 16: case 15: case 14: case 13: case 12: case 11: case 10: case 9: case 8:
        case 7: case 6: case 5: case 4: case 3: case 2: case 1:
            if (idx == 2 && !KnowsSkill(aux, 1, g_skillTable.Find("\xbd\xc2\xb9\xda(\xe3\xb0\xda\xd0)"))) {  // 승박(昇拍)
                g_session.LearnSkill(aux, "\xbd\xc2\xb9\xda(\xe3\xb0\xda\xd0)");  // 승박(昇拍)
            }
            if (c->m_engName == "maria" && !KnowsSkill(aux, 1, g_skillTable.Find("\xc8\xeb\xbb\xd1\xb8\xae\xb1\xe2"))) {  // 흙뿌리기
                g_session.LearnSkill(aux, "\xc8\xeb\xbb\xd1\xb8\xae\xb1\xe2");  // 흙뿌리기
                learned->push_back(g_skillTable.Find("\xc8\xeb\xbb\xd1\xb8\xae\xb1\xe2"));  // 흙뿌리기
            }
        }
    } else if (c->m_engName == "elluard" || c->m_engName == "elluard2") {
        learned->m_isMagic = 0;
        switch (tmp) {
        case 99: case 98: case 97: case 96: case 95: case 94: case 93: case 92: case 91: case 90:
        case 89: case 88: case 87: case 86: case 85: case 84: case 83: case 82: case 81: case 80:
        case 79: case 78: case 77: case 76: case 75: case 74: case 73: case 72: case 71: case 70:
        case 69: case 68: case 67: case 66: case 65: case 64: case 63: case 62: case 61: case 60:
        case 59: case 58: case 57: case 56: case 55: case 54: case 53: case 52: case 51: case 50:
        case 49: case 48: case 47: case 46: case 45: case 44: case 43: case 42: case 41: case 40:
        case 39: case 38: case 37: case 36: case 35: case 34: case 33: case 32: case 31: case 30:
        case 29: case 28: case 27: case 26: case 25:
            if (idx == 6 && !KnowsSkill(aux, 1, g_skillTable.Find("\xb6\xf3\xc0\xcc\xbe\xee\xc6\xae_\xbf\xfe\xc0\xcc\xba\xea"))) {  // 라이어트_웨이브
                g_session.LearnSkill(aux, "\xb6\xf3\xc0\xcc\xbe\xee\xc6\xae_\xbf\xfe\xc0\xcc\xba\xea");  // 라이어트_웨이브
            }
        case 24: case 23: case 22: case 21: case 20: case 19: case 18: case 17: case 16: case 15:
        case 14: case 13: case 12: case 11: case 10: case 9: case 8: case 7: case 6: case 5:
        case 4: case 3:
            if (idx == 6 && !KnowsSkill(aux, 1, g_skillTable.Find("\xbf\xc1\xbd\xc3\xc7\xc7\xc6\xb2_\xb9\xf6\xbd\xba\xc6\xae"))) {  // 옥시피틀_버스트
                g_session.LearnSkill(aux, "\xbf\xc1\xbd\xc3\xc7\xc7\xc6\xb2_\xb9\xf6\xbd\xba\xc6\xae");  // 옥시피틀_버스트
            }
        }
    } else if (c->m_engName == "ai") {
        learned->m_isMagic = 1;
        switch (tmp) {
        case 99: case 98: case 97: case 96: case 95: case 94: case 93: case 92: case 91: case 90:
        case 89: case 88: case 87: case 86: case 85: case 84: case 83: case 82: case 81: case 80:
        case 79: case 78: case 77: case 76: case 75: case 74: case 73: case 72: case 71: case 70:
        case 69: case 68: case 67: case 66: case 65: case 64: case 63: case 62: case 61: case 60:
        case 59: case 58: case 57: case 56:
            if (!KnowsMagic(aux, 1, g_magicTable.Find("\xb8\xae\xc0\xfa\xb7\xba\xbc\xc7"))) {  // 리저렉션
                g_session.AddMagic(aux, "\xb8\xae\xc0\xfa\xb7\xba\xbc\xc7");  // 리저렉션
                learned->push_back(g_magicTable.Find("\xb8\xae\xc0\xfa\xb7\xba\xbc\xc7"));  // 리저렉션
            }
        case 55: case 54: case 53: case 52: case 51: case 50: case 49: case 48:
            if (!KnowsMagic(aux, 1, g_magicTable.Find("\xc5\xa5\xb8\xae\xbf\xc2"))) {  // 큐리온
                g_session.AddMagic(aux, "\xc5\xa5\xb8\xae\xbf\xc2");  // 큐리온
                learned->push_back(g_magicTable.Find("\xc5\xa5\xb8\xae\xbf\xc2"));  // 큐리온
            }
        case 47: case 46: case 45: case 44:
            if (!KnowsMagic(aux, 1, g_magicTable.Find("\xc5\xa5\xbe\xee\xb7\xaf"))) {  // 큐어러
                g_session.AddMagic(aux, "\xc5\xa5\xbe\xee\xb7\xaf");  // 큐어러
                learned->push_back(g_magicTable.Find("\xc5\xa5\xbe\xee\xb7\xaf"));  // 큐어러
            }
        case 43: case 42:
            if (!KnowsMagic(aux, 1, g_magicTable.Find("\xc5\xac\xb7\xb9\xc0\xcc_\xbb\xe7\xc0\xcc\xc5\xa9\xb7\xd0_\xb8\xb5"))) {  // 클레이_사이크론_링
                g_session.AddMagic(aux, "\xc5\xac\xb7\xb9\xc0\xcc_\xbb\xe7\xc0\xcc\xc5\xa9\xb7\xd0_\xb8\xb5");  // 클레이_사이크론_링
                learned->push_back(g_magicTable.Find("\xc5\xac\xb7\xb9\xc0\xcc_\xbb\xe7\xc0\xcc\xc5\xa9\xb7\xd0_\xb8\xb5"));  // 클레이_사이크론_링
            }
        case 41: case 40: case 39: case 38: case 37: case 36: case 35:
            if (!KnowsMagic(aux, 1, g_magicTable.Find("\xc0\xce\xc5\xa9\xb8\xae\xbd\xba_\xbd\xba\xc6\xae\xb7\xc0\xbd\xba"))) {  // 인크리스_스트렝스
                g_session.AddMagic(aux, "\xc0\xce\xc5\xa9\xb8\xae\xbd\xba_\xbd\xba\xc6\xae\xb7\xc0\xbd\xba");  // 인크리스_스트렝스
                learned->push_back(g_magicTable.Find("\xc0\xce\xc5\xa9\xb8\xae\xbd\xba_\xbd\xba\xc6\xae\xb7\xc0\xbd\xba"));  // 인크리스_스트렝스
            }
        case 34: case 33: case 32:
            if (!KnowsMagic(aux, 1, g_magicTable.Find("\xb5\xf0\xc5\xa9\xb8\xae\xbd\xba_\xbd\xba\xc6\xae\xb7\xc0\xbd\xba"))) {  // 디크리스_스트렝스
                g_session.AddMagic(aux, "\xb5\xf0\xc5\xa9\xb8\xae\xbd\xba_\xbd\xba\xc6\xae\xb7\xc0\xbd\xba");  // 디크리스_스트렝스
                learned->push_back(g_magicTable.Find("\xb5\xf0\xc5\xa9\xb8\xae\xbd\xba_\xbd\xba\xc6\xae\xb7\xc0\xbd\xba"));  // 디크리스_스트렝스
            }
        case 31: case 30: case 29: case 28: case 27: case 26: case 25: case 24: case 23: case 22:
        case 21: case 20: case 19: case 18: case 17: case 16: case 15: case 14: case 13: case 12:
        case 11: case 10: case 9: case 8: case 7: case 6: case 5: case 4: case 3: case 2:
        case 1:
            if (!KnowsMagic(aux, 1, g_magicTable.Find("\xc7\xc1\xb7\xb9\xc0\xcc"))) {  // 프레이
                g_session.AddMagic(aux, "\xc7\xc1\xb7\xb9\xc0\xcc");  // 프레이
                learned->push_back(g_magicTable.Find("\xc7\xc1\xb7\xb9\xc0\xcc"));  // 프레이
            }
            if (!KnowsMagic(aux, 1, g_magicTable.Find("\xb8\xae\xc4\xbf\xb9\xf6\xb8\xae"))) {  // 리커버리
                g_session.AddMagic(aux, "\xb8\xae\xc4\xbf\xb9\xf6\xb8\xae");  // 리커버리
                learned->push_back(g_magicTable.Find("\xb8\xae\xc4\xbf\xb9\xf6\xb8\xae"));  // 리커버리
            }
        }
    } else if (c->m_engName == "tenzi") {
        learned->m_isMagic = 0;
        switch (tmp) {
        case 99: case 98: case 97: case 96: case 95: case 94: case 93: case 92: case 91: case 90:
        case 89: case 88: case 87: case 86: case 85: case 84: case 83: case 82: case 81: case 80:
        case 79: case 78: case 77: case 76: case 75: case 74: case 73: case 72: case 71: case 70:
        case 69: case 68: case 67: case 66: case 65: case 64: case 63:
            if ((idx == 7 || idx == 8 || idx == 9) && !KnowsSkill(aux, 1, g_skillTable.Find("\xbf\xaa\xc7\xb3\xc3\xe0(\xd5\xfa\xf9\xa6\xf5\xed)"))) {  // 역풍축(靂風蹴)
                LearnSkill(aux, "\xbf\xaa\xc7\xb3\xc3\xe0(\xd5\xfa\xf9\xa6\xf5\xed)");  // 역풍축(靂風蹴)
            }
        case 62: case 61: case 60: case 59: case 58: case 57: case 56: case 55: case 54: case 53:
        case 52: case 51: case 50: case 49: case 48: case 47: case 46: case 45: case 44: case 43:
        case 42: case 41: case 40: case 39: case 38: case 37: case 36: case 35: case 34:
            if ((idx == 7 || idx == 8 || idx == 9) && !KnowsSkill(aux, 1, g_skillTable.Find("\xc0\xaf\xb0\xe8\xc0\xcd(\xea\xfc\xcd\xa2\xec\xcf)"))) {  // 유계익(流溪翼)
                LearnSkill(aux, "\xc0\xaf\xb0\xe8\xc0\xcd(\xea\xfc\xcd\xa2\xec\xcf)");  // 유계익(流溪翼)
            }
        case 33: case 32: case 31: case 30: case 29: case 28: case 27: case 26: case 25: case 24:
        case 23: case 22: case 21: case 20: case 19: case 18: case 17: case 16: case 15: case 14:
        case 13: case 12: case 11: case 10: case 9: case 8: case 7: case 6: case 5:
            if ((idx == 7 || idx == 8 || idx == 9) && !KnowsSkill(aux, 1, g_skillTable.Find("\xb5\xb5\xb8\xb3\xc3\xe0(\xd3\xee\xd8\xa1\xf5\xed)"))) {  // 도립축(倒立蹴)
                LearnSkill(aux, "\xb5\xb5\xb8\xb3\xc3\xe0(\xd3\xee\xd8\xa1\xf5\xed)");  // 도립축(倒立蹴)
            }
        }
    } else if (c->m_engName == "peach") {
        learned->m_isMagic = 0;
        switch (tmp) {
        case 99: case 98: case 97: case 96: case 95: case 94: case 93: case 92: case 91: case 90:
        case 89: case 88: case 87: case 86: case 85: case 84: case 83: case 82: case 81: case 80:
        case 79: case 78: case 77: case 76: case 75: case 74: case 73: case 72: case 71: case 70:
        case 69: case 68: case 67: case 66: case 65: case 64: case 63: case 62: case 61: case 60:
        case 59: case 58: case 57: case 56: case 55: case 54: case 53: case 52: case 51: case 50:
            if (HasEquipped(aux, "\xbe\xa6")) {  // 쑥
                if (HasEquipped(aux, "\xbc\xba\xb3\xc9") && !KnowsSkill(aux, 1, g_skillTable.Find("\xb9\xab\xb1\xd8\xba\xb8\xbe\xe7(\xd9\xed\xd0\xbf\xdc\xc1\xe5\xd7)"))) {  // 성냥, 무극보양(無極保養)
                    LearnSkill(aux, "\xb9\xab\xb1\xd8\xba\xb8\xbe\xe7(\xd9\xed\xd0\xbf\xdc\xc1\xe5\xd7)");  // 무극보양(無極保養)
                }
            }
        case 49: case 48: case 47: case 46: case 45:
            if (HasEquipped(aux, "\xc4\xa7\xb1\xb8") && !KnowsSkill(aux, 1, g_skillTable.Find("\xbb\xe7\xc7\xf7_\xbb\xef\xb8\xaa\xc4\xa7\xbc\xfa(\xde\xe1\xfa\xec_\xdf\xb2\xd7\xd2\xf6\xdc\xe2\xfa)"))) {  // 침구, 사혈_삼릉침술(瀉血_三稜針術)
                LearnSkill(aux, "\xbb\xe7\xc7\xf7_\xbb\xef\xb8\xaa\xc4\xa7\xbc\xfa(\xde\xe1\xfa\xec_\xdf\xb2\xd7\xd2\xf6\xdc\xe2\xfa)");  // 사혈_삼릉침술(瀉血_三稜針術)
            }
        case 44: case 43: case 42: case 41: case 40: case 39: case 38: case 37: case 36: case 35:
            if (!KnowsSkill(aux, 1, g_skillTable.Find("\xb8\xb6\xb9\xe6\xbb\xea(\xd8\xaa\xdb\xc1\xdf\xab)"))) {  // 마방산(魔防酸)
                LearnSkill(aux, "\xb8\xb6\xb9\xe6\xbb\xea(\xd8\xaa\xdb\xc1\xdf\xab)");  // 마방산(魔防酸)
                learned->push_back(g_skillTable.Find("\xb8\xb6\xb9\xe6\xbb\xea(\xd8\xaa\xdb\xc1\xdf\xab)"));  // 마방산(魔防酸)
            }
        case 34:
            if (HasEquipped(aux, "\xc4\xa7\xb1\xb8") && !KnowsSkill(aux, 1, g_skillTable.Find("\xbe\xc6\xbd\xc3_\xc7\xb3\xb9\xae\xc7\xf7(\xe4\xb9\xe3\xc0\xf9\xa6\xda\xa6\xfa\xeb)"))) {  // 침구, 아시_풍문혈(阿是風門穴)
                LearnSkill(aux, "\xbe\xc6\xbd\xc3_\xc7\xb3\xb9\xae\xc7\xf7(\xe4\xb9\xe3\xc0\xf9\xa6\xda\xa6\xfa\xeb)");  // 아시_풍문혈(阿是風門穴)
            }
        case 33: case 32: case 31: case 30:
            if (HasEquipped(aux, "\xbe\xa6")) {  // 쑥
                if (HasEquipped(aux, "\xbc\xba\xb3\xc9") && !KnowsSkill(aux, 1, g_skillTable.Find("\xc3\xe6\xbe\xe7(\xf5\xf8\xe5\xd5)"))) {  // 성냥, 충양(沖陽)
                    LearnSkill(aux, "\xc3\xe6\xbe\xe7(\xf5\xf8\xe5\xd5)");  // 충양(沖陽)
                }
            }
        case 29: case 28: case 27: case 26: case 25: case 24: case 23: case 22: case 21:
            if (HasEquipped(aux, "\xc4\xa7\xb1\xb8") && !KnowsSkill(aux, 1, g_skillTable.Find("\xb0\xc5\xb1\xc8_\xbd\xc5\xb9\xae\xc7\xf7(\xcb\xdd\xcf\xf4\xe3\xea\xda\xa6\xfa\xeb)"))) {  // 침구, 거궐_신문혈(巨闕神門穴)
                LearnSkill(aux, "\xb0\xc5\xb1\xc8_\xbd\xc5\xb9\xae\xc7\xf7(\xcb\xdd\xcf\xf4\xe3\xea\xda\xa6\xfa\xeb)");  // 거궐_신문혈(巨闕神門穴)
            }
        case 20:
            if (HasEquipped(aux, "\xbe\xa6")) {  // 쑥
                if (HasEquipped(aux, "\xbc\xba\xb3\xc9") && !KnowsSkill(aux, 1, g_skillTable.Find("\xb9\xe9\xc8\xb8\xb0\xb3\xb8\xed(\xdb\xdd\xfc\xe5\xcb\xd2\xd9\xa5)"))) {  // 성냥, 백회개명(百會開明)
                    LearnSkill(aux, "\xb9\xe9\xc8\xb8\xb0\xb3\xb8\xed(\xdb\xdd\xfc\xe5\xcb\xd2\xd9\xa5)");  // 백회개명(百會開明)
                }
            }
        case 19: case 18: case 17:
            if (!KnowsSkill(aux, 1, g_skillTable.Find("\xb1\xb8\xc0\xaf\xb4\xdc\xb0\xad\xbb\xea(\xce\xfa\xea\xeb\xd3\xa8\xcb\xb7\xdf\xa4)"))) {  // 구유단강산(九幽斷腔散)
                LearnSkill(aux, "\xb1\xb8\xc0\xaf\xb4\xdc\xb0\xad\xbb\xea(\xce\xfa\xea\xeb\xd3\xa8\xcb\xb7\xdf\xa4)");  // 구유단강산(九幽斷腔散)
                learned->push_back(g_skillTable.Find("\xb1\xb8\xc0\xaf\xb4\xdc\xb0\xad\xbb\xea(\xce\xfa\xea\xeb\xd3\xa8\xcb\xb7\xdf\xa4)"));  // 구유단강산(九幽斷腔散)
            }
        case 16: case 15:
            if (HasEquipped(aux, "\xc4\xa7\xb1\xb8") && !KnowsSkill(aux, 1, g_skillTable.Find("\xc7\xd5\xb0\xee\xc7\xf7(\xf9\xea\xcd\xd8\xfa\xeb)"))) {  // 침구, 합곡혈(合曲穴)
                LearnSkill(aux, "\xc7\xd5\xb0\xee\xc7\xf7(\xf9\xea\xcd\xd8\xfa\xeb)");  // 합곡혈(合曲穴)
            }
        case 14: case 13: case 12: case 11: case 10:
            if (HasEquipped(aux, "\xbe\xa6")) {  // 쑥
                if (HasEquipped(aux, "\xbc\xba\xb3\xc9") && !KnowsSkill(aux, 1, g_skillTable.Find("\xbe\xe7\xb8\xaa\xc3\xb5(\xe5\xd5\xd7\xd5\xf4\xbb)"))) {  // 성냥, 양릉천(陽陵泉)
                    LearnSkill(aux, "\xbe\xe7\xb8\xaa\xc3\xb5(\xe5\xd5\xd7\xd5\xf4\xbb)");  // 양릉천(陽陵泉)
                }
            }
        case 9:
            if (!KnowsSkill(aux, 1, g_skillTable.Find("\xc7\xd8\xb5\xb6(\xfa\xb0\xd4\xb8)"))) {  // 해독(解毒)
                LearnSkill(aux, "\xc7\xd8\xb5\xb6(\xfa\xb0\xd4\xb8)");  // 해독(解毒)
                learned->push_back(g_skillTable.Find("\xc7\xd8\xb5\xb6(\xfa\xb0\xd4\xb8)"));  // 해독(解毒)
            }
        case 8:
            if (!KnowsSkill(aux, 1, g_skillTable.Find("\xc3\xbb\xbb\xea\xba\xd0(\xf4\xec\xdf\xa4\xdd\xd1)"))) {  // 청산분(靑散紛)
                LearnSkill(aux, "\xc3\xbb\xbb\xea\xba\xd0(\xf4\xec\xdf\xa4\xdd\xd1)");  // 청산분(靑散紛)
                learned->push_back(g_skillTable.Find("\xc3\xbb\xbb\xea\xba\xd0(\xf4\xec\xdf\xa4\xdd\xd1)"));  // 청산분(靑散紛)
            }
        case 7: case 6: case 5: case 4: case 3: case 2: case 1:
            if (idx == 1 && !KnowsSkill(aux, 1, g_skillTable.Find("\xb9\xe9\xc7\xc3\xb7\xa1\xbc\xc5"))) {  // 백플래셔
                LearnSkill(aux, "\xb9\xe9\xc7\xc3\xb7\xa1\xbc\xc5");  // 백플래셔
            }
            if (!KnowsSkill(aux, 1, g_skillTable.Find("\xc8\xc9\xc4\xa1\xb1\xe2"))) {  // 훔치기
                LearnSkill(aux, "\xc8\xc9\xc4\xa1\xb1\xe2");  // 훔치기
                learned->push_back(g_skillTable.Find("\xc8\xc9\xc4\xa1\xb1\xe2"));  // 훔치기
            }
        }
    } else if (c->m_engName == "carrot") {
        learned->m_isMagic = 0;
        switch (tmp) {
        case 99: case 98: case 97: case 96: case 95: case 94: case 93: case 92: case 91: case 90:
        case 89: case 88: case 87: case 86: case 85: case 84: case 83: case 82: case 81: case 80:
        case 79: case 78: case 77: case 76: case 75: case 74: case 73: case 72: case 71: case 70:
        case 69: case 68: case 67: case 66: case 65: case 64: case 63: case 62: case 61: case 60:
        case 59: case 58: case 57: case 56: case 55: case 54: case 53: case 52: case 51: case 50:
            if (HasEquipped(aux, "\xbe\xa6")) {  // 쑥
                if (HasEquipped(aux, "\xbc\xba\xb3\xc9") && !KnowsSkill(aux, 1, g_skillTable.Find("\xb9\xab\xb1\xd8\xba\xb8\xbe\xe7(\xd9\xed\xd0\xbf\xdc\xc1\xe5\xd7)"))) {  // 성냥, 무극보양(無極保養)
                    LearnSkill(aux, "\xb9\xab\xb1\xd8\xba\xb8\xbe\xe7(\xd9\xed\xd0\xbf\xdc\xc1\xe5\xd7)");  // 무극보양(無極保養)
                }
            }
        case 49: case 48: case 47: case 46: case 45:
            if (HasEquipped(aux, "\xc4\xa7\xb1\xb8") && !KnowsSkill(aux, 1, g_skillTable.Find("\xbb\xe7\xc7\xf7_\xbb\xef\xb8\xaa\xc4\xa7\xbc\xfa(\xde\xe1\xfa\xec_\xdf\xb2\xd7\xd2\xf6\xdc\xe2\xfa)"))) {  // 침구, 사혈_삼릉침술(瀉血_三稜針術)
                LearnSkill(aux, "\xbb\xe7\xc7\xf7_\xbb\xef\xb8\xaa\xc4\xa7\xbc\xfa(\xde\xe1\xfa\xec_\xdf\xb2\xd7\xd2\xf6\xdc\xe2\xfa)");  // 사혈_삼릉침술(瀉血_三稜針術)
            }
        case 44: case 43: case 42: case 41: case 40: case 39: case 38: case 37: case 36: case 35:
            if (HasEquipped(aux, "\xc4\xa7\xb1\xb8") && !KnowsSkill(aux, 1, g_skillTable.Find("\xbe\xc6\xbd\xc3_\xc7\xb3\xb9\xae\xc7\xf7(\xe4\xb9\xe3\xc0\xf9\xa6\xda\xa6\xfa\xeb)"))) {  // 침구, 아시_풍문혈(阿是風門穴)
                LearnSkill(aux, "\xbe\xc6\xbd\xc3_\xc7\xb3\xb9\xae\xc7\xf7(\xe4\xb9\xe3\xc0\xf9\xa6\xda\xa6\xfa\xeb)");  // 아시_풍문혈(阿是風門穴)
            }
        case 34: case 33: case 32: case 31: case 30:
            if (HasEquipped(aux, "\xbe\xa6")) {  // 쑥
                if (HasEquipped(aux, "\xbc\xba\xb3\xc9") && !KnowsSkill(aux, 1, g_skillTable.Find("\xc3\xe6\xbe\xe7(\xf5\xf8\xe5\xd5)"))) {  // 성냥, 충양(沖陽)
                    LearnSkill(aux, "\xc3\xe6\xbe\xe7(\xf5\xf8\xe5\xd5)");  // 충양(沖陽)
                }
            }
        case 29: case 28: case 27: case 26: case 25:
            if (HasEquipped(aux, "\xc4\xa7\xb1\xb8") && !KnowsSkill(aux, 1, g_skillTable.Find("\xb0\xc5\xb1\xc8_\xbd\xc5\xb9\xae\xc7\xf7(\xcb\xdd\xcf\xf4\xe3\xea\xda\xa6\xfa\xeb)"))) {  // 침구, 거궐_신문혈(巨闕神門穴)
                LearnSkill(aux, "\xb0\xc5\xb1\xc8_\xbd\xc5\xb9\xae\xc7\xf7(\xcb\xdd\xcf\xf4\xe3\xea\xda\xa6\xfa\xeb)");  // 거궐_신문혈(巨闕神門穴)
            }
        case 24: case 23:
            if (idx == 1 && !KnowsSkill(aux, 1, g_skillTable.Find("\xbd\xba\xc7\xc3\xb8\xb4_\xbe\xc6\xb8\xd3"))) {  // 스플릿_아머
                LearnSkill(aux, "\xbd\xba\xc7\xc3\xb8\xb4_\xbe\xc6\xb8\xd3");  // 스플릿_아머
            }
        case 22: case 21: case 20:
            if (HasEquipped(aux, "\xbe\xa6")) {  // 쑥
                if (HasEquipped(aux, "\xbc\xba\xb3\xc9") && !KnowsSkill(aux, 1, g_skillTable.Find("\xb9\xe9\xc8\xb8\xb0\xb3\xb8\xed(\xdb\xdd\xfc\xe5\xcb\xd2\xd9\xa5)"))) {  // 성냥, 백회개명(百會開明)
                    LearnSkill(aux, "\xb9\xe9\xc8\xb8\xb0\xb3\xb8\xed(\xdb\xdd\xfc\xe5\xcb\xd2\xd9\xa5)");  // 백회개명(百會開明)
                }
            }
        case 19: case 18: case 17: case 16: case 15:
            if (HasEquipped(aux, "\xc4\xa7\xb1\xb8") && !KnowsSkill(aux, 1, g_skillTable.Find("\xc7\xd5\xb0\xee\xc7\xf7(\xf9\xea\xcd\xd8\xfa\xeb)"))) {  // 침구, 합곡혈(合曲穴)
                LearnSkill(aux, "\xc7\xd5\xb0\xee\xc7\xf7(\xf9\xea\xcd\xd8\xfa\xeb)");  // 합곡혈(合曲穴)
            }
        case 14: case 13: case 12: case 11: case 10:
            if (HasEquipped(aux, "\xbe\xa6")) {  // 쑥
                if (HasEquipped(aux, "\xbc\xba\xb3\xc9") && !KnowsSkill(aux, 1, g_skillTable.Find("\xbe\xe7\xb8\xaa\xc3\xb5(\xe5\xd5\xd7\xd5\xf4\xbb)"))) {  // 성냥, 양릉천(陽陵泉)
                    LearnSkill(aux, "\xbe\xe7\xb8\xaa\xc3\xb5(\xe5\xd5\xd7\xd5\xf4\xbb)");  // 양릉천(陽陵泉)
                }
            }
        case 9: case 8: case 7: case 6: case 5: case 4: case 3: case 2: case 1:
            if (!KnowsSkill(aux, 1, g_skillTable.Find("\xc8\xc9\xc4\xa1\xb1\xe2"))) {  // 훔치기
                LearnSkill(aux, "\xc8\xc9\xc4\xa1\xb1\xe2");  // 훔치기
                learned->push_back(g_skillTable.Find("\xc8\xc9\xc4\xa1\xb1\xe2"));  // 훔치기
            }
            if (idx == 1 && !KnowsSkill(aux, 1, g_skillTable.Find("\xb6\xf3\xc0\xcc\xc2\xa1_\xb9\xae"))) {  // 라이징_문
                LearnSkill(aux, "\xb6\xf3\xc0\xcc\xc2\xa1_\xb9\xae");  // 라이징_문
            }
        }
    } else if (c->m_engName == "celine") {
        learned->m_isMagic = 0;
        switch (tmp) {
        case 99: case 98: case 97: case 96: case 95: case 94: case 93: case 92: case 91: case 90:
        case 89: case 88: case 87: case 86: case 85: case 84: case 83: case 82: case 81: case 80:
        case 79: case 78: case 77: case 76: case 75: case 74: case 73: case 72: case 71: case 70:
        case 69: case 68: case 67: case 66: case 65: case 64: case 63: case 62: case 61: case 60:
        case 59: case 58: case 57: case 56: case 55: case 54: case 53: case 52: case 51: case 50:
        case 49: case 48: case 47: case 46: case 45: case 44: case 43: case 42: case 41: case 40:
        case 39: case 38: case 37: case 36: case 35: case 34: case 33: case 32: case 31: case 30:
        case 29: case 28: case 27: case 26: case 25: case 24: case 23: case 22: case 21:
            if (!KnowsSkill(aux, 1, g_skillTable.Find("\xb8\xae\xb9\xd9\xc0\xcc\xba\xea_\xc1\xb8"))) {  // 리바이브_존
                LearnSkill(aux, "\xb8\xae\xb9\xd9\xc0\xcc\xba\xea_\xc1\xb8");  // 리바이브_존
                learned->push_back(g_skillTable.Find("\xb8\xae\xb9\xd9\xc0\xcc\xba\xea_\xc1\xb8"));  // 리바이브_존
            }
        case 20: case 19: case 18:
            if (!KnowsSkill(aux, 1, g_skillTable.Find("\xc6\xf7\xbd\xc7\xb6\xf3\xc0\xcc\xc2\xa1_\xc1\xb8"))) {  // 포실라이징_존
                LearnSkill(aux, "\xc6\xf7\xbd\xc7\xb6\xf3\xc0\xcc\xc2\xa1_\xc1\xb8");  // 포실라이징_존
                learned->push_back(g_skillTable.Find("\xc6\xf7\xbd\xc7\xb6\xf3\xc0\xcc\xc2\xa1_\xc1\xb8"));  // 포실라이징_존
            }
        case 17: case 16: case 15:
            if (!KnowsSkill(aux, 1, g_skillTable.Find("\xc4\xc1\xc7\xbb\xc2\xa1_\xc1\xb8"))) {  // 컨퓨징_존
                LearnSkill(aux, "\xc4\xc1\xc7\xbb\xc2\xa1_\xc1\xb8");  // 컨퓨징_존
                learned->push_back(g_skillTable.Find("\xc4\xc1\xc7\xbb\xc2\xa1_\xc1\xb8"));  // 컨퓨징_존
            }
        }
    } else if (c->m_engName == "kreutzer") {
        learned->m_isMagic = 0;
        switch (tmp) {
        case 99: case 98: case 97: case 96: case 95: case 94: case 93: case 92: case 91: case 90:
        case 89: case 88: case 87: case 86: case 85: case 84: case 83: case 82: case 81: case 80:
        case 79: case 78: case 77: case 76: case 75: case 74: case 73: case 72: case 71: case 70:
        case 69: case 68: case 67: case 66: case 65: case 64: case 63: case 62: case 61: case 60:
        case 59: case 58: case 57: case 56: case 55: case 54: case 53: case 52: case 51: case 50:
            if (idx == 3 && !KnowsSkill(aux, 1, g_skillTable.Find("\xbd\xc5\xb6\xf4\xba\xc0(\xe3\xea\xd5\xa5\xdc\xee)"))) {  // 신락봉(神樂縫)
                LearnSkill(aux, "\xbd\xc5\xb6\xf4\xba\xc0(\xe3\xea\xd5\xa5\xdc\xee)");  // 신락봉(神樂縫)
            }
        case 49: case 48: case 47: case 46: case 45: case 44: case 43: case 42: case 41: case 40:
        case 39: case 38: case 37: case 36: case 35: case 34: case 33: case 32: case 31: case 30:
        case 29: case 28: case 27: case 26: case 25: case 24: case 23: case 22: case 21: case 20:
        case 19: case 18: case 17: case 16: case 15: case 14: case 13: case 12: case 11: case 10:
        case 9: case 8: case 7: case 6: case 5: case 4: case 3: case 2: case 1:
            if (idx == 3 && !KnowsSkill(aux, 1, g_skillTable.Find("\xbf\xac\xc8\xad\xbc\xb3(\xe6\xe6\xfc\xa4\xe0\xe4)"))) {  // 연화설(連華雪)
                LearnSkill(aux, "\xbf\xac\xc8\xad\xbc\xb3(\xe6\xe6\xfc\xa4\xe0\xe4)");  // 연화설(連華雪)
            }
        }
    }
}

// Rebuild the five final stats and max MP from the base
// stats, the equipment, the named items and the battle percentages
// The MP clamp sits before the
// named items (bug).
void CCharRecord::UpdateStats()
{
    int* stat[6];
    int  i;
    int  j;
    int  num[8];

    stat[0] = &m_attack;
    stat[1] = &m_defense;
    stat[2] = &m_speed;
    stat[3] = &m_magicPower;
    stat[4] = &m_critical;
    stat[5] = &m_maxMp;

    m_attack = m_str + m_battleMod0;
    m_defense = m_vit + m_battleMod1;
    m_magicPower = m_int + m_battleMod2;
    m_speed = m_agi + m_battleMod3;
    m_critical = m_base5 + m_battleMod4;
    m_maxMp = 0;

    for (i = 0; i < 6; i++) {
        num[0] = g_itemTable.m_items[m_equip7F0]->Param(i);
        num[1] = g_itemTable.m_items[m_weapon]->Param(i);
        num[2] = g_itemTable.m_items[m_body]->Param(i);
        num[3] = g_itemTable.m_items[m_equip7F4]->Param(i);
        num[4] = g_itemTable.m_items[m_neck]->Param(i);
        num[5] = g_itemTable.m_items[m_shield]->Param(i);
        num[6] = g_itemTable.m_items[m_accessory1]->Param(i);
        num[7] = g_itemTable.m_items[m_accessory2]->Param(i);
        for (j = 0; j < 8; j++) {
            if (j == 5 && g_itemTable.IsWeaponKind(m_weapon))
                continue;
            if (j == 7 && g_itemTable.IsAcc2Kind(m_accessory2))
                continue;
            if (i == 2) {
                if (j == 3)
                    *stat[i] += num[j];
                else
                    *stat[i] -= num[j];
            } else {
                *stat[i] += num[j];
            }
        }
    }

    if (m_speed < 0)
        m_speed = 0;

    if (g_itemTable.GetItem(GetWeapon())->m_key == "\xbe\xde\xb0\xc5\xb9\xd9\xb5\xa8") {  // 앵거바델
        int done = g_session.m_vars["\xc1\xa6" "1" "\xc0\xe5\xb3\xa1"];  // 제1장끝
        if (done)
            m_attack += g_itemTable.GetItem(GetWeapon())->Get(0) * 2;
    }
    if (g_itemTable.GetItem(GetBody())->m_key == "\xbe\xc6\xb4\xe4\xc5\xcd\xba\xed\xbe\xc6\xb8\xd3") {  // 아답터블아머
        m_defense += g_session.m_vars["__\xbe\xc6\xb4\xe4\xc5\xcd\xba\xed\xbe\xc6\xb8\xd3" "DEF"] / 10;
        m_maxMp += g_session.m_vars["__\xbe\xc6\xb4\xe4\xc5\xcd\xba\xed\xbe\xc6\xb8\xd3" "BAR"] / 10;
    } else if (g_itemTable.GetItem(GetBody())->m_key == "\xc6\xf7\xc3\xf3\xb8\xde\xc0\xcf") {  // 포츈메일
        m_defense -= g_itemTable.GetItem(GetBody())->Get(1);
        m_maxMp -= g_itemTable.GetItem(GetBody())->Get(6);
        m_defense += g_session.m_money / 2500;
        m_maxMp += g_session.m_money / 5000;
    }
    if (g_itemTable.GetItem(GetAccessory1())->m_key == "\xb4\xeb\xbd\xac\xb8\xb5")  // 대쉬링
        m_speed = m_speed * 110 / 100;
    if (g_itemTable.GetItem(GetAccessory2())->m_key == "\xb4\xeb\xbd\xac\xb8\xb5")  // 대쉬링
        m_speed = m_speed * 110 / 100;

    // BUG-SESSION-002: clamp current MP after the named-item max-MP adjustments (e.g. 포츈메일).
    if (m_mp > m_maxMp)
        m_mp = m_maxMp;

    m_attack += m_itemBonus0;
    m_defense += m_itemBonus1;
    m_magicPower += m_itemBonus2;
    m_speed += m_itemBonus3;
    m_critical += m_itemBonus4;
    m_attack *= m_battlePct0;
    m_defense *= m_battlePct1;
    m_magicPower *= m_battlePct2;
    m_speed *= m_battlePct3;
    m_critical *= m_battlePct4;
    m_attack /= 100;
    m_defense /= 100;
    m_magicPower /= 100;
    m_speed /= 100;
    m_critical /= 100;

    if (m_attack > 999)
        m_attack = 999;
    if (m_defense > 999)
        m_defense = 999;
    if (m_magicPower > 999)
        m_magicPower = 999;
    if (m_speed > 999)
        m_speed = 999;
    if (m_critical > 999)
        m_critical = 999;
    if (m_attack < 0)
        m_attack = 0;
    if (m_defense < 0)
        m_defense = 0;
    if (m_magicPower < 0)
        m_magicPower = 0;
    if (m_speed < 0)
        m_speed = 0;
    if (m_critical < 0)
        m_critical = 0;
}

// Its dynamic initializer runs the constructor and
// registers the destructor with atexit.
CSession g_session;

CSession::CSession()
{
}

float CSession::ScaleSpeed(float base, int index, int isPlayer)
{
    int gap;
    if (isPlayer) {
        gap = m_chars[m_party[index]].GetSpeedGap();
    } else {
        gap = m_enemies[index].GetSpeedGap();
    }
    return (gap / 100.0f + 1.0f) * base;
}

// The error text names it CSession::GetPartyId.
int CSession::GetPartySlot(int charId)
{
    for (int i = 0; i < m_partySize; i++) {
        if (m_party[i] == charId) {
            return i;
        }
    }
    ShowError("CSession::GetPartyId(int playerId)- Invalid playerId");
    return -1;
}

int CSession::IsCharacter(std::string name)
{
    for (int i = 0; i < 32; i++) {
        if (m_chars[i].m_engName == name) {
            return 1;
        }
    }
    return 0;
}

// The error text names it CSession::GetPlayerId.
int CSession::FindCharacter(std::string name)
{
    for (int i = 0; i < 32; i++) {
        if (m_chars[i].m_engName == name) {
            return i;
        }
    }
    ShowError("Invalid player engName In int\t\tCSession :: GetPlayerId(string name)");
    ShowError(name.c_str());
    return -1;
}

int CSession::IsPartyMemberUp(std::string name)
{
    for (int i = 0; i < m_partySize; i++) {
        if (m_chars[m_party[i]].m_engName == name) {
            if (m_chars[m_party[i]].m_battleObj != 0) {
                if (m_chars[m_party[i]].m_battleObj->m_state != BATTLE_STATE_DOWN) {
                    return 1;
                }
            } else {
                return 1;
            }
        }
    }
    return 0;
}

int CSession::CheckScarab(int n)
{
    int idx;
    int count = 0;
    for (idx = 0; idx < m_partySize; idx++) {
        if (m_chars[m_party[idx]].m_battleObj != 0
            && m_chars[m_party[idx]].m_battleObj->m_state == BATTLE_STATE_DOWN) {
            if (g_itemTable.GetItem(m_chars[m_party[idx]].GetAccessory1())->m_key == "\xbd\xba\xc4\xab\xb6\xf3\xba\xa3"     // 스카라베
                || g_itemTable.GetItem(m_chars[m_party[idx]].GetAccessory2())->m_key == "\xbd\xba\xc4\xab\xb6\xf3\xba\xa3") {
                count++;
            }
        }
    }
    if (n + count >= 4) {
        return 0;
    }
    return 1;
}

int CSession::IsEnemyStanding()
{
    for (int i = 0; i < 6; i++) {
        if (m_enemies[i].m_battleObj != 0
            && m_enemies[i].m_battleObj->m_state != ENEMY_DYING
            && m_enemies[i].m_battleObj->m_state != ENEMY_GONE
            && m_enemies[i].m_hp > 0) {
            return 1;
        }
    }
    return 0;
}

void CSession::GetSpLabels(std::string name, std::string& a, std::string& b,
                           std::string& c)
{
    if (name == "sizz" || name == "sizz2") {
        a = "Fire";
        b = "Wind";
        c = "Earth";
    } else if (name == "ai") {
        a = "Fire";
        b = "Water";
        c = "Earth";
    } else {
        a = "I.S.P";
        b = "E.S.P";
        c = "P.S.P";
    }
}

// It reads the snapshot through the global, not `this`.
void CSession::GoToSnapshot()
{
    g_timeAttackOn = 0;
    g_timeAttackStart = 0;
    g_timeAttackEnd = 0;
    g_partyX = g_session.m_snapshotPos.x;
    g_partyZ = g_session.m_snapshotPos.z;
    g_partyY = -1.0f;
    g_nextCameraAngle = (float)g_session.m_snapshotYaw;
    g_sceneManager.ChangeScene(g_session.m_snapshotMap);
}

int CSession::GetClock()
{
    // BUG-SAVE-010: the play-time clock treats every month as 31 days.
    return (int)std::time(nullptr);
}

// Set the default keys for the current control scheme.
void CSession::SetDefaultKeys()
{
    switch (m_keyScheme) {
    case 1:
        ((CKeyPad*)g_keyPad)->Bind(0, VK_UP);
        ((CKeyPad*)g_keyPad)->Bind(3, VK_DOWN);
        ((CKeyPad*)g_keyPad)->Bind(1, VK_LEFT);
        ((CKeyPad*)g_keyPad)->Bind(2, VK_RIGHT);
        ((CKeyPad*)g_keyPad)->Bind(4, VK_CONTROL);
        ((CKeyPad*)g_keyPad)->Bind(5, VK_MENU);
        ((CKeyPad*)g_keyPad)->Bind(6, 'Q');
        ((CKeyPad*)g_keyPad)->Bind(7, 'W');
        ((CKeyPad*)g_keyPad)->Bind(8, 'A');
        ((CKeyPad*)g_keyPad)->Bind(9, 'Z');
        break;
    case 2:
        ((CKeyPad*)g_keyPad)->Bind(0, VK_UP);
        ((CKeyPad*)g_keyPad)->Bind(3, VK_DOWN);
        ((CKeyPad*)g_keyPad)->Bind(1, VK_LEFT);
        ((CKeyPad*)g_keyPad)->Bind(2, VK_RIGHT);
        ((CKeyPad*)g_keyPad)->Bind(4, 'Z');
        ((CKeyPad*)g_keyPad)->Bind(5, 'X');
        ((CKeyPad*)g_keyPad)->Bind(6, 'Q');
        ((CKeyPad*)g_keyPad)->Bind(7, 'W');
        ((CKeyPad*)g_keyPad)->Bind(8, 'A');
        ((CKeyPad*)g_keyPad)->Bind(9, 'S');
        break;
    case 3:
        ((CKeyPad*)g_keyPad)->Bind(0, VK_UP);
        ((CKeyPad*)g_keyPad)->Bind(3, VK_DOWN);
        ((CKeyPad*)g_keyPad)->Bind(1, VK_LEFT);
        ((CKeyPad*)g_keyPad)->Bind(2, VK_RIGHT);
        ((CKeyPad*)g_keyPad)->Bind(4, VK_CONTROL);
        ((CKeyPad*)g_keyPad)->Bind(5, VK_MENU);
        ((CKeyPad*)g_keyPad)->Bind(6, VK_LEFT);
        ((CKeyPad*)g_keyPad)->Bind(7, VK_RIGHT);
        ((CKeyPad*)g_keyPad)->Bind(8, VK_UP);
        ((CKeyPad*)g_keyPad)->Bind(9, VK_DOWN);
        break;
    case 4:
        ((CKeyPad*)g_keyPad)->Bind(0, VK_UP);
        ((CKeyPad*)g_keyPad)->Bind(3, VK_DOWN);
        ((CKeyPad*)g_keyPad)->Bind(1, VK_LEFT);
        ((CKeyPad*)g_keyPad)->Bind(2, VK_RIGHT);
        ((CKeyPad*)g_keyPad)->Bind(4, VK_CONTROL);
        ((CKeyPad*)g_keyPad)->Bind(5, VK_RETURN);
        ((CKeyPad*)g_keyPad)->Bind(6, VK_DELETE);
        ((CKeyPad*)g_keyPad)->Bind(7, VK_NEXT);
        ((CKeyPad*)g_keyPad)->Bind(8, VK_HOME);
        ((CKeyPad*)g_keyPad)->Bind(9, VK_END);
        break;
    case 5:
        ((CKeyPad*)g_keyPad)->Bind(0, VK_UP);
        ((CKeyPad*)g_keyPad)->Bind(3, VK_DOWN);
        ((CKeyPad*)g_keyPad)->Bind(1, VK_LEFT);
        ((CKeyPad*)g_keyPad)->Bind(2, VK_RIGHT);
        ((CKeyPad*)g_keyPad)->Bind(4, VK_CONTROL);
        ((CKeyPad*)g_keyPad)->Bind(5, VK_MENU);
        ((CKeyPad*)g_keyPad)->Bind(6, VK_INSERT);
        ((CKeyPad*)g_keyPad)->Bind(7, VK_HOME);
        ((CKeyPad*)g_keyPad)->Bind(8, VK_END);
        ((CKeyPad*)g_keyPad)->Bind(9, VK_DELETE);
        break;
    case 6:
        ((CKeyPad*)g_keyPad)->Bind(0, VK_UP);
        ((CKeyPad*)g_keyPad)->Bind(3, VK_DOWN);
        ((CKeyPad*)g_keyPad)->Bind(1, VK_LEFT);
        ((CKeyPad*)g_keyPad)->Bind(2, VK_RIGHT);
        ((CKeyPad*)g_keyPad)->Bind(4, VK_DELETE);
        ((CKeyPad*)g_keyPad)->Bind(5, VK_NEXT);
        ((CKeyPad*)g_keyPad)->Bind(6, VK_INSERT);
        ((CKeyPad*)g_keyPad)->Bind(7, VK_PRIOR);
        ((CKeyPad*)g_keyPad)->Bind(8, VK_HOME);
        ((CKeyPad*)g_keyPad)->Bind(9, VK_END);
        break;
    }
    noah::bindings::captureKeyboardDefaults();
    noah::bindings::applyKeyboard();
}

// Start a new game.
void CSession::NewGame()
{
    if (g_useSound) {
        {
            CMixer mixer(0x1005);
            m_cdVolume = mixer.GetValue(4);
        }
        {
            CMixer mixer(0x1008);
            m_volume = mixer.GetValue(4);
        }
    } else {
        m_cdVolume = 0;
        m_volume = 0;
    }
    m_keyScheme = 1;
    m_skin = 1;
    m_font = 1;
    m_frameSkip = 0;
    *(int*)&m_pad141D4[4] = 0;
    *(int*)&m_pad141D4[0] = 0;
    m_lastSaveSlot = -1;
    m_money = 0;
    m_playTime = 0;
    m_playBase = GetClock();

    int idx;
    for (idx = 0; idx < 32; idx++)
        m_equipSkill[idx].Reset();
    for (int heal = 0; heal < 32; heal++) {
        for (int j = 0; j < 200; j++) {
            m_chars[heal].m_learned[j] = 0;
            m_chars[heal].m_abilityList[j] = 0;
        }
    }
    m_bench[0] = 1;
    m_bench[1] = 6;
    m_bench[2] = 7;
    m_benchSize = 1;
    m_partySize = 1;
    m_battleVars.erase(m_battleVars.begin(), m_battleVars.end());
    m_eventFlags.erase(m_eventFlags.begin(), m_eventFlags.end());
    m_vars.erase(m_vars.begin(), m_vars.end());
    // BUG-SAVE-016: the two 256-entry diary tables are cleared 1024 entries deep.
    for (int aux = 0; aux < 0x400; aux++) {
        m_itemDiary[aux] = 0;
        m_monsterDiary[aux] = 0;
        m_scrapDiary[aux] = 0;
    }
    for (int aux2 = 0; aux2 < 0x100; aux2++) {
        m_diary1247C[aux2] = 0;
        m_diary1287C[aux2] = 0;
    }
    // BUG-SAVE-013: a new game does not clear the storage or the script stash.
    std::fill(std::begin(m_storage), std::end(m_storage), 0);
    std::fill(std::begin(m_stash), std::end(m_stash), 0);
    m_stashMoney = 0;

    CTextRes* foe = dynamic_cast<CTextRes*>(GetResMgr()->Get("_LvlFactorData.scr"));
    if (foe) {
        int n = 0;
        for (int line = 0; line < foe->m_lines.size(); line++) {
            CTokenizer tok;
            tok.Split(foe->GetLine(line));
            tok.ToLower();
            if (tok.size()) {
                if (tok[0] == "#begin") {
                } else if (tok[0] == "#end") {
                } else {
                    m_levelFactor[n] = tok.GetInt(0);
                    n++;
                    if (n >= 25)
                        break;
                }
            }
        }
    }

    int one;
    for (one = 0; one < g_itemTable.m_count; one++) {
        SetItemCount(one, 0);
        m_splashWeapons[one] = 0;
    }

    CTextRes* calc = dynamic_cast<CTextRes*>(GetResMgr()->Get("_LvlCalcData.scr"));
    if (calc) {
        int mode = 0;
        int k = 0;
        for (int line = 0; line < calc->m_lines.size(); line++) {
            CTokenizer tok;
            tok.Split(calc->GetLine(line));
            tok.ToLower();
            if (tok.size()) {
                if (tok[0] == "#nextlevel") {
                    mode = 0;
                    k = 0;
                } else if (tok[0] == "#hpmax") {
                    mode = 1;
                    k = 0;
                } else if (mode == 0) {
                    if (k >= 98)
                        ShowError("Error while Loading _LvlCalcData.scr");
                    m_expTable[k] = atoi(tok[0].c_str());
                    k++;
                    if (k == 98)
                        m_expTable[k] = atoi(tok[0].c_str());
                } else if (mode == 1) {
                    if (k >= 99)
                        ShowError("Error while Loading _LvlCalcData.scr");
                    m_maxHpTable[k] = atoi(tok[0].c_str());
                    k++;
                }
            }
        }
    }

    int tmp = 0;
    CTextRes* src = dynamic_cast<CTextRes*>(GetResMgr()->Get("_playerData.scr"));
    if (src) {
        int cur = 0;
        for (int line = 0; line < src->m_lines.size(); line++) {
            CTokenizer tok;
            tok.Split(src->GetLine(line));
            tok.ToLower();
            if (tok.size()) {
                if (tok[0] == "#player") {
                    m_party[0] = cur;
                    m_chars[cur].m_charId = cur;
                    m_chars[cur].m_tactic = 0;
                    m_chars[cur].m_customTactic = 0;
                    m_chars[cur].m_baseStat0 = 0;
                    m_chars[cur].m_baseStat1 = 0;
                    m_chars[cur].m_baseStat2 = 0;
                    m_chars[cur].m_baseStat3 = 0;
                    m_chars[cur].m_baseStat4 = 0;
                    m_chars[cur].m_itemBonus0 = 0;
                    m_chars[cur].m_itemBonus1 = 0;
                    m_chars[cur].m_itemBonus2 = 0;
                    m_chars[cur].m_itemBonus3 = 0;
                    m_chars[cur].m_itemBonus4 = 0;
                    m_chars[cur].m_battlePct0 = 100;
                    m_chars[cur].m_battlePct1 = 100;
                    m_chars[cur].m_battlePct2 = 100;
                    m_chars[cur].m_battlePct3 = 100;
                    m_chars[cur].m_battlePct4 = 100;
                    m_chars[cur].m_battleMod0 = 0;
                    m_chars[cur].m_battleMod1 = 0;
                    m_chars[cur].m_battleMod2 = 0;
                    m_chars[cur].m_battleMod3 = 0;
                    m_chars[cur].m_battleMod4 = 0;
                    m_chars[cur].m_counterIdle = 1;
                    tmp++;
                } else if (tok[0] == "#endplayer") {
                    cur++;
                } else if (tok[0] == "#engname") {
                    m_chars[cur].m_engName = tok[1].c_str();
                } else if (tok[0] == "#ismagicman") {
                    m_chars[cur].m_usesMagic = atoi(tok[1].c_str());
                } else if (tok[0] == "#magic") {
                    for (int j = 1; j < tok.size(); j++)
                        // BUG-SESSION-003: _playerData.scr magic and skills all go to character 0.
                        AddMagic(cur, tok[j].c_str());
                } else if (tok[0] == "#skill") {
                    for (int j = 1; j < tok.size(); j++)
                        // BUG-SESSION-003: _playerData.scr magic and skills all go to character 0.
                        LearnSkill(cur, tok[j].c_str());
                } else if (tok[0] == "#name") {
                    m_chars[cur].m_name = tok[1].c_str();
                } else if (tok[0] == "#sprname") {
                    m_chars[cur].m_sprName = tok[1].c_str();
                } else if (tok[0] == "#actname") {
                    m_chars[cur].m_actName = tok[1].c_str();
                } else if (tok[0] == "#battlesprname") {
                    m_chars[cur].m_battleSprName = tok[1].c_str();
                } else if (tok[0] == "#battleactname") {
                    m_chars[cur].m_battleActName = tok[1].c_str();
                } else if (tok[0] == "#stateid") {
                    m_chars[cur].m_status = atoi(tok[1].c_str());
                } else if (tok[0] == "#capacity") {
                    m_chars[cur].m_024 = atoi(tok[1].c_str());
                    m_chars[cur].m_028 = m_chars[cur].m_024;
                } else if (tok[0] == "#exp") {
                    m_chars[cur].m_exp = atoi(tok[1].c_str());
                } else if (tok[0] == "#hp") {
                    m_chars[cur].m_hp = atoi(tok[1].c_str());
                } else if (tok[0] == "#shp") {
                    m_chars[cur].m_mp = atoi(tok[1].c_str());
                } else if (tok[0] == "#lvl") {
                    m_chars[cur].m_level = atoi(tok[1].c_str());
                } else if (tok[0] == "#maxhp") {
                    m_chars[cur].m_maxHp = atoi(tok[1].c_str());
                } else if (tok[0] == "#maxshp") {
                    m_chars[cur].m_maxMp = atoi(tok[1].c_str());
                } else if (tok[0] == "#maxmp1") {
                    m_chars[cur].m_maxSp1 = atoi(tok[1].c_str());
                } else if (tok[0] == "#maxmp2") {
                    m_chars[cur].m_maxSp2 = atoi(tok[1].c_str());
                } else if (tok[0] == "#maxmp3") {
                    m_chars[cur].m_maxSp3 = atoi(tok[1].c_str());
                } else if (tok[0] == "#mp1") {
                    m_chars[cur].m_sp1 = atoi(tok[1].c_str());
                } else if (tok[0] == "#mp2") {
                    m_chars[cur].m_sp2 = atoi(tok[1].c_str());
                } else if (tok[0] == "#mp3") {
                    m_chars[cur].m_sp3 = atoi(tok[1].c_str());
                } else if (tok[0] == "#cp") {
                    m_chars[cur].m_gauge = atoi(tok[1].c_str());
                } else if (tok[0] == "#weapon") {
                    m_chars[cur].m_weapon = FindItem(tok[1].c_str());
                } else if (tok[0] == "#armor") {
                    m_chars[cur].m_body = FindItem(tok[1].c_str());
                } else if (tok[0] == "#shield") {
                    m_chars[cur].m_shield = FindItem(tok[1].c_str());
                } else if (tok[0] == "#shoes") {
                    m_chars[cur].m_equip7F4 = FindItem(tok[1].c_str());
                } else if (tok[0] == "#helmet") {
                    m_chars[cur].m_equip7F0 = FindItem(tok[1].c_str());
                } else if (tok[0] == "#acc1") {
                    m_chars[cur].m_neck = FindItem(tok[1].c_str());
                } else if (tok[0] == "#acc2") {
                    m_chars[cur].m_accessory1 = FindItem(tok[1].c_str());
                } else if (tok[0] == "#acc3") {
                    m_chars[cur].m_accessory2 = FindItem(tok[1].c_str());
                } else if (tok[0] == "#strength") {
                    m_chars[cur].m_statStart0 = atoi(tok[1].c_str());
                    m_chars[cur].m_growFrom0 = atoi(tok[2].c_str());
                    m_chars[cur].m_growEvery0 = atoi(tok[3].c_str());
                    m_chars[cur].m_growBy0 = atof(tok[4].c_str());
                    m_chars[cur].m_stat99_0 = atof(tok[5].c_str());
                } else if (tok[0] == "#vitality") {
                    m_chars[cur].m_statStart1 = atoi(tok[1].c_str());
                    m_chars[cur].m_growFrom1 = atoi(tok[2].c_str());
                    m_chars[cur].m_growEvery1 = atoi(tok[3].c_str());
                    m_chars[cur].m_growBy1 = atof(tok[4].c_str());
                    m_chars[cur].m_stat99_1 = atof(tok[5].c_str());
                } else if (tok[0] == "#intelligence") {
                    m_chars[cur].m_statStart2 = atoi(tok[1].c_str());
                    m_chars[cur].m_growFrom2 = atoi(tok[2].c_str());
                    m_chars[cur].m_growEvery2 = atoi(tok[3].c_str());
                    m_chars[cur].m_growBy2 = atof(tok[4].c_str());
                    m_chars[cur].m_stat99_2 = atof(tok[5].c_str());
                } else if (tok[0] == "#agility") {
                    m_chars[cur].m_statStart3 = atoi(tok[1].c_str());
                    m_chars[cur].m_growFrom3 = atoi(tok[2].c_str());
                    m_chars[cur].m_growEvery3 = atoi(tok[3].c_str());
                    m_chars[cur].m_growBy3 = atof(tok[4].c_str());
                    m_chars[cur].m_stat99_3 = atof(tok[5].c_str());
                } else if (tok[0] == "#luck") {
                    m_chars[cur].m_statStart4 = atoi(tok[1].c_str());
                    m_chars[cur].m_growFrom4 = atoi(tok[2].c_str());
                    m_chars[cur].m_growEvery4 = atoi(tok[3].c_str());
                    m_chars[cur].m_growBy4 = atof(tok[4].c_str());
                    m_chars[cur].m_stat99_4 = atof(tok[5].c_str());
                } else {
                    ShowError("Syntex Error in _playerData.scr");
                }
            }
        }
    }

    CTextRes* ret = dynamic_cast<CTextRes*>(GetResMgr()->Get("sysex.scr"));
    if (ret) {
        CTokenizer tok;
        for (int line = 0; line < ret->m_lines.size(); line++) {
            tok.Split(ret->GetLine(line));
#if !defined(ARC_FAMILY_2001)
            // The 2001 family calls ToLower only
            // in the level, player, skill/magic, tactics and splash-weapon loops,
            // not after the sysex.scr Split.
            tok.ToLower();
#endif
            if (tok.size()) {
                if (tok[0] == "setparty") {
                    m_partySize = tok.size() - 1;
                    if (m_partySize > 6)
                        m_partySize = 6;
                    for (int j = 0; j < m_partySize; j++) {
                        m_party[j] = FindCharacter(tok[j + 1]);
                        RefreshPartyMember(j);
                    }
                } else if (tok[0] == "setgold") {
                    m_money = atoi(tok[1].c_str());
                } else if (tok[0] == "setvar") {
                    m_vars[tok[1]] = atoi(tok[2].c_str());
                } else if (tok[0] == "setitem") {
                    SetItemCount(FindItem(tok[1].c_str()), atoi(tok[2].c_str()));
                }
            }
        }
    }

    CTextRes* res = dynamic_cast<CTextRes*>(GetResMgr()->Get("_playerSkillMagic.scr"));
    if (res) {
        int ch = 0;
        int cnt = 0;
        for (int line = 0; line < res->m_lines.size(); line++) {
            CTokenizer tok;
            tok.Split(res->GetLine(line));
            tok.ToLower();
            if (tok.size()) {
                if (tok[0][0] == '#' && tok[0] != "#end") {
                    ch = FindCharacter(tok[0].c_str() + 1);
                    cnt = 0;
                } else if (tok[0] == "#end") {
                    break;
                } else {
                    int id;
                    if (m_chars[ch].m_usesMagic)
                        id = g_magicTable.Find(tok[0].c_str());
                    else
                        id = g_skillTable.Find(tok[0].c_str());
                    m_chars[ch].m_abilityList[cnt] = id;
                    cnt++;
                }
            }
        }
    }

    CTextRes* lo = dynamic_cast<CTextRes*>(GetResMgr()->Get("_tactics.scr"));
    if (lo) {
        for (int line = 0; line < lo->m_lines.size(); line++) {
            CTokenizer tok;
            tok.Split(lo->GetLine(line));
            tok.ToLower();
            if (tok.size()) {
                if (tok[0] == "#tactics1") {
                    m_tacticPreset[0] = (atoi(tok[1].c_str()) << 24)
                                      + (atoi(tok[2].c_str()) << 16)
                                      + (atoi(tok[3].c_str()) << 8)
                                      + atoi(tok[4].c_str());
                } else if (tok[0] == "#tactics2") {
                    m_tacticPreset[1] = (atoi(tok[1].c_str()) << 24)
                                      + (atoi(tok[2].c_str()) << 16)
                                      + (atoi(tok[3].c_str()) << 8)
                                      + atoi(tok[4].c_str());
                } else if (tok[0] == "#tactics3") {
                    m_tacticPreset[2] = (atoi(tok[1].c_str()) << 24)
                                      + (atoi(tok[2].c_str()) << 16)
                                      + (atoi(tok[3].c_str()) << 8)
                                      + atoi(tok[4].c_str());
                } else if (tok[0] == "#tactics4") {
                    m_tacticPreset[3] = (atoi(tok[1].c_str()) << 24)
                                      + (atoi(tok[2].c_str()) << 16)
                                      + (atoi(tok[3].c_str()) << 8)
                                      + atoi(tok[4].c_str());
                } else {
                    // "what is this"
                    ShowError("\xb9\xb9\xbe\xdf \xc0\xcc\xb0\xc7");
                }
            }
        }
    }

    CTextRes* num = dynamic_cast<CTextRes*>(GetResMgr()->Get("_splashweapon.scr"));
    if (num) {
        int n = 0;
        for (int line = 0; line < num->m_lines.size(); line++) {
            CTokenizer tok;
            tok.Split(num->GetLine(line));
            tok.ToLower();
            if (tok.size()) {
                if (tok[0] == "#end")
                    break;
                if (tok[0] == "#splashweapon") {
                    // the header line
                } else {
                    m_splashWeapons[n] = FindItem(tok[0]);
                    n++;
                }
            }
        }
    }

    // The Limited Edition switch: "premium package".
    if (g_setupWizard == 100)
        m_vars["\xc7\xc1\xb8\xae\xb9\xcc\xbe\xf6\xc6\xd0\xc5\xb0\xc1\xf6"] = 1;
}

// Read a .sav file.
// The whole file is decompressed into one buffer, split into the blocks
// of its version, and the blocks are then copied into the session.
// The six saved fog dwords were contiguous after g_fogMode in the original
// exe; here they are not, so copy each field instead of one 0x18-byte block.
static int s_fogA8 = 1;

static void LoadFogBlock(const int* fog)
{
    memcpy(&g_fogEnabled, &fog[0], 4);
    memcpy(&g_fogMode, &fog[1], 4);
    memcpy(&g_fogColor, &fog[2], 4);
    memcpy(&s_fogA8, &fog[3], 4);
    memcpy(&g_fogDensity, &fog[4], 4);
    memcpy(&g_fogStart, &fog[5], 4);
    memcpy(&g_fogEnd, &fog[6], 4);
}

static void StoreFogBlock(int* fog)
{
    memcpy(&fog[0], &g_fogEnabled, 4);
    memcpy(&fog[1], &g_fogMode, 4);
    memcpy(&fog[2], &g_fogColor, 4);
    memcpy(&fog[3], &s_fogA8, 4);
    memcpy(&fog[4], &g_fogDensity, 4);
    memcpy(&fog[5], &g_fogStart, 4);
    memcpy(&fog[6], &g_fogEnd, 4);
}

bool CSession::LoadGame(const char* path)
{
    int music[2];
    BYTE* optBlkk;
    BYTE* diaryBlkn;
    BYTE* stashBlk2;
    int fogx[7];
    int pos;
    char mapName5[40];
    char bench[0x21];
    char monsterDiarys[1024];
    char diary1247Cx[256];
    char diary1287Cy[256];
    short* charBlkn;
    int j;
    BYTE* itemBlkn;
    int i;
    char* bufx;
    BYTE storagel[1000];
#if defined(ARC_FAMILY_2001) || defined(ARC_RELEASE_ROTP)
    // The 2001 family and RotP: the variable count is a WORD.
    // The DVD reads the same 2 bytes into an int.
    WORD varCountn;
#else
    int varCountn;
#endif
    int versiont;
    BYTE* varss;
    BYTE* baseBlkm;
    char scrapDiary[1024];
    BYTE* varBlkm;
    CSaveReader in(path);
    BYTE inventory[1000];
    BYTE* tacticBlkn;
    char itemDiary1[1024];
    int varSizez;
    BYTE* mapBlk;
    BYTE* learnedBlkn;
    char party[7];
    char font2[40];
    BYTE* partyBlkn;
    bufx = new char[in.GetSize()];
    in.Read((BYTE*)bufx, in.GetSize());

    pos = 0;
    if (bufx[0] == 'S' && bufx[1] == 'a' && bufx[2] == 'v' && bufx[3] == 'e') {
        versiont = bufx[4];
        pos = 5;
    } else {
        versiont = 0;
    }

    // What is left after the fixed blocks is the variable block. This is
    // the only check of the file (bug).
    varSizez = in.GetSize() - 0x23D4;
    if (versiont > 0) {
        varSizez -= 5;
        varSizez -= 0x100;
    }
    if (versiont > 1) {
        varSizez -= 0x1C;
        varSizez -= 8;
    }
    if (versiont > 2)
        varSizez -= 0x6400;
    if (versiont > 3)
        varSizez -= 0x7D4;
    if (versiont > 4)
        varSizez -= 0x280;
    // BUG-SAVE-006: reject out-of-range save versions and variable blocks too small to hold the count.
    if (versiont < 0 || versiont > 5 || varSizez < 2) {
        delete bufx;
        ShowError("\xbc\xbc\xc0\xcc\xba\xea \xc6\xc4\xc0\xcf \xc0\xcc\xbb\xf3!");
        return false;
    }

    mapBlk = new BYTE[0x3C];
    charBlkn = new short[0x6C0];
    partyBlkn = new BYTE[0x28];
    itemBlkn = new BYTE[2000];
    diaryBlkn = new BYTE[0xE00];
    optBlkk = new BYTE[0x20];
    varBlkm = new BYTE[varSizez];
    tacticBlkn = new BYTE[0x100];
    learnedBlkn = new BYTE[0x6400];
    stashBlk2 = new BYTE[0x7D4];
    baseBlkm = new BYTE[0x280];

    memcpy(mapBlk, bufx + pos, 0x3C);
    pos += 0x3C;
    memcpy(charBlkn, bufx + pos, 0xD80);
    pos += 0xD80;
    memcpy(partyBlkn, bufx + pos, 0x28);
    pos += 0x28;
    memcpy(itemBlkn, bufx + pos, 2000);
    pos += 2000;
    memcpy(diaryBlkn, bufx + pos, 0xE00);
    pos += 0xE00;
    memcpy(optBlkk, bufx + pos, 0x20);
    pos += 0x20;
    memcpy(varBlkm, bufx + pos, varSizez);
    pos += varSizez;
    if (versiont > 0) {
        memcpy(tacticBlkn, bufx + pos, 0x100);
        pos += 0x100;
    }
    if (versiont > 1) {
        memcpy(fogx, bufx + pos, 0x1C);
        pos += 0x1C;
        LoadFogBlock(fogx);
    }
    if (versiont > 1) {
        memcpy(music, bufx + pos, 8);
        pos += 8;
        g_musicGroup = music[0];
        g_musicTrack = music[1];
    }
    if (versiont > 2) {
        memcpy(learnedBlkn, bufx + pos, 0x6400);
        pos += 0x6400;
    }
    if (versiont > 3) {
        memcpy(stashBlk2, bufx + pos, 0x7D4);
        pos += 0x7D4;
    }
    if (versiont > 4)
        memcpy(baseBlkm, bufx + pos, 0x280);
    delete bufx;
    bufx = 0;

    // Map, money, play time, position.
    memcpy(mapName5, mapBlk, 0x28);
    memcpy(&m_money, mapBlk + 0x28, 4);
    memcpy(&m_playTime, mapBlk + 0x2C, 4);
    memcpy(&m_snapshotPos.x, mapBlk + 0x30, 4);
    memcpy(&m_snapshotPos.z, mapBlk + 0x34, 4);
    memcpy(&m_snapshotYaw, mapBlk + 0x38, 4);
    m_snapshotMap = mapName5;

    // Characters: 14 fields, the five base stats and the eight slots.
    for (i = 0; i < 32; i++) {
        int* base[5];
        int* field[14];
        int* equip[8];
        int baseVal1[5];
        int fieldVals[14];
        int equipVal0[8];
        field[0] = &m_chars[i].m_exp;
        field[1] = &m_chars[i].m_level;
        field[2] = &m_chars[i].m_024;
        field[3] = &m_chars[i].m_hp;
        field[4] = &m_chars[i].m_maxHp;
        field[5] = &m_chars[i].m_mp;
        field[6] = &m_chars[i].m_maxMp;
        field[7] = &m_chars[i].m_sp1;
        field[8] = &m_chars[i].m_maxSp1;
        field[9] = &m_chars[i].m_sp2;
        field[10] = &m_chars[i].m_maxSp2;
        field[11] = &m_chars[i].m_sp3;
        field[12] = &m_chars[i].m_maxSp3;
        field[13] = &m_chars[i].m_status;
        base[0] = m_chars[i].Base1Ptr();
        base[1] = m_chars[i].Base2Ptr();
        base[2] = m_chars[i].Base3Ptr();
        base[3] = m_chars[i].Base4Ptr();
        base[4] = m_chars[i].Base5Ptr();
        equip[0] = m_chars[i].WeaponSlot();
        equip[1] = m_chars[i].BodySlot();
        equip[2] = m_chars[i].ShieldSlot();
        equip[3] = m_chars[i].HeadSlot();
        equip[4] = m_chars[i].FeetSlot();
        equip[5] = m_chars[i].NeckSlot();
        equip[6] = m_chars[i].Accessory1Slot();
        equip[7] = m_chars[i].Accessory2Slot();
        memcpy(fieldVals, charBlkn + i * 0x36, 0x38);
        memcpy(baseVal1, charBlkn + i * 0x36 + 0x1C, 0x14);
        memcpy(equipVal0, charBlkn + i * 0x36 + 0x26, 0x20);
        for (j = 0; j < 14; j++)
            *field[j] = fieldVals[j];
        for (j = 0; j < 5; j++)
            *base[j] = baseVal1[j];
        for (j = 0; j < 8; j++)
            *equip[j] = equipVal0[j];
    }

    // Party and bench, one signed byte per entry.
    memcpy(party, partyBlkn, 7);
    memcpy(bench, partyBlkn + 7, 0x21);
    for (i = 0; i < 6; i++)
        m_party[i] = party[i];
    m_partySize = party[6];
    for (i = 0; i < 32; i++)
        m_bench[i] = bench[i];
    m_benchSize = bench[32];

    // Inventory and storage, one unsigned byte per item id.
    memcpy(inventory, itemBlkn, 1000);
    memcpy(storagel, itemBlkn + 1000, 1000);
    for (i = 0; i < 1000; i++) {
        m_inventory[i] = 0;
        m_storage[i] = 0;
    }
    for (i = 0; i < g_itemTable.m_count; i++) {
        inventory[i] = max(inventory[i], 0);
        inventory[i] = min(inventory[i], 255);
        SetItemCount(i, inventory[i]);
        m_storage[i] = storagel[i];
    }

    // Diary and flag tables, read back sign-extended (bug).
    memcpy(itemDiary1, diaryBlkn, 0x400);
    memcpy(monsterDiarys, diaryBlkn + 0x400, 0x400);
    memcpy(diary1247Cx, diaryBlkn + 0x800, 0x100);
    memcpy(diary1287Cy, diaryBlkn + 0x900, 0x100);
    memcpy(scrapDiary, diaryBlkn + 0xA00, 0x400);
    for (i = 0; i < 0x400; i++) {
        // BUG-SAVE-005: diary and flag bytes load sign-extended.
        m_itemDiary[i] = (unsigned char)itemDiary1[i];
        m_monsterDiary[i] = (unsigned char)monsterDiarys[i];
        m_scrapDiary[i] = (unsigned char)scrapDiary[i];
    }
    for (i = 0; i < 0x100; i++) {
        m_diary1247C[i] = (unsigned char)diary1247Cx[i];
        m_diary1287C[i] = (unsigned char)diary1287Cy[i];
    }

    // Tactics, two dwords per character.
    if (versiont > 0) {
        int tactics[64];
        memcpy(tactics, tacticBlkn, 0x100);
        for (i = 0; i < 32; i++) {
            m_chars[i].m_tactic = tactics[i * 2];
            m_chars[i].m_customTactic = tactics[i * 2 + 1];
        }
    }

    // The option block, then the script variables (bug: only
    // 16 bits of each value were saved).
    memcpy(&m_cdVolume, optBlkk, 0x20);
    SetFrameSkip(m_frameSkip);
    memcpy(&varCountn, varBlkm, 2);
#if defined(ARC_RELEASE_ROTP)
    varss = new BYTE[varCountn * 0x2A];
    memcpy(varss, varBlkm + 2, varCountn * 0x2A);
    m_vars.erase(m_vars.begin(), m_vars.end());
    for (i = 0; i < varCountn; i++) {
#else
    // BUG-SAVE-006: clamp the saved variable count to what actually fits in varBlkm.
    int maxVars = (varSizez - 2) / 0x2A;
    int safeVarCount = (varCountn & 0xFFFF);
    if (safeVarCount > maxVars)
        safeVarCount = maxVars;
    varss = new BYTE[safeVarCount * 0x2A];
    if (safeVarCount > 0)
        memcpy(varss, varBlkm + 2, safeVarCount * 0x2A);
    m_vars.erase(m_vars.begin(), m_vars.end());
    for (i = 0; i < safeVarCount; i++) {
#endif
        m_vars.insert(std::pair<std::string, int>(
            std::string((char*)varss + i * 0x2A),
            *(WORD*)(varss + i * 0x2A + 0x28)));
    }

    if (versiont > 2) {
        for (i = 0; i < 32; i++)
            memcpy(m_chars[i].m_learned, learnedBlkn + i * 0x320, 0x320);
    }

    // The stash, read back sign-extended (bug); the 1000 bytes
    // after the money are never used.
    if (versiont > 3) {
        int stashMoney;
        char stash[1000];
        memcpy(stash, stashBlk2, 1000);
        memcpy(&stashMoney, stashBlk2 + 1000, 4);
        for (i = 0; i < 1000; i++)
            // BUG-SAVE-004: stash counts above 127 load negative.
            m_stash[i] = (unsigned char)stash[i];
        m_stashMoney = stashMoney;
    }

    if (versiont > 4) {
        int baseStats[32][5];
        memcpy(baseStats, baseBlkm, 0x280);
        for (i = 0; i < 32; i++) {
            m_chars[i].m_baseStat0 = baseStats[i][0];
            m_chars[i].m_baseStat1 = baseStats[i][1];
            m_chars[i].m_baseStat2 = baseStats[i][2];
            m_chars[i].m_baseStat3 = baseStats[i][3];
            m_chars[i].m_baseStat4 = baseStats[i][4];
        }
    }

    delete varss;
    varss = 0;
    delete mapBlk;
    delete charBlkn;
    delete partyBlkn;
    delete itemBlkn;
    delete diaryBlkn;
    delete optBlkk;
    delete varBlkm;
    delete tacticBlkn;
    delete learnedBlkn;
    delete stashBlk2;
    delete baseBlkm;
    mapBlk = 0;
    charBlkn = 0;
    partyBlkn = 0;
    itemBlkn = 0;
    diaryBlkn = 0;
    optBlkk = 0;
    varBlkm = 0;
    tacticBlkn = 0;
    learnedBlkn = 0;
    stashBlk2 = 0;
    baseBlkm = 0;

    // Restart the game state.
    m_playBase = GetClock() - m_playTime;
#if defined(ARC_RELEASE_E3)
    // E3 2001: always font 1, as in its
    // UIOptionPane::Notify.
    sprintf(font2, "%sfont\\arcfont1.dat", g_basePath);
#elif defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
    sprintf(font2, "%sfont\\arcfont%d.dat", g_basePath, g_session.m_font);
#elif defined(ARC_RELEASE_CHINA)
    sprintf(font2, "%sfont\\arcchinaSM%d.dat", g_basePath, g_session.m_font);
#else
    if (noah::editionKorean())
        sprintf(font2, "%sfont\\arcfont%d.dat", g_basePath, g_session.m_font);
    else if (noah::editionChina())
        sprintf(font2, "%sfont\\arcchinaSM%d.dat", g_basePath, g_session.m_font);
    else
        sprintf(font2, "%sfont\\arcjapan%d.dat", g_basePath, g_session.m_font);
#endif
    LoadDoubleByteFont(font2);
    SetDefaultKeys();
    for (i = 0; i < m_partySize; i++)
        RefreshPartyMember(i);
    for (i = 0; i < m_partySize; i++) {
        int status = m_chars[m_party[i]].m_status;
        for (int bit = 0; bit < 8; bit++) {
            int on = (status & (1 << bit)) != 0;
            SetStatus(&m_chars[m_party[i]], status & (1 << bit), on);
        }
    }
    return true;
}

// Write a version-5 .sav file, the mirror of LoadGame
// Every block is built in its own buffer, the buffers
// are joined behind the "Save" tag and the result is compressed to disk.
bool CSession::SaveGame(const char* path)
{    int ba[5];
    int fieldVal1[14];
    int equipValv[8];
    BYTE* o;
    BYTE* diaryBlkn;
    BYTE* stashBlk2;
    int pos;
    char mapNamev[40];
    char bench[0x21];
    char monsterDiarys[1024];
    char diary1247Cx[256];
    char dia[256];
    short* charBlkx;
    BYTE* itemBlkm;
    int i0;
    BYTE stor[1000];
    BYTE* vars2;
    BYTE* baseBlks;
    char scrapDiaryx[1024];
    // BUG-SAVE-014: the tactics buffer is half the size it is filled to.
    int tactics[64];
    BYTE* varBlkx;
    BYTE inventory2[1000];
    BYTE* tacticBlkm;
    char itemDiaryn[1024];
    BYTE* mapBlk;
    BYTE* learnedBlkx;
    char par[7];
    int fogm[7];
    WORD varCountt;
    int size;
    BYTE* partyBlkn;
    int mus[2];

#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
    PlayWave("\xbc\xbc\xc0\xcc\xba\xea\xb5\xc7\xbe\xfa\xc0\xbb\xb6\xa7\xb3\xaa\xbf\xc0\xb4\xc2\xc8\xbf\xb0\xfa\xc0\xbd.wav");
#else
    PlayWave("seiibudeutuldenaohnnhokwum.wav");
#endif
    size = 5;

    // Map, money, play time, position.
    // BUG-SAVE-002: the fixed 0x28-byte map name field copies past the string.
    memset(mapNamev, 0, 0x28);
    strncpy(mapNamev, m_snapshotMap.c_str(), 0x27);
    mapBlk = new BYTE[0x3C];
    size += 0x3C;
    memcpy(mapBlk, mapNamev, 0x28);
    memcpy(mapBlk + 0x28, &m_money, 4);
    memcpy(mapBlk + 0x2C, &m_playTime, 4);
    memcpy(mapBlk + 0x30, &m_snapshotPos.x, 4);
    memcpy(mapBlk + 0x34, &m_snapshotPos.z, 4);
    memcpy(mapBlk + 0x38, &m_snapshotYaw, 4);

    // Characters: 14 fields, the five base stats and the eight slots.
    charBlkx = new short[0x6C0];
    size += 0xD80;
    for (i0 = 0; i0 < 32; i0++) {
        fieldVal1[0] = m_chars[i0].m_exp;
        fieldVal1[1] = m_chars[i0].m_level;
        fieldVal1[2] = m_chars[i0].m_024;
        fieldVal1[3] = m_chars[i0].m_hp;
        fieldVal1[4] = m_chars[i0].m_maxHp;
        fieldVal1[5] = m_chars[i0].m_mp;
        fieldVal1[6] = m_chars[i0].m_maxMp;
        fieldVal1[7] = m_chars[i0].m_sp1;
        fieldVal1[8] = m_chars[i0].m_maxSp1;
        fieldVal1[9] = m_chars[i0].m_sp2;
        fieldVal1[10] = m_chars[i0].m_maxSp2;
        fieldVal1[11] = m_chars[i0].m_sp3;
        fieldVal1[12] = m_chars[i0].m_maxSp3;
        fieldVal1[13] = m_chars[i0].m_status;
        ba[0] = m_chars[i0].GetBase1();
        ba[1] = m_chars[i0].GetBase2();
        ba[2] = m_chars[i0].GetBase3();
        ba[3] = m_chars[i0].GetBase4();
        ba[4] = m_chars[i0].GetBase5();
        equipValv[0] = m_chars[i0].GetWeapon();
        equipValv[1] = m_chars[i0].GetBody();
        equipValv[2] = m_chars[i0].GetShield();
        equipValv[3] = m_chars[i0].GetEquip7F0();
        equipValv[4] = m_chars[i0].GetEquip7F4();
        equipValv[5] = m_chars[i0].GetNeck();
        equipValv[6] = m_chars[i0].GetAccessory1();
        equipValv[7] = m_chars[i0].GetAccessory2();
        memcpy(charBlkx + i0 * 0x36, fieldVal1, 0x38);
        memcpy(charBlkx + i0 * 0x36 + 0x1C, ba, 0x14);
        memcpy(charBlkx + i0 * 0x36 + 0x26, equipValv, 0x20);
    }

    // Party and bench, one byte per entry.
    for (i0 = 0; i0 < 6; i0++)
        par[i0] = m_party[i0];
    par[6] = m_partySize;
    for (i0 = 0; i0 < 32; i0++)
        bench[i0] = m_bench[i0];
    bench[32] = m_benchSize;
    partyBlkn = new BYTE[0x28];
    size += 0x28;
    memcpy(partyBlkn, par, 7);
    memcpy(partyBlkn + 7, bench, 0x21);

    // Inventory (clamped by GetItemCount) and storage, one byte per item.
    for (i0 = 0; i0 < 1000; i0++) {
        if (i0 < g_itemTable.m_count)
            inventory2[i0] = GetItemCount(i0);
        else
            inventory2[i0] = 0;
        // BUG-SAVE-004: storage counts above 255 wrap.
        stor[i0] = (BYTE)(m_storage[i0] < 0 ? 0 : (m_storage[i0] > 255 ? 255 : m_storage[i0]));
    }
    itemBlkm = new BYTE[2000];
    size += 2000;
    memcpy(itemBlkm, inventory2, 1000);
    memcpy(itemBlkm + 1000, stor, 1000);

    // Diary and flag tables, one byte per entry.
    for (i0 = 0; i0 < 0x400; i0++) {
        itemDiaryn[i0] = m_itemDiary[i0];
        monsterDiarys[i0] = m_monsterDiary[i0];
        scrapDiaryx[i0] = m_scrapDiary[i0];
    }
    for (i0 = 0; i0 < 0x100; i0++) {
        diary1247Cx[i0] = m_diary1247C[i0];
        dia[i0] = m_diary1287C[i0];
    }
    diaryBlkn = new BYTE[0xE00];
    size += 0xE00;
    memcpy(diaryBlkn, itemDiaryn, 0x400);
    memcpy(diaryBlkn + 0x400, monsterDiarys, 0x400);
    memcpy(diaryBlkn + 0x800, diary1247Cx, 0x100);
    memcpy(diaryBlkn + 0x900, dia, 0x100);
    memcpy(diaryBlkn + 0xA00, scrapDiaryx, 0x400);

    // Tactics, two dwords per character.
    tacticBlkm = new BYTE[0x100];
    for (i0 = 0; i0 < 32; i0++) {
        tactics[i0 * 2] = m_chars[i0].m_tactic;
        tactics[i0 * 2 + 1] = m_chars[i0].m_customTactic;
    }
    memcpy(tacticBlkm, tactics, 0x100);
    size += 0x100;

    // Fog and music.
    StoreFogBlock(fogm);
    size += 0x1C;
    mus[0] = g_musicGroup;
    mus[1] = g_musicTrack;
    size += 8;

    // The option block.
    o = new BYTE[0x20];
    memcpy(o, &m_cdVolume, 0x20);
    size += 0x20;

    // The script variables: a 16-bit count, then a 40-byte name and a
    // 16-bit value each (bug).
    varCountt = m_vars.size();
    vars2 = new BYTE[varCountt * 0x2A];
    i0 = 0;
    std::map<std::string, int>::iterator it2 = m_vars.begin();
    // BUG-SAVE-012: the variable write loop is not bounded by the allocated count.
    while (it2 != m_vars.end() && i0 < varCountt) {
        std::string name = it2->first;
        int value = it2->second;
        // BUG-SAVE-002: the fixed 0x28-byte variable name field copies past the string.
        memset(vars2 + i0 * 0x2A, 0, 0x28);
        strncpy((char*)(vars2 + i0 * 0x2A), name.c_str(), 0x27);
        *(WORD*)(vars2 + i0 * 0x2A + 0x28) = (WORD)value;
        it2++;
        i0++;
    }
    varBlkx = new BYTE[varCountt * 0x2A + 2];
    size += varCountt * 0x2A + 2;
    memcpy(varBlkx, &varCountt, 2);
    memcpy(varBlkx + 2, vars2, varCountt * 0x2A);
    delete vars2;
    vars2 = 0;

    // Learned flags, 200 dwords per character.
    learnedBlkx = new BYTE[0x6400];
    for (i0 = 0; i0 < 32; i0++)
        memcpy(learnedBlkx + i0 * 0x320, m_chars[i0].m_learned, 0x320);
    size += 0x6400;

    // The stash and its money.
    stashBlk2 = new BYTE[0x7D4];
    // BUG-SAVE-001: 1000 bytes of uninitialised memory in every save.
    memset(stashBlk2, 0, 0x7D4);
    for (i0 = 0; i0 < 1000; i0++)
        // BUG-SAVE-004: stash counts above 255 wrap.
        stashBlk2[i0] = (BYTE)(m_stash[i0] < 0 ? 0 : (m_stash[i0] > 255 ? 255 : m_stash[i0]));
    memcpy(stashBlk2 + 1000, &m_stashMoney, 4);
    size += 0x7D4;

    // The five base stats per character. The inner loop reuses the
    // outer counter, so the outer loop runs once; the result is the same.
    baseBlks = new BYTE[0x280];
    for (i0 = 0; i0 < 32; i0++) {
        int baseStats[32][5];
        for (i0 = 0; i0 < 32; i0++) {
            baseStats[i0][0] = m_chars[i0].m_baseStat0;
            baseStats[i0][1] = m_chars[i0].m_baseStat1;
            baseStats[i0][2] = m_chars[i0].m_baseStat2;
            baseStats[i0][3] = m_chars[i0].m_baseStat3;
            baseStats[i0][4] = m_chars[i0].m_baseStat4;
        }
        memcpy(baseBlks, baseStats, 0x280);
    }
    size += 0x280;

    // Join everything behind the tag and the version byte 5.
    char ta[5] = "Save";
    pos = 0;
    BYTE* filev = new BYTE[size];
    memcpy(filev, ta, 4);
    filev[4] = 5;
    pos += 5;
    memcpy(filev + pos, mapBlk, 0x3C);
    pos += 0x3C;
    memcpy(filev + pos, charBlkx, 0xD80);
    pos += 0xD80;
    memcpy(filev + pos, partyBlkn, 0x28);
    pos += 0x28;
    memcpy(filev + pos, itemBlkm, 2000);
    pos += 2000;
    memcpy(filev + pos, diaryBlkn, 0xE00);
    pos += 0xE00;
    memcpy(filev + pos, o, 0x20);
    pos += 0x20;
    memcpy(filev + pos, varBlkx, varCountt * 0x2A + 2);
    pos += varCountt * 0x2A + 2;
    memcpy(filev + pos, tacticBlkm, 0x100);
    pos += 0x100;
    memcpy(filev + pos, fogm, 0x1C);
    pos += 0x1C;
    memcpy(filev + pos, mus, 8);
    pos += 8;
    memcpy(filev + pos, learnedBlkx, 0x6400);
    pos += 0x6400;
    memcpy(filev + pos, stashBlk2, 0x7D4);
    pos += 0x7D4;
    memcpy(filev + pos, baseBlks, 0x280);
    pos += 0x280;

    CSaveWriter outv(path);
    outv.Write(filev, size);
    delete mapBlk;
    delete charBlkx;
    delete partyBlkn;
    delete itemBlkm;
    delete diaryBlkn;
    delete o;
    delete tacticBlkm;
    delete varBlkx;
    delete learnedBlkx;
    delete stashBlk2;
    delete baseBlks;
    mapBlk = 0;
    charBlkx = 0;
    partyBlkn = 0;
    itemBlkm = 0;
    diaryBlkn = 0;
    o = 0;
    varBlkx = 0;
    tacticBlkm = 0;
    learnedBlkx = 0;
    stashBlk2 = 0;
    baseBlks = 0;
    delete filev;
    filev = 0;
    return true;
}

// Build the battle sprite paths of character `id`. The suffix comes from the weapon's type; a few
// named weapons get their own battle-sprite suffix.
void CSession::BuildBattleSprite(int id)
{
    int tmp = g_itemTable.GetItem(m_chars[id].GetWeapon())->Get(7);
    std::string num = m_chars[id].m_engName;
    std::string key = g_itemTable.GetItem(m_chars[id].GetWeapon())->m_key;
    std::string idx;

// BUG-ITEM-003: Japan CD and Japan DVD item.txt keys are Korean, so match Korean keys
// to the romanized battle-sprite suffixes just like Romance of the Package does.
#if !defined(ARC_RELEASE_CHINA) && !defined(ARC_FAMILY_2001)
    // m_key holds the Korean item name;
    // the battle-sprite suffix is an English literal, not "_" + key.
    switch (tmp)
    {
    case 0:
        if (key == "\xc0\xd7\xbe\xee\xc0\xc7\xc7\xf4")
            idx = "_fishstou";
        else if (key == "\xb3\xd7\xc0\xcc\xb0\xc7")
            idx = "_naigun";
        else if (key == "\xbe\xee\xc3\xb4\xb0\xcb")
            idx = "_echuks";
        else
            idx = "_sw";
        break;
    case 1:
        if (key == "\xb4\xf5\xc5\xa9")
            idx = "_dyrk";
        else
            idx = "_dirk";
        break;
    case 2:
        if (key == "\xc7\xc1\xb6\xf7\xba\xa3\xb8\xa3\xb1\xd7")
            idx = "_fraamberrg";
        else
            idx = "_yahdsw";
        break;
    case 3:
        idx = "_do";
        break;
    case 4:
        if (key == "\xc6\xae\xb7\xaf\xbd\xba\xc6\xc3\xbe\xd7\xbd\xba")
            idx = "_trusting_axe";
        else if (key == "\xb5\xb5\xb7\xce\xc0\xcc\xbe\xee")
            idx = "_doroiier";
        else
            idx = "__axe";
        break;
    case 5:
        if (key == "\xc5\xd7\xba\xce\xc2\xc5")
            idx = "_tebuze";
        else
            idx = "__mace_";
        break;
    case 6:
        idx = "_hejk";
        break;
    case 7:
        if (key == "\xc6\xad\xc5\xac\xb7\xb9\xc6\xbc")
            idx = "_tunkleti";
        else
            idx = "_sp";
        break;
    case 8:
        idx = "__b";
        break;
    case 9:
        if (key == "\xc7\xdb\xb9\xf6\xb5\xe5")
            idx = "_halbrd";
        else if (key == "\xba\xb8\xbf\xef\xc1\xee")
            idx = "_bowlzz";
        else
            idx = "_fall";
        break;
    case 10:
        idx = "_wand";
        break;
    case 11:
        if (key == "\xbc\xf4\xba\xb8\xbf\xec" || key == "\xc0\xaf\xbf\xb1\xc0\xfc")
            idx = "_bobxbo";
        else
            idx = "_kahabo";
        break;
    case 12:
        idx = "_nukl";
        break;
    case 13:
        idx = "_sungha";
        break;
    default:
        ShowError("\xc0\xdf\xb8\xf8\xb5\xc8 \xb9\xab\xb1\xe2 \xc5\xac\xb7\xa1\xbd\xba");
    }
#else
    switch (tmp)
    {
    case 0:
        if (key == "\xc0\xd7\xbe\xee\xc0\xc7\xc7\xf4" || key == "\xb3\xd7\xc0\xcc\xb0\xc7" || key == "\xbe\xee\xc3\xb4\xb0\xcb")
            idx = "_" + key;
        else
            idx = "_\xb0\xcb";
        break;
    case 1:
        if (key == "\xb4\xf5\xc5\xa9")
            idx = "_" + key;
        else
            idx = "_\xb4\xdc\xb0\xcb";
        break;
    case 2:
        if (key == "\xc7\xc1\xb6\xf7\xba\xa3\xb8\xa3\xb1\xd7")
            idx = "_" + key;
        else
            idx = "_\xbe\xe7\xbc\xd5\xb0\xcb";
        break;
    case 3:
        idx = "_\xb5\xb5";
        break;
    case 4:
        if (key == "\xc6\xae\xb7\xaf\xbd\xba\xc6\xc3\xbe\xd7\xbd\xba" || key == "\xb5\xb5\xb7\xce\xc0\xcc\xbe\xee")
            idx = "_" + key;
        else
            idx = "_\xb5\xb5\xb3\xa2";
        break;
    case 5:
        if (key == "\xc5\xd7\xba\xce\xc2\xc5")
            idx = "_" + key;
        else
            idx = "_\xb8\xde\xc0\xcc\xbd\xba";
        break;
    case 6:
        idx = "_\xc3\xa4\xc2\xef";
        break;
    case 7:
        if (key == "\xc6\xad\xc5\xac\xb7\xb9\xc6\xbc")
            idx = "_" + key;
        else
            idx = "_\xc3\xa2";
        break;
    case 8:
        idx = "_\xba\xc0";
        break;
    case 9:
        if (key == "\xc7\xdb\xb9\xf6\xb5\xe5" || key == "\xba\xb8\xbf\xef\xc1\xee")
            idx = "_" + key;
        else
            idx = "_\xc6\xfa\xbe\xcf";
        break;
    case 10:
        idx = "_\xbf\xcf\xb5\xe5";
        break;
    case 11:
        if (key == "\xbc\xf4\xba\xb8\xbf\xec" || key == "\xc0\xaf\xbf\xb1\xc0\xfc")
            idx = "_\xba\xb8\xc5\xeb\xc8\xb0";
        else
            idx = "_\xb0\xad\xc7\xd1\xc8\xb0";
        break;
    case 12:
        idx = "_\xb3\xca\xc5\xac";
        break;
    case 13:
        idx = "_\xbc\xba\xc8\xad\xb7\xc9";
        break;
    default:
        ShowError("\xc0\xdf\xb8\xf8\xb5\xc8 \xb9\xab\xb1\xe2 \xc5\xac\xb7\xa1\xbd\xba");
    }
#endif

    // No weapon: the suffix depends on the character.
    if (key == "(\xb9\xab\xb1\xe2\xbe\xf8\xc0\xbd)")
    {
        if (num == "sizz")
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            idx = "_\xbf\xcf\xb5\xe5";
#else
            idx = "_wand";
#endif
        else if (num == "sizz2")
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            idx = "_\xb0\xcb";
#else
            idx = "_sw";
#endif
        else if (num == "maria")
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            idx = "_\xb0\xcb";
#else
            idx = "_sw";
#endif
        else if (num == "maria2")
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            idx = "_\xb0\xcb";
#else
            idx = "_sw";
#endif
        else if (num == "elluard")
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            idx = "_\xb0\xcb";
#else
            idx = "_sw";
#endif
        else if (num == "elluard2")
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            idx = "_\xb0\xcb";
#else
            idx = "_sw";
#endif
        else if (num == "kreutzer")
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            idx = "_\xb0\xcb";
#else
            idx = "_sw";
#endif
        else if (num == "tenzi")
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            idx = "_\xc3\xa2";
#else
            idx = "_sp";
#endif
        else if (num == "celine")
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            idx = "_\xba\xb8\xc5\xeb\xc8\xb0";
#else
            idx = "_bobxbo";
#endif
        else if (num == "ai")
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            idx = "_\xb3\xca\xc5\xac";
#else
            idx = "_nukl";
#endif
        else if (num == "peach")
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            idx = "_\xb4\xdc\xb0\xcb";
#else
            idx = "_dirk";
#endif
        else if (num == "carrot")
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            idx = "_\xb4\xdc\xb0\xcb";
#else
            idx = "_dirk";
#endif
        else
            ShowError("\xc0\xdf\xb8\xf8\xb5\xc8 player engName");
    }

#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
    m_chars[id].m_battleSprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xb1\xe2\xba\xbb\xc7\xfc\\" + num + "_\xb1\xe2\xba\xbb\xc0\xfc\xc5\xf5" + idx + ".spr";
    m_chars[id].m_battleActName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xb1\xe2\xba\xbb\xc7\xfc\\" + num + "_\xb1\xe2\xba\xbb\xc0\xfc\xc5\xf5" + idx + ".act";
#else
    m_chars[id].m_battleSprName = "juyeon\\jutu\\basebr\\" + num + "_basejutu" + idx + ".spr";
    m_chars[id].m_battleActName = "juyeon\\jutu\\basebr\\" + num + "_basejutu" + idx + ".act";
#endif
}

// Equip item `item` on party slot `slot`.
// The item that was in the slot goes back into the inventory; a weapon
// of the two-slot kinds takes the weapon and shield slots, a two-slot
// accessory both accessory slots. Returns 0 if the character may not
// wear the item.
int CSession::Equip(int slot, int item)
{
    int tmp = m_party[slot];
    if (!CanEquip(tmp, item))
        return 0;

    int ret = -1;
    int num = -1;
    // The item type each slot takes, by slot index.
    int types[8] = { 3, 0, 2, 4, 5, 1, 6, 6 };
    int* slots[8];
    slots[0] = m_chars[tmp].HeadSlot();
    slots[1] = m_chars[tmp].WeaponSlot();
    slots[2] = m_chars[tmp].BodySlot();
    slots[3] = m_chars[tmp].FeetSlot();
    slots[4] = m_chars[tmp].NeckSlot();
    slots[5] = m_chars[tmp].ShieldSlot();
    slots[6] = m_chars[tmp].Accessory1Slot();
    slots[7] = m_chars[tmp].Accessory2Slot();

    if (g_itemTable.IsWeaponKind(item))
    {
        if (*slots[1] > 6)
        {
            ret = *slots[1];
            AddToInventory(*slots[1], 1);
        }
        if (*slots[5] > 6)
        {
            num = *slots[5];
            if (num == ret)
                num = -1;
            else
                AddToInventory(*slots[5], 1);
        }
        *slots[1] = item;
        *slots[5] = item;
        RemoveItem(item, 1);
    }
    else if (g_itemTable.IsAcc2Kind(item))
    {
        if (*slots[6] > 6)
        {
            ret = *slots[6];
            AddToInventory(*slots[6], 1);
        }
        if (*slots[7] > 6)
        {
            num = *slots[7];
            if (g_itemTable.IsAcc2Kind(num))
                num = -1;
            else
                AddToInventory(*slots[7], 1);
        }
        *slots[6] = item;
        *slots[7] = item;
        RemoveItem(item, 1);
    }
    else
    {
        int i;
        for (i = 0; i < 6; i++)
        {
            if (types[i] == g_itemTable.m_items[item]->m_type)
            {
                if (*slots[i] > 6)
                {
                    if (g_itemTable.IsWeaponKind(*slots[i]) && i == 1)
                        *slots[5] = g_emptyEquip[5];
                    if (g_itemTable.IsWeaponKind(*slots[i]) && i == 5)
                        *slots[1] = g_emptyEquip[1];
                    ret = *slots[i];
                    AddToInventory(*slots[i], 1);
                }
                *slots[i] = item;
                RemoveItem(item, 1);
            }
        }
        if (types[6] == g_itemTable.m_items[item]->m_type)
        {
            if (*slots[6] > 6 || *slots[7] > 6)
            {
                if (*slots[6] <= 6)
                    *slots[6] = item;
                else if (*slots[7] <= 6)
                    *slots[7] = item;
                else
                {
                    if (g_itemTable.IsAcc2Kind(*slots[6]))
                        *slots[7] = g_emptyEquip[7];
                    ret = *slots[6];
                    AddToInventory(ret, 1);
                    *slots[6] = item;
                }
            }
            else
                *slots[6] = item;
            RemoveItem(item, 1);
        }
    }

    m_chars[tmp].UpdateStats();
    if (ret != -1)
    {
        m_equipSkill[tmp].OnUnequip(tmp, ret);
        SetEquipReleaseFlag(m_chars[tmp].m_engName, g_itemTable.m_items[ret]->m_key);
    }
    if (num != -1)
    {
        m_equipSkill[tmp].OnUnequip(tmp, num);
        SetEquipReleaseFlag(m_chars[tmp].m_engName, g_itemTable.m_items[num]->m_key);
    }
    m_equipSkill[tmp].OnEquip(tmp, item);
    SetEquipUseFlag(m_chars[tmp].m_engName, g_itemTable.m_items[item]->m_key);
    UpdateBattleSpeeds();
    BuildBattleSprite(m_party[slot]);
    if (m_chars[tmp].m_battleObj)
        m_chars[tmp].m_battleObj->Preload();
    return 1;
}

// Refresh party slot `slot` after a load or restart: the level
// and stats, the battle sprite, then the equip hook of every equipped item.
void CSession::RefreshPartyMember(int slot)
{
    int charId = m_party[slot];
    m_chars[charId].UpdateLevel();
    BuildBattleSprite(charId);
    m_equipSkill[charId].OnEquip(charId, m_chars[charId].m_weapon);
    m_equipSkill[charId].OnEquip(charId, m_chars[charId].m_body);
    m_equipSkill[charId].OnEquip(charId, m_chars[charId].m_shield);
    m_equipSkill[charId].OnEquip(charId, m_chars[charId].m_equip7F0);
    m_equipSkill[charId].OnEquip(charId, m_chars[charId].m_equip7F4);
    m_equipSkill[charId].OnEquip(charId, m_chars[charId].m_neck);
    m_equipSkill[charId].OnEquip(charId, m_chars[charId].m_accessory1);
    m_equipSkill[charId].OnEquip(charId, m_chars[charId].m_accessory2);
}

// Take off what party slot `slot` wears in equipment slot
// `index`. A real item (id > 6) goes back into the
// inventory and the slot gets its placeholder; for a two-slot weapon or
// accessory the partner slot is emptied too.
void CSession::Unequip(int slot, int index)
{
    int ret = -1;
    int num = -1;
    int tmp = m_party[slot];
    int* slots[8];
    slots[0] = m_chars[tmp].HeadSlot();
    slots[1] = m_chars[tmp].WeaponSlot();
    slots[2] = m_chars[tmp].BodySlot();
    slots[3] = m_chars[tmp].FeetSlot();
    slots[4] = m_chars[tmp].NeckSlot();
    slots[5] = m_chars[tmp].ShieldSlot();
    slots[6] = m_chars[tmp].Accessory1Slot();
    slots[7] = m_chars[tmp].Accessory2Slot();

    if (*slots[index] > 6)
    {
        ret = *slots[index];
        AddToInventory(ret, 1);
        if (g_itemTable.IsWeaponKind(ret))
        {
            if (index == 1)
            {
                num = *slots[5];
                if (num == ret)
                    num = -1;
                else
                    AddToInventory(num, 1);
            }
            else
            {
                num = *slots[1];
                if (num == ret)
                    num = -1;
                else
                    AddToInventory(num, 1);
            }
            *slots[1] = g_emptyEquip[1];
            *slots[5] = g_emptyEquip[5];
        }
        else if (g_itemTable.IsAcc2Kind(ret))
        {
            if (index == 6)
            {
                num = *slots[7];
                if (num == ret)
                    num = -1;
                else
                    AddToInventory(num, 1);
            }
            else
            {
                num = *slots[6];
                if (num == ret)
                    num = -1;
                else
                    AddToInventory(num, 1);
            }
            *slots[6] = g_emptyEquip[6];
            *slots[7] = g_emptyEquip[7];
        }
        else
            *slots[index] = g_emptyEquip[index];
    }

    m_chars[tmp].UpdateStats();
    if (ret != -1)
    {
        m_equipSkill[tmp].OnUnequip(tmp, ret);
        SetEquipReleaseFlag(m_chars[tmp].m_engName, g_itemTable.m_items[ret]->m_key);
    }
    UpdateBattleSpeeds();
}

// Non-zero if an item with key `key` is in any of the
// character's equipment slots.
int CSession::HasEquipped(int charId, const char* key)
{
    if (g_itemTable.GetItem(m_chars[charId].GetWeapon())->m_key == key)
        return 1;
    if (g_itemTable.GetItem(m_chars[charId].GetBody())->m_key == key)
        return 1;
    if (g_itemTable.GetItem(m_chars[charId].GetShield())->m_key == key)
        return 1;
    if (g_itemTable.GetItem(m_chars[charId].GetEquip7F0())->m_key == key)
        return 1;
    if (g_itemTable.GetItem(m_chars[charId].GetEquip7F4())->m_key == key)
        return 1;
    if (g_itemTable.GetItem(m_chars[charId].GetNeck())->m_key == key)
        return 1;
    if (g_itemTable.GetItem(m_chars[charId].GetAccessory1())->m_key == key)
        return 1;
    if (g_itemTable.GetItem(m_chars[charId].GetAccessory2())->m_key == key)
        return 1;
    return 0;
}

// The flee roll: the
// party's base stats 3 and 5, weapon stat 5 and speed against the
// enemies' speed and luck; nonzero when the party gets away.
int CSession::TryEscape()
{
    int buf = 0;
    int idx = 0;
    int zone = 0;
    int num = 0;
    int tmp = 0;
    int foe = 0;
    int i;
    for (i = 0; i < m_battlePartyCount; i++)
    {
        if (m_chars[m_party[i]].m_battleObj
            && m_chars[m_party[i]].m_battleObj->m_state != BATTLE_STATE_DOWN)
        {
            buf += m_chars[m_party[i]].m_base5;
            idx += m_chars[m_party[i]].m_int;
            zone += g_itemTable.GetItem(m_chars[m_party[i]].GetWeapon())->Get(5);
            num += m_chars[m_party[i]].m_speed;
        }
    }
    for (i = 0; i < m_enemyCount; i++)
    {
        if (m_enemies[i].m_battleObj)
        {
            tmp += m_enemies[i].m_luck;
            foe += m_enemies[i].m_speed;
        }
    }
    if (tmp + foe == 0)
        tmp++;
    int aux = (buf + idx + zone + num) * 100 / (tmp + foe);
    if (aux > Rand(100))
        return 1;
    return 0;
}

// The cost percentage: 90 % for a character whose level band
// is one above the skill's #level, down to 10 % at nine above;
// otherwise 100 %.
int CSession::CostPercent(int charId, int index, int isMagic)
{
    int level;
    if (isMagic)
        level = g_magicTable.GetMagicTypeInfo(index)->level;
    else
        level = g_skillTable.GetSkillTypeInfo(index)->level;
    int percent = 100;
    switch ((m_chars[charId].m_level - 1) / 10 + 1 - level)
    {
    case 1: percent = 90; break;
    case 2: percent = 80; break;
    case 3: percent = 70; break;
    case 4: percent = 60; break;
    case 5: percent = 50; break;
    case 6: percent = 40; break;
    case 7: percent = 30; break;
    case 8: percent = 20; break;
    case 9: percent = 10; break;
    }
    return percent;
}

// Can party slot `slot` cast spell `spell`? First the
// catalyst items, then the caster's pools after the 멘탈링 and level
// discounts, then (for a spell with a water or wind cost) the partner's
// pool. On failure returns 0 and *why says what is missing for the
// catalyst (1 디스말, 2 크로나임, 3 휘옐) or a missing partner (4); an MP
// shortage leaves *why alone.
int CSession::CanCast(int slot, int spell, int* why)
{
    int tmp = m_party[slot];
    if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xc8\xfa")
    {
        if (!GetItemCount(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb")))
        {
            *why = 1;
            return 0;
        }
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xc8\xfa\xb6\xf3")
    {
        if (!GetItemCount(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb")))
        {
            *why = 1;
            return 0;
        }
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xc8\xfa\xb8\xae\xbf\xc2")
    {
        if (!GetItemCount(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb")))
        {
            *why = 1;
            return 0;
        }
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xc4\xdd\xb5\xe5\xba\xbc\xc6\xae")
    {
        if (!GetItemCount(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb")))
        {
            *why = 1;
            return 0;
        }
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xb7\xb9\xc0\xce")
    {
        if (!GetItemCount(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb")))
        {
            *why = 1;
            return 0;
        }
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xbd\xba\xc5\xe6_\xbd\xb4\xc3\xf7")
    {
        if (!GetItemCount(g_itemTable.FindKey("\xc5\xa9\xb7\xce\xb3\xaa\xc0\xd3")))
        {
            *why = 2;
            return 0;
        }
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xc7\xc1\xb7\xe7\xb5\xe5_\xc5\xb8\xc0\xcc\xb5\xe5")
    {
        if (!GetItemCount(g_itemTable.FindKey("\xc5\xa9\xb7\xce\xb3\xaa\xc0\xd3")))
        {
            *why = 2;
            return 0;
        }
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xba\xa3\xc0\xcc\xc6\xdb_\xbd\xba\xc5\xe8")
    {
        if (!GetItemCount(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb")))
        {
            *why = 1;
            return 0;
        }
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xb7\xb9\xc0\xcc_\xbd\xba\xb3\xd7\xbe\xee")
    {
        if (!GetItemCount(g_itemTable.FindKey("\xc8\xd6\xbf\xbb")))
        {
            *why = 3;
            return 0;
        }
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xba\xf1\xbd\xba\xc4\xbf\xbd\xba_\xc6\xf7\xb8\xde\xc0\xcc\xbc\xc7")
    {
        if (!GetItemCount(g_itemTable.FindKey("\xc8\xd6\xbf\xbb")))
        {
            *why = 3;
            return 0;
        }
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xbb\xfd\xc3\xf2\xbe\xee\xb8\xae")
    {
        if (!GetItemCount(g_itemTable.FindKey("\xc8\xd6\xbf\xbb")))
        {
            *why = 3;
            return 0;
        }
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xb5\xf0\xb8\xe0\xc1\xaf_\xc8\xa6")
    {
        if (!GetItemCount(g_itemTable.FindKey("\xc8\xd6\xbf\xbb")))
        {
            *why = 3;
            return 0;
        }
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xbc\xee\xc5\xa9\xbf\xfe\xc0\xcc\xba\xea")
    {
        if (!GetItemCount(g_itemTable.FindKey("\xc5\xa9\xb7\xce\xb3\xaa\xc0\xd3")))
        {
            *why = 2;
            return 0;
        }
        if (!GetItemCount(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb")))
        {
            *why = 1;
            return 0;
        }
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xc4\xda\xb8\xe4_\xbd\xba\xc6\xae\xb6\xf3\xc0\xcc\xc5\xa9")
    {
        if (!GetItemCount(g_itemTable.FindKey("\xc5\xa9\xb7\xce\xb3\xaa\xc0\xd3")))
        {
            *why = 2;
            return 0;
        }
        if (!GetItemCount(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb")))
        {
            *why = 1;
            return 0;
        }
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xb8\xde\xc5\xd7\xbf\xc0_\xbd\xba\xc6\xae\xb6\xf3\xc0\xcc\xc5\xa9")
    {
        if (!GetItemCount(g_itemTable.FindKey("\xc5\xa9\xb7\xce\xb3\xaa\xc0\xd3")))
        {
            *why = 2;
            return 0;
        }
        if (!GetItemCount(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb")))
        {
            *why = 1;
            return 0;
        }
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xbd\xba\xc5\xe6_\xc4\xbf\xbd\xba")
    {
        if (!GetItemCount(g_itemTable.FindKey("\xc5\xa9\xb7\xce\xb3\xaa\xc0\xd3")))
        {
            *why = 2;
            return 0;
        }
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xc8\xad\xc0\xcc\xbe\xee_\xba\xbc")
    {
        if (!GetItemCount(g_itemTable.FindKey("\xc5\xa9\xb7\xce\xb3\xaa\xc0\xd3")))
        {
            *why = 2;
            return 0;
        }
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xc8\xad\xc0\xcc\xbe\xee_\xc7\xca\xb6\xf3")
    {
        if (!GetItemCount(g_itemTable.FindKey("\xc5\xa9\xb7\xce\xb3\xaa\xc0\xd3")))
        {
            *why = 2;
            return 0;
        }
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xc8\xad\xc0\xcc\xbe\xee_\xba\xed\xb7\xa1\xb4\xf5")
    {
        if (!GetItemCount(g_itemTable.FindKey("\xc5\xa9\xb7\xce\xb3\xaa\xc0\xd3")))
        {
            *why = 2;
            return 0;
        }
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xc8\xad\xc0\xcc\xbe\xee_\xbf\xf9")
    {
        if (!GetItemCount(g_itemTable.FindKey("\xc5\xa9\xb7\xce\xb3\xaa\xc0\xd3")))
        {
            *why = 2;
            return 0;
        }
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xc7\xc3\xb7\xb9\xc0\xd3_\xbd\xba\xc6\xae\xb6\xf3\xc0\xcc\xc5\xa9")
    {
        if (!GetItemCount(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb")))
        {
            *why = 1;
            return 0;
        }
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xc8\xad\xc0\xcc\xbe\xee_\xb9\xee")
    {
        if (!GetItemCount(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb")))
        {
            *why = 1;
            return 0;
        }
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xc7\xc7\xb4\xd0\xbd\xba")
    {
        if (!GetItemCount(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb")))
        {
            *why = 1;
            return 0;
        }
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xc7\xc3\xb7\xb9\xc0\xd3_\xb8\xae\xc0\xda\xb5\xe5")
    {
        if (!GetItemCount(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb")))
        {
            *why = 1;
            return 0;
        }
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xc7\xc3\xb7\xb9\xc0\xd3_\xb5\xe5\xb6\xf3\xb1\xba")
    {
        if (!GetItemCount(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb")))
        {
            *why = 1;
            return 0;
        }
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xbb\xe7\xb6\xf3\xb8\xb8\xb4\xd9")
    {
        if (!GetItemCount(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb")))
        {
            *why = 1;
            return 0;
        }
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xb6\xf3\xb9\xd9_\xbf\xa1\xb8\xb6\xb3\xd7\xc0\xcc\xbc\xc7")
    {
        if (!GetItemCount(g_itemTable.FindKey("\xc5\xa9\xb7\xce\xb3\xaa\xc0\xd3")))
        {
            *why = 2;
            return 0;
        }
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xb8\xb6\xbd\xba\xc5\xd7\xb8\xb6")
    {
        if (!GetItemCount(g_itemTable.FindKey("\xc5\xa9\xb7\xce\xb3\xaa\xc0\xd3")))
        {
            *why = 2;
            return 0;
        }
        if (!GetItemCount(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb")))
        {
            *why = 1;
            return 0;
        }
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xbf\xf6\xc5\xcd_\xba\xbc")
    {
        if (!GetItemCount(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb")))
        {
            *why = 1;
            return 0;
        }
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xc7\xec\xc0\xcf_\xbb\xfe\xbf\xf6")
    {
        if (!GetItemCount(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb")))
        {
            *why = 1;
            return 0;
        }
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xbe\xc6\xc0\xcc\xbd\xba_\xbd\xba\xc5\xe8")
    {
        if (!GetItemCount(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb")))
        {
            *why = 1;
            return 0;
        }
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xba\xed\xb8\xae\xc0\xda\xb5\xe5")
    {
        if (!GetItemCount(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb")))
        {
            *why = 1;
            return 0;
        }
    }

    int aux = 100;
    if (g_itemTable.GetItem(m_chars[tmp].GetAccessory1())->m_key == "\xb8\xe0\xc5\xbb\xb8\xb5"
        || g_itemTable.GetItem(m_chars[tmp].GetAccessory2())->m_key == "\xb8\xe0\xc5\xbb\xb8\xb5")
        aux = 66;
    int idx = CostPercent(tmp, spell, 1);
    aux = aux * idx / 100;

    if (m_chars[tmp].m_engName == "sizz" || m_chars[tmp].m_engName == "sizz2")
    {
        if (m_chars[tmp].m_sp1 < g_magicTable.GetMagicTypeInfo(spell)->costFire * aux / 100)
            return 0;
        if (m_chars[tmp].m_sp2 < g_magicTable.GetMagicTypeInfo(spell)->costWind * aux / 100)
            return 0;
        if (m_chars[tmp].m_sp3 < g_magicTable.GetMagicTypeInfo(spell)->costEarth * aux / 100)
            return 0;
        if (g_magicTable.GetMagicTypeInfo(spell)->costWater)
        {
            if (g_session.IsPartyMemberUp("ai"))
            {
                int cnt = FindCharacter("ai");
                int num = 100;
                if (g_itemTable.GetItem(m_chars[cnt].GetAccessory1())->m_key == "\xb8\xe0\xc5\xbb\xb8\xb5"
                    || g_itemTable.GetItem(m_chars[cnt].GetAccessory2())->m_key == "\xb8\xe0\xc5\xbb\xb8\xb5")
                    num = 66;
                int val = CostPercent(cnt, spell, 1);
                num = num * val / 100;
                if (m_chars[cnt].m_sp2 < g_magicTable.GetMagicTypeInfo(spell)->costWater * num / 100)
                    return 0;
            }
            else
            {
                *why = 4;
                return 0;
            }
        }
    }
    else if (m_chars[tmp].m_engName == "ai")
    {
        if (m_chars[tmp].m_sp1 < g_magicTable.GetMagicTypeInfo(spell)->costFire * aux / 100)
            return 0;
        if (m_chars[tmp].m_sp2 < g_magicTable.GetMagicTypeInfo(spell)->costWater * aux / 100)
            return 0;
        if (m_chars[tmp].m_sp3 < g_magicTable.GetMagicTypeInfo(spell)->costEarth * aux / 100)
            return 0;
        if (g_magicTable.GetMagicTypeInfo(spell)->costWind)
        {
            int up;
            int partner;
            if (m_vars["\xc1\xa6" "1" "\xc0\xe5\xb3\xa1"] == 0)    // 제1장끝
            {
                up = g_session.IsPartyMemberUp("sizz");
                if (up)
                    partner = FindCharacter("sizz");
            }
            else
            {
                up = g_session.IsPartyMemberUp("sizz2");
                if (up)
                    partner = FindCharacter("sizz2");
            }
            if (up)
            {
                int partnerPercent = 100;
                if (g_itemTable.GetItem(m_chars[partner].GetAccessory1())->m_key == "\xb8\xe0\xc5\xbb\xb8\xb5"
                    || g_itemTable.GetItem(m_chars[partner].GetAccessory2())->m_key == "\xb8\xe0\xc5\xbb\xb8\xb5")
                    partnerPercent = 66;
                int partnerLevelPercent = CostPercent(partner, spell, 1);
                partnerPercent = partnerPercent * partnerLevelPercent / 100;
                if (m_chars[partner].m_sp2 < g_magicTable.GetMagicTypeInfo(spell)->costWind * partnerPercent / 100)
                    return 0;
            }
            else
            {
                *why = 4;
                return 0;
            }
        }
    }
    else
        ShowError("this player is not magic man");
    return 1;
}

// Pay for spell `spell` cast by party slot `slot`: the catalyst items, then the caster's pools, then the
// partner's: Ai always pays the water cost and Sizz the wind cost.
void CSession::PayMagicCost(int slot, int spell)
{
    int tmp = m_party[slot];
    if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xc8\xfa")
        RemoveItem(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb"), 1);
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xc8\xfa\xb6\xf3")
        RemoveItem(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb"), 1);
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xc8\xfa\xb8\xae\xbf\xc2")
        RemoveItem(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb"), 1);
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xc4\xdd\xb5\xe5\xba\xbc\xc6\xae")
        RemoveItem(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb"), 1);
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xb7\xb9\xc0\xce")
        RemoveItem(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb"), 1);
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xbd\xba\xc5\xe6_\xbd\xb4\xc3\xf7")
        RemoveItem(g_itemTable.FindKey("\xc5\xa9\xb7\xce\xb3\xaa\xc0\xd3"), 1);
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xc7\xc1\xb7\xe7\xb5\xe5_\xc5\xb8\xc0\xcc\xb5\xe5")
        RemoveItem(g_itemTable.FindKey("\xc5\xa9\xb7\xce\xb3\xaa\xc0\xd3"), 1);
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xba\xa3\xc0\xcc\xc6\xdb_\xbd\xba\xc5\xe8")
        RemoveItem(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb"), 1);
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xb7\xb9\xc0\xcc_\xbd\xba\xb3\xd7\xbe\xee")
        RemoveItem(g_itemTable.FindKey("\xc8\xd6\xbf\xbb"), 1);
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xba\xf1\xbd\xba\xc4\xbf\xbd\xba_\xc6\xf7\xb8\xde\xc0\xcc\xbc\xc7")
        RemoveItem(g_itemTable.FindKey("\xc8\xd6\xbf\xbb"), 1);
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xbb\xfd\xc3\xf2\xbe\xee\xb8\xae")
        RemoveItem(g_itemTable.FindKey("\xc8\xd6\xbf\xbb"), 1);
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xb5\xf0\xb8\xe0\xc1\xaf_\xc8\xa6")
        RemoveItem(g_itemTable.FindKey("\xc8\xd6\xbf\xbb"), 1);
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xbc\xee\xc5\xa9\xbf\xfe\xc0\xcc\xba\xea")
    {
        RemoveItem(g_itemTable.FindKey("\xc5\xa9\xb7\xce\xb3\xaa\xc0\xd3"), 1);
        RemoveItem(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb"), 1);
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xc4\xda\xb8\xe4_\xbd\xba\xc6\xae\xb6\xf3\xc0\xcc\xc5\xa9")
    {
        RemoveItem(g_itemTable.FindKey("\xc5\xa9\xb7\xce\xb3\xaa\xc0\xd3"), 1);
        RemoveItem(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb"), 1);
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xb8\xde\xc5\xd7\xbf\xc0_\xbd\xba\xc6\xae\xb6\xf3\xc0\xcc\xc5\xa9")
    {
        RemoveItem(g_itemTable.FindKey("\xc5\xa9\xb7\xce\xb3\xaa\xc0\xd3"), 1);
        RemoveItem(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb"), 1);
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xbd\xba\xc5\xe6_\xc4\xbf\xbd\xba")
        RemoveItem(g_itemTable.FindKey("\xc5\xa9\xb7\xce\xb3\xaa\xc0\xd3"), 1);
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xc8\xad\xc0\xcc\xbe\xee_\xba\xbc")
        RemoveItem(g_itemTable.FindKey("\xc5\xa9\xb7\xce\xb3\xaa\xc0\xd3"), 1);
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xc8\xad\xc0\xcc\xbe\xee_\xc7\xca\xb6\xf3")
        RemoveItem(g_itemTable.FindKey("\xc5\xa9\xb7\xce\xb3\xaa\xc0\xd3"), 1);
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xc8\xad\xc0\xcc\xbe\xee_\xba\xed\xb7\xa1\xb4\xf5")
        RemoveItem(g_itemTable.FindKey("\xc5\xa9\xb7\xce\xb3\xaa\xc0\xd3"), 1);
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xc8\xad\xc0\xcc\xbe\xee_\xbf\xf9")
        RemoveItem(g_itemTable.FindKey("\xc5\xa9\xb7\xce\xb3\xaa\xc0\xd3"), 1);
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xc7\xc3\xb7\xb9\xc0\xd3_\xbd\xba\xc6\xae\xb6\xf3\xc0\xcc\xc5\xa9")
        RemoveItem(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb"), 1);
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xc8\xad\xc0\xcc\xbe\xee_\xb9\xee")
        RemoveItem(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb"), 1);
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xc7\xc7\xb4\xd0\xbd\xba")
        RemoveItem(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb"), 1);
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xc7\xc3\xb7\xb9\xc0\xd3_\xb8\xae\xc0\xda\xb5\xe5")
        RemoveItem(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb"), 1);
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xc7\xc3\xb7\xb9\xc0\xd3_\xb5\xe5\xb6\xf3\xb1\xba")
        RemoveItem(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb"), 1);
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xbb\xe7\xb6\xf3\xb8\xb8\xb4\xd9")
        RemoveItem(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb"), 1);
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xb6\xf3\xb9\xd9_\xbf\xa1\xb8\xb6\xb3\xd7\xc0\xcc\xbc\xc7")
        RemoveItem(g_itemTable.FindKey("\xc5\xa9\xb7\xce\xb3\xaa\xc0\xd3"), 1);
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xb8\xb6\xbd\xba\xc5\xd7\xb8\xb6")
    {
        RemoveItem(g_itemTable.FindKey("\xc5\xa9\xb7\xce\xb3\xaa\xc0\xd3"), 1);
        RemoveItem(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb"), 1);
    }
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xbf\xf6\xc5\xcd_\xba\xbc")
        RemoveItem(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb"), 1);
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xc7\xec\xc0\xcf_\xbb\xfe\xbf\xf6")
        RemoveItem(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb"), 1);
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xbe\xc6\xc0\xcc\xbd\xba_\xbd\xba\xc5\xe8")
        RemoveItem(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb"), 1);
    else if (g_magicTable.GetMagicTypeInfo(spell)->name == "\xba\xed\xb8\xae\xc0\xda\xb5\xe5")
        RemoveItem(g_itemTable.FindKey("\xb5\xf0\xbd\xba\xb8\xbb"), 1);

    int aux = 100;
    if (g_itemTable.GetItem(m_chars[tmp].GetAccessory1())->m_key == "\xb8\xe0\xc5\xbb\xb8\xb5"
        || g_itemTable.GetItem(m_chars[tmp].GetAccessory2())->m_key == "\xb8\xe0\xc5\xbb\xb8\xb5")
        aux = 66;
    int idx = CostPercent(tmp, spell, 1);
    aux = aux * idx / 100;

    if (m_chars[tmp].m_engName == "sizz" || m_chars[tmp].m_engName == "sizz2")
    {
        m_chars[tmp].m_sp1 = m_chars[tmp].m_sp1 - g_magicTable.GetMagicTypeInfo(spell)->costFire * aux / 100;
        m_chars[tmp].m_sp2 = m_chars[tmp].m_sp2 - g_magicTable.GetMagicTypeInfo(spell)->costWind * aux / 100;
        m_chars[tmp].m_sp3 = m_chars[tmp].m_sp3 - g_magicTable.GetMagicTypeInfo(spell)->costEarth * aux / 100;
        int num = 100;
        int cnt = g_session.FindCharacter("ai");
        if (g_itemTable.GetItem(m_chars[cnt].GetAccessory1())->m_key == "\xb8\xe0\xc5\xbb\xb8\xb5"
            || g_itemTable.GetItem(m_chars[cnt].GetAccessory2())->m_key == "\xb8\xe0\xc5\xbb\xb8\xb5")
            num = 66;
        int val = CostPercent(cnt, spell, 1);
        num = num * val / 100;
        m_chars[cnt].m_sp2 = m_chars[cnt].m_sp2 - g_magicTable.GetMagicTypeInfo(spell)->costWater * num / 100;
    }
    else if (m_chars[tmp].m_engName == "ai")
    {
        m_chars[tmp].m_sp1 = m_chars[tmp].m_sp1 - g_magicTable.GetMagicTypeInfo(spell)->costFire * aux / 100;
        m_chars[tmp].m_sp2 = m_chars[tmp].m_sp2 - g_magicTable.GetMagicTypeInfo(spell)->costWater * aux / 100;
        m_chars[tmp].m_sp3 = m_chars[tmp].m_sp3 - g_magicTable.GetMagicTypeInfo(spell)->costEarth * aux / 100;
        int num = 100;
        int cnt = m_vars["\xc1\xa6" "1" "\xc0\xe5\xb3\xa1"] == 0    // 제1장끝
            ? g_session.FindCharacter("sizz") : g_session.FindCharacter("sizz2");
        if (g_itemTable.GetItem(m_chars[cnt].GetAccessory1())->m_key == "\xb8\xe0\xc5\xbb\xb8\xb5"
            || g_itemTable.GetItem(m_chars[cnt].GetAccessory2())->m_key == "\xb8\xe0\xc5\xbb\xb8\xb5")
            num = 66;
        int val = CostPercent(cnt, spell, 1);
        num = num * val / 100;
        m_chars[cnt].m_sp2 = m_chars[cnt].m_sp2 - g_magicTable.GetMagicTypeInfo(spell)->costWind * num / 100;
    }
    else
        ShowError("this player is not magic man");
}

// Can party slot `slot` pay for skill `skill`? 66 % with the
// 스피리츄얼링 (Spiritual Ring) in either accessory slot, times the level
// discount.
int CSession::CanUseSkill(int slot, int skill)
{
    int tmp = m_party[slot];
    int aux = 100;
    if (g_itemTable.GetItem(m_chars[tmp].GetAccessory1())->m_key == "\xbd\xba\xc7\xc7\xb8\xae\xc3\xf2\xbe\xf3\xb8\xb5"
        || g_itemTable.GetItem(m_chars[tmp].GetAccessory2())->m_key == "\xbd\xba\xc7\xc7\xb8\xae\xc3\xf2\xbe\xf3\xb8\xb5")
        aux = 66;
    int idx = CostPercent(tmp, skill, 0);
    aux = aux * idx / 100;
    if (m_chars[tmp].m_sp1 < g_skillTable.GetSkillTypeInfo(skill)->cost[0] * aux / 100)
        return 0;
    if (m_chars[tmp].m_sp2 < g_skillTable.GetSkillTypeInfo(skill)->cost[1] * aux / 100)
        return 0;
    if (m_chars[tmp].m_sp3 < g_skillTable.GetSkillTypeInfo(skill)->cost[2] * aux / 100)
        return 0;
    return 1;
}

// Pay for skill `skill` used by party slot `slot`. Only a skill user may.
void CSession::PaySkillCost(int slot, int skill)
{
    int charId = m_party[slot];
    if (m_chars[charId].m_usesMagic == 0)
    {
        int tmp = 100;
        if (g_itemTable.GetItem(m_chars[charId].GetAccessory1())->m_key == "\xbd\xba\xc7\xc7\xb8\xae\xc3\xf2\xbe\xf3\xb8\xb5"
            || g_itemTable.GetItem(m_chars[charId].GetAccessory2())->m_key == "\xbd\xba\xc7\xc7\xb8\xae\xc3\xf2\xbe\xf3\xb8\xb5")
            tmp = 66;
        int idx = CostPercent(charId, skill, 0);
        tmp = tmp * idx / 100;
        m_chars[charId].m_sp1 = m_chars[charId].m_sp1 - g_skillTable.GetSkillTypeInfo(skill)->cost[0] * tmp / 100;
        m_chars[charId].m_sp2 = m_chars[charId].m_sp2 - g_skillTable.GetSkillTypeInfo(skill)->cost[1] * tmp / 100;
        m_chars[charId].m_sp3 = m_chars[charId].m_sp3 - g_skillTable.GetSkillTypeInfo(skill)->cost[2] * tmp / 100;
    }
    else
        ShowError("this player is not skill man");
}

// May character `charId` (a record index, not a party slot) wear
// item `item`? Only equipment categories 0 to 6; the weapon or armour
// type (Get(7)) decides per character.
int CSession::CanEquip(int charId, int item)
{
    if (g_itemTable.m_items[item]->m_type > 6)
        return 0;
    int type = g_itemTable.m_items[item]->Get(7);
    std::string& name = m_chars[charId].m_engName;
    if (name == "sizz" || name == "sizz2")
    {
        switch (g_itemTable.m_items[item]->m_type)
        {
        case 0:
            switch (type)
            {
            case 0:
                if (name == "sizz2")
                    return 1;
                break;
            case 1:
                return 1;
            case 5:
            case 10:
                if (name == "sizz")
                    return 1;
                break;
            case 12:
                if (name == "sizz2")
                    return 1;
                break;
            }
            break;
        case 2:
            switch (type)
            {
            case 0:
            case 2:
            case 3:
                return 1;
            }
            break;
        case 3:
            switch (type)
            {
            case 0:
            case 2:
                return 1;
            }
            break;
        case 4:
            switch (type)
            {
            case 0:
            case 2:
                return 1;
            }
            break;
        case 5:
            switch (type)
            {
            case 0:
            case 2:
            case 3:
                return 1;
            }
            break;
        case 6:
            switch (type)
            {
            case 0:
            case 1:
            case 3:
            case 5:
                return 1;
            }
            break;
        }
    }
    else if (name == "maria" || name == "maria2")
    {
        switch (g_itemTable.m_items[item]->m_type)
        {
        case 0:
            switch (type)
            {
            case 0:
            case 2:
            case 4:
            case 5:
                return 1;
            }
            break;
        case 1:
            return 1;
        case 2:
            switch (type)
            {
            case 0:
            case 1:
            case 2:
                return 1;
            }
            break;
        case 3:
            switch (type)
            {
            case 0:
            case 1:
            case 2:
                return 1;
            }
            break;
        case 4:
            switch (type)
            {
            case 0:
            case 1:
            case 2:
                return 1;
            }
            break;
        case 5:
            switch (type)
            {
            case 0:
            case 2:
            case 3:
                return 1;
            }
            break;
        case 6:
            switch (type)
            {
            case 0:
            case 1:
            case 3:
            case 5:
                return 1;
            }
            break;
        }
    }
    else if (name == "elluard" || name == "elluard2")
    {
        switch (g_itemTable.m_items[item]->m_type)
        {
        case 0:
            switch (type)
            {
            case 0:
            case 4:
            case 5:
            case 6:
                return 1;
            }
            break;
        case 1:
            return 1;
        case 2:
            switch (type)
            {
            case 0:
            case 1:
                return 1;
            }
            break;
        case 3:
            switch (type)
            {
            case 0:
            case 1:
                return 1;
            }
            break;
        case 4:
            switch (type)
            {
            case 0:
            case 1:
                return 1;
            }
            break;
        case 5:
            switch (type)
            {
            case 0:
            case 1:
                return 1;
            }
            break;
        case 6:
            switch (type)
            {
            case 0:
            case 1:
            case 2:
            case 4:
                return 1;
            }
            break;
        }
    }
    else if (name == "tenzi")
    {
        switch (g_itemTable.m_items[item]->m_type)
        {
        case 0:
            switch (type)
            {
            case 7:
            case 8:
            case 9:
                return 1;
            }
            break;
        case 1:
            return 1;
        case 2:
            switch (type)
            {
            case 0:
            case 1:
                return 1;
            }
            break;
        case 3:
            switch (type)
            {
            case 0:
            case 1:
                return 1;
            }
            break;
        case 4:
            switch (type)
            {
            case 0:
            case 1:
                return 1;
            }
            break;
        case 5:
            switch (type)
            {
            case 0:
            case 1:
            case 3:
                return 1;
            }
            break;
        case 6:
            switch (type)
            {
            case 0:
            case 1:
            case 2:
            case 4:
                return 1;
            }
            break;
        }
    }
    else if (name == "celine")
    {
        switch (g_itemTable.m_items[item]->m_type)
        {
        case 0:
            switch (type)
            {
            case 11:
                return 1;
            }
            break;
        case 1:
            return 1;
        case 2:
            switch (type)
            {
            case 0:
            case 2:
                return 1;
            }
            break;
        case 3:
            switch (type)
            {
            case 0:
            case 2:
                return 1;
            }
            break;
        case 4:
            switch (type)
            {
            case 0:
            case 2:
                return 1;
            }
            break;
        case 5:
            switch (type)
            {
            case 0:
            case 2:
            case 3:
                return 1;
            }
            break;
        case 6:
            switch (type)
            {
            case 0:
            case 1:
            case 3:
            case 5:
                return 1;
            }
            break;
        }
    }
    else if (name == "peach")
    {
        switch (g_itemTable.m_items[item]->m_type)
        {
        case 0:
            switch (type)
            {
            case 1:
                return 1;
            }
            break;
        case 1:
            return 1;
        case 2:
            switch (type)
            {
            case 0:
            case 2:
                return 1;
            }
            break;
        case 3:
            switch (type)
            {
            case 0:
            case 2:
                return 1;
            }
            break;
        case 4:
            switch (type)
            {
            case 0:
            case 2:
                return 1;
            }
            break;
        case 5:
            switch (type)
            {
            case 0:
            case 2:
            case 3:
                return 1;
            }
            break;
        case 6:
            switch (type)
            {
            case 0:
            case 1:
            case 3:
            case 5:
                return 1;
            }
            break;
        }
    }
    else if (name == "carrot")
    {
        switch (g_itemTable.m_items[item]->m_type)
        {
        case 0:
            switch (type)
            {
            case 1:
                return 1;
            }
            break;
        case 1:
            return 1;
        case 2:
            switch (type)
            {
            case 0:
            case 2:
                return 1;
            }
            break;
        case 3:
            switch (type)
            {
            case 0:
            case 2:
                return 1;
            }
            break;
        case 4:
            switch (type)
            {
            case 0:
            case 2:
                return 1;
            }
            break;
        case 5:
            switch (type)
            {
            case 0:
            case 2:
            case 3:
                return 1;
            }
            break;
        case 6:
            switch (type)
            {
            case 0:
            case 1:
            case 3:
            case 5:
                return 1;
            }
            break;
        }
    }
    else if (name == "kreutzer")
    {
        switch (g_itemTable.m_items[item]->m_type)
        {
        case 0:
            switch (type)
            {
            case 0:
            case 2:
            case 3:
            case 4:
            case 5:
                return 1;
            }
            break;
        case 1:
            return 1;
        case 2:
            switch (type)
            {
            case 0:
            case 1:
                return 1;
            }
            break;
        case 3:
            switch (type)
            {
            case 0:
            case 1:
                return 1;
            }
            break;
        case 4:
            switch (type)
            {
            case 0:
            case 1:
                return 1;
            }
            break;
        case 5:
            switch (type)
            {
            case 0:
            case 1:
            case 3:
                return 1;
            }
            break;
        case 6:
            switch (type)
            {
            case 0:
            case 1:
            case 2:
            case 4:
                return 1;
            }
            break;
        }
    }
    else if (name == "ai")
    {
        switch (g_itemTable.m_items[item]->m_type)
        {
        case 0:
            switch (type)
            {
            case 12:
            case 13:
                return 1;
            }
            break;
        case 1:
            switch (type)
            {
            default:
                break;
            }
            break;
        case 2:
            switch (type)
            {
            case 0:
            case 3:
                return 1;
            }
            break;
        case 3:
            switch (type)
            {
            case 0:
            case 2:
                return 1;
            }
            break;
        case 4:
            switch (type)
            {
            case 0:
            case 2:
                return 1;
            }
            break;
        case 5:
            switch (type)
            {
            case 0:
            case 2:
            case 3:
                return 1;
            }
            break;
        case 6:
            switch (type)
            {
            case 0:
            case 1:
            case 3:
            case 5:
                return 1;
            }
            break;
        }
    }
    return 0;
}

// Empty.
void CSession::EmptyHook1(int a)
{
}

void CSession::EmptyHook2(int a)
{
}

// Battle `healall`: refill every party member's points and
// clear all eight status bits. Reads the global session for the points
// but the object itself for the status calls.
void CSession::HealAll()
{
    for (int i = 0; i < g_session.m_partySize; i++)
    {
        int chr = g_session.m_party[i];
        g_session.m_chars[chr].m_hp = g_session.m_chars[chr].m_maxHp;
        g_session.m_chars[chr].m_mp = g_session.m_chars[chr].m_maxMp;
        g_session.m_chars[chr].m_sp1 = g_session.m_chars[chr].m_maxSp1;
        g_session.m_chars[chr].m_sp2 = g_session.m_chars[chr].m_maxSp2;
        g_session.m_chars[chr].m_sp3 = g_session.m_chars[chr].m_maxSp3;
        for (int j = 0; j < 8; j++)
        {
            int bit = 1 << j;
            SetStatus(&m_chars[chr], bit, 0);
        }
    }
}

// Is the character with English name `name` in the party?
int CSession::IsInParty(const std::string& name)
{
    for (int i = 0; i < m_partySize; i++)
        if (m_chars[m_party[i]].m_engName == name)
            return 1;
    return 0;
}

// Add character `charId` at the end of the party; 0 when it
// is already in it.
int CSession::JoinParty(int charId)
{
    for (int i = 0; i < m_partySize; i++)
        if (m_party[i] == charId)
            return 0;
    m_party[m_partySize] = charId;
    m_partySize++;
    RefreshPartyMember(m_partySize - 1);
    return 1;
}

// Take character `charId` out of the party (original name
// CSession::LeavePlayer, from its error strings).
void CSession::LeavePlayer(int charId)
{
    for (int i = 0; i < m_partySize; i++)
    {
        if (m_party[i] == charId)
        {
            for (int j = i; j < m_partySize - 1; j++)
                m_party[j] = m_party[j + 1];
            m_partySize--;
            if (m_partySize <= 0)
                ShowError("CSession::LeavePlayer-MinusParty");
            return;
        }
    }
    ShowError("CSession::LeavePlayer-PlayerNotFound");
    ShowError(m_chars[charId].m_engName.c_str());
}

// Swap the member in `slot` with the leader.
void CSession::SetLeader(int slot)
{
    if (slot == 0)
        return;
    int t = m_party[0];
    m_party[0] = m_party[slot];
    m_party[slot] = t;
}

// Swap the member in `slot` with the last one.
void CSession::SwapToLast(int slot)
{
    if (slot == m_partySize - 1)
        return;
    int t = m_party[m_partySize - 1];
    m_party[m_partySize - 1] = m_party[slot];
    m_party[slot] = t;
}

// Swap party slot `slot` with the slot before it.
void CSession::MoveMemberUp(int slot)
{
    if (slot == 0)
        return;
    int t = m_party[slot - 1];
    m_party[slot - 1] = m_party[slot];
    m_party[slot] = t;
}

// Swap party slot `slot` with the slot after it.
void CSession::MoveMemberDown(int slot)
{
    if (slot == m_partySize - 1)
        return;
    int t = m_party[slot + 1];
    m_party[slot + 1] = m_party[slot];
    m_party[slot] = t;
}

// Move character `id` from the party to the bench. The
// BUG-UI-001: bench overflow check tested m_partySize > 12 instead of m_benchSize against the 32-slot bench.
void CSession::WaitPlayer(int id)
{
    LeavePlayer(id);
    if (m_benchSize >= 32)
    {
        ShowError("CSession::WaitPlayer-InnPartyOverflow");
        return;
    }
    m_bench[m_benchSize] = id;
    m_benchSize++;
}

// Move character `id` from the bench back into the party.
void CSession::GetupPlayer(int id)
{
    for (int i = 0; i < m_benchSize; i++)
    {
        if (m_bench[i] == id)
        {
            for (int j = i; j < m_benchSize - 1; j++)
                m_bench[j] = m_bench[j + 1];
            m_benchSize--;
            if (m_benchSize < 0)
                ShowError("CSession::GetupPlayer-MinusInnParty");
            JoinParty(id);
            return;
        }
    }
    ShowError("CSession::GetupPlayer-PlayerNotFoundFromInn");
}

// Add `gold` to the money (no limit check on the DVD).
void CSession::AddGold(int gold)
{
    m_money += gold;
#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
    // RotP, China and the 2001 family cap the money at 999 999.
    if (m_money > 999999)
        m_money = 999999;
#endif
}

// Add `count` of item `id` and raise its diary entry to 1.
void CSession::AddItem(int id, int count)
{
    AddToInventory(id, count);
    SetDiaryItem(id, 1);
}

// Battle `dropitem`.
void CSession::DropItem(int id, int count)
{
    RemoveItem(id, count);
    if (m_inventory[id] < 0)
        ShowError("Session::dropitem-minus count");
}

// Move up to `n` of item `id` into the inn storage.
void CSession::StoreItem(int id, int n)
{
    n = m_inventory[id] < n ? m_inventory[id] : n;
    m_storage[id] += n;
    m_inventory[id] -= n;
    if (m_inventory[id] < 0)
        ShowError("Session::additembox-minus count");
}

// Move up to `n` of item `id` back out of the inn storage.
void CSession::TakeOutItem(int id, int n)
{
    n = m_storage[id] < n ? m_storage[id] : n;
    m_inventory[id] += n;
    m_storage[id] -= n;
    if (m_storage[id] < 0)
        ShowError("Session::getitembox-minus count");
}

// Battle `dropgold`; the money stops at 0.
void CSession::DropGold(int gold)
{
    m_money -= gold;
    if (m_money < 0)
    {
        m_money = 0;
        ShowError("Session::dropgold-minus count");
    }
}

// Raise item diary entry `index` to `level` and apply the
// item's upgrade block. Ids up to 6 are skipped.
void CSession::SetDiaryItem(int index, int level)
{
    if (index < 7)
        return;
    m_itemDiary[index] = m_itemDiary[index] < level ? level : m_itemDiary[index];
    g_itemTable.ApplyLevel(index, level);
}

// Raise monster diary entry `index` to `value`.
void CSession::SetDiaryMonster(int index, int value)
{
    m_monsterDiary[index] = m_monsterDiary[index] < value ? value : m_monsterDiary[index];
}

void CSession::MarkDiary1247C(int index)
{
    m_diary1247C[index] = 1;
}

void CSession::MarkDiary1287C(int index)
{
    m_diary1287C[index] = 1;
}

// Raise diary scrap `index` to at least `level`.
void CSession::SetScrap(int index, int level)
{
    m_scrapDiary[index] = m_scrapDiary[index] < level ? level : m_scrapDiary[index];
}

// The id of the item with key `key`, or -1 with two error
// boxes (the message, then the key).
int CSession::FindItem(std::string key)
{
    for (int i = 0; i < g_itemTable.GetCount(); i++)
        if (key == g_itemTable.m_items[i]->m_key)
            return i;
    ShowError("Invalid Item Name");
    ShowError(key.c_str());
    return -1;
}

// The slot of the enemy named `name` that has a battle
// object, or -1.
int CSession::FindEnemy(std::string name)
{
    for (int i = 0; i < 6; i++)
        if (name == m_enemies[i].m_name && m_enemies[i].m_battleObj)
            return i;
#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
    // RotP, China and the 2001 family show the same two error boxes as FindItem
    // ("Invalid Enemy Name", then the key), then return -1.
    ShowError("Invalid Enemy Name");
    ShowError(name.c_str());
#endif
    return -1;
}

// The battle object of fighter (index, isPlayer).
CBattleActor* CSession::GetBattleObject(int index, int isPlayer)
{
    if (isPlayer)
        return m_chars[m_party[index]].m_battleObj;
    else
        return m_enemies[index].m_battleObj;
}

// The battle object of the fighter called `name`: the party
// (by English name) first, then the enemies; NULL if none.
CBattleActor* CSession::FindBattleObject(std::string name)
{
    int i;
    for (i = 0; i < m_partySize; i++)
        if (name == m_chars[m_party[i]].m_engName && m_chars[m_party[i]].m_battleObj)
            return m_chars[m_party[i]].m_battleObj;
    for (i = 0; i < 6; i++)
        if (name == m_enemies[i].m_name && m_enemies[i].m_battleObj)
            return m_enemies[i].m_battleObj;
    return 0;
}

// The battle object of party slot `slot`.
CBattleActor* CSession::PartyBattleObj(int slot)
{
    int id = m_party[slot];
    return m_chars[id].m_battleObj;
}

// The battle event flags the scripts test.
void CSession::SetTurnFlag(std::string name, int n)
{
    char buf[20];
    sprintf(buf, "%d", n);
    std::string key("__turn");
    key += name;
    key += buf;
    m_eventFlags[key] = 1;
}

void CSession::SetDeathFlag(std::string name)
{
    std::string key("__death");
    key += name;
    m_eventFlags[key] = 1;
}

void CSession::SetMagicAttackFlag(std::string a, std::string b)
{
    std::string key("__magicattack");
    key += a;
    key += b;
    m_eventFlags[key] = 1;
}

void CSession::SetSkillAttackFlag(std::string a, std::string b)
{
    std::string key("__skillattack");
    key += a;
    key += b;
    m_eventFlags[key] = 1;
}

void CSession::SetEquipUseFlag(std::string a, std::string b)
{
    std::string key("__equipuse");
    key += a;
    key += b;
    m_eventFlags[key] = 1;
    key = "__equiprelease";
    key += a;
    key += b;
    m_eventFlags[key] = 0;
}

void CSession::SetEquipReleaseFlag(std::string a, std::string b)
{
    std::string key("__equiprelease");
    key += a;
    key += b;
    m_eventFlags[key] = 1;
    key = "__equipuse";
    key += a;
    key += b;
    m_eventFlags[key] = 0;
}

void CSession::SetItemUseFlag(std::string a, std::string b)
{
    std::string key("__itemuse");
    key += a;
    key += b;
    m_eventFlags[key] = 1;
}

void CSession::SetItemAttackFlag(std::string a, std::string b)
{
    std::string key("__itemattack");
    key += a;
    key += b;
    m_eventFlags[key] = 1;
}

// The status
// names, index 0 for no status and i + 1 for status bit i.
std::string g_statusNames[9] =
{
    "NOTHING", "POISON1", "POISON2", "POISON3", "PANIC",
    "CURSE", "STONE", "UNDEAD", "DYING"
};

void CSession::SetConditionFlags(const std::string& name, int status, int only)
{
    int tmp = 1;
    int i;
    int start = 0;
    if (only)
        start = only - 1;
    for (i = start; i < 8; i++)
    {
        if (status & (1 << i))
        {
            std::string key("__condition");
            key += name;
            key += g_statusNames[i + 1];
            m_eventFlags[key] = 1;
            tmp = 0;
            if (only)
                break;
        }
    }
    if (tmp)
    {
        std::string key("__condition");
        key += name;
        key += g_statusNames[0];
        m_eventFlags[key] = 1;
    }
}

void CSession::ShowEnemyStatus(CEnemyRecord* e, int only)
{
    std::string name = e->m_name;
    int status = e->m_status;
    SetConditionFlags(name, status, only);
}

void CSession::ShowCharStatus(CCharRecord* c, int only)
{
    std::string name = c->m_engName;
    int status = c->m_status;
    SetConditionFlags(name, status, only);
}

int CSession::HasCharStatus(CCharRecord* c, int mask)
{
    return (c->m_status & mask) != 0;
}

int CSession::HasEnemyStatus(CEnemyRecord* e, int mask)
{
    return (e->m_status & mask) != 0;
}

// Switch status bit `bit` of character c on (on != 0) or off
// The gas mask (방독면) keeps the poisons
// away and the headphones (헤드폰) or the circlet (안정의서클릿) keep
// PANIC away; all three are tested in the slot at +0x7F0. Switching DYING
// off on a fallen fighter (state 0x272B) brings it back with 1 HP when
// fewer than four fighters stand.
void CSession::SetStatus(CCharRecord* c, int bit, int on)
{
    int sound;
    if (on)
    {
        if (bit == 1 || bit == 2 || bit == 4)
        {
            if (g_itemTable.GetItem(c->GetEquip7F0())->m_key == "\xb9\xe6\xb5\xb6\xb8\xe9")
                return;
        }
        if (bit == 8)
        {
            if (g_itemTable.GetItem(c->GetEquip7F0())->m_key == "\xc7\xec\xb5\xe5\xc6\xf9"
             || g_itemTable.GetItem(c->GetEquip7F0())->m_key == "\xbe\xc8\xc1\xa4\xc0\xc7\xbc\xad\xc5\xac\xb8\xb4")
                return;
        }
    }
    if (c->m_battleObj)
    {
        if (on)
        {
            if (bit == 0x20)
            {
                c->m_battleObj->Message(0, 0x274A, 0, 0, 0);
                c->m_battleObj->SpawnEffect(0xE2);
            }
            else if (bit == 0x80 && c->m_battleObj->m_state != 0x2718)
            {
                c->m_battleObj->Message(0, 0x2739, 0, 0, 0);
                c->m_hp = 0;
            }
        }
        else if (bit == 0x80 && c->m_battleObj->m_state == 0x272B)
        {
            int count = g_gameFrame->GetWorld()->m_party13C.size();
            if (count <= 3)
            {
                c->m_status = 0;
                c->m_hp = 1;
                c->m_battleObj->ChangeState(0x271E);
                g_gameFrame->GetWorld()->m_party13C.push_back((CBattlePlayer*)c->m_battleObj);
            }
        }
    }
    else if (on)
    {
        if (bit == 0x80)
        {
            c->m_hp = 0;
            c->m_mp = 0;
        }
    }
    else if (bit == 0x80)
    {
        c->m_status = 0;
        if (c->m_hp <= 0)
            c->m_hp = 1;
    }
    if (on)
        c->m_status |= bit;
    else
    {
        switch (bit)
        {
        case 2:
            {
                int mask = 3;
                c->m_status &= ~mask;
            }
            break;
        case 4:
            {
                int mask = 7;
                c->m_status &= ~mask;
            }
            break;
        default:
            c->m_status &= ~bit;
            break;
        }
    }
    sound = 0;
    switch (bit)
    {
    case 1:
        sound = 1;
        if (on)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xbb\xf3\xc5\xc2\xc0\xcc\xbb\xf3 _\xb5\xb6" "1.wav");
#else
            PlayWave("statiisa _dk1.wav");
#endif
        break;
    case 2:
        sound = 2;
        if (on)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xbb\xf3\xc5\xc2\xc0\xcc\xbb\xf3_\xb5\xb6" "23.wav");
#else
            PlayWave("statiisa_dk23.wav");
#endif
        break;
    case 4:
        sound = 3;
        if (on)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xbb\xf3\xc5\xc2\xc0\xcc\xbb\xf3_\xb5\xb6" "23.wav");
#else
            PlayWave("statiisa_dk23.wav");
#endif
        break;
    case 8:
        sound = 4;
        if (on)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xbb\xf3\xc5\xc2\xc0\xcc\xbb\xf3_\xbe\xcf\xc8\xe6.wav");
#else
            PlayWave("statiisa_amju.wav");
#endif
        break;
    case 0x10:
        sound = 5;
        if (on)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xbb\xf3\xc5\xc2\xc0\xcc\xbb\xf3_\xc0\xfa\xc1\xd6.wav");
#else
            PlayWave("statiisa_juju.wav");
#endif
        break;
    case 0x20:
        sound = 6;
        if (on)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xbb\xf3\xc5\xc2\xc0\xcc\xbb\xf3_\xbc\xae\xc8\xad.wav");
#else
            PlayWave("statiisa_stha.wav");
#endif
        break;
    case 0x40:
        sound = 7;
        if (on)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xbb\xf3\xc5\xc2\xc0\xcc\xbb\xf3_\xbe\xf0\xb5\xa5\xb5\xe5.wav");
#else
            PlayWave("statiisa_andede.wav");
#endif
        break;
    case 0x80:
        sound = 8;
        break;
    }
    ShowCharStatus(c, sound);
}

// The same for enemy record e. Enemies of element 8 cannot
// be poisoned.
void CSession::SetEnemyStatus(CEnemyRecord* e, int bit, int on)
{
    int sound;
    if (e->m_battleObj)
    {
        if (on && bit == 0x20)
        {
            if (e->m_battleObj->m_state != 0x2718)
                e->m_battleObj->Message(0, 0x274A, 0, 0, 0);
            e->m_battleObj->SpawnEffect(0xE2);
        }
        else if (on && bit == 0x80 && e->m_battleObj->m_state != 0x2718)
        {
            e->m_battleObj->Message(0, 0x2739, 0, 0, 0);
            e->m_hp = 0;
        }
    }
    if (on)
    {
        switch (bit)
        {
        case 1:
        case 2:
        case 4:
            if (e->m_element == 8)
                return;
        }
    }
    if (on)
        e->m_status |= bit;
    else
        e->m_status &= ~bit;
    sound = 0;
    switch (bit)
    {
    case 1:
        sound = 1;
        if (on)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xbb\xf3\xc5\xc2\xc0\xcc\xbb\xf3 _\xb5\xb6" "1.wav");
#else
            PlayWave("statiisa _dk1.wav");
#endif
        break;
    case 2:
        sound = 2;
        if (on)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xbb\xf3\xc5\xc2\xc0\xcc\xbb\xf3_\xb5\xb6" "23.wav");
#else
            PlayWave("statiisa_dk23.wav");
#endif
        break;
    case 4:
        sound = 3;
        if (on)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xbb\xf3\xc5\xc2\xc0\xcc\xbb\xf3_\xb5\xb6" "23.wav");
#else
            PlayWave("statiisa_dk23.wav");
#endif
        break;
    case 8:
        sound = 4;
        if (on)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xbb\xf3\xc5\xc2\xc0\xcc\xbb\xf3_\xbe\xcf\xc8\xe6.wav");
#else
            PlayWave("statiisa_amju.wav");
#endif
        break;
    case 0x10:
        sound = 5;
        if (on)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xbb\xf3\xc5\xc2\xc0\xcc\xbb\xf3_\xc0\xfa\xc1\xd6.wav");
#else
            PlayWave("statiisa_juju.wav");
#endif
        break;
    case 0x20:
        sound = 6;
        if (on)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xbb\xf3\xc5\xc2\xc0\xcc\xbb\xf3_\xbc\xae\xc8\xad.wav");
#else
            PlayWave("statiisa_stha.wav");
#endif
        break;
    case 0x40:
        sound = 7;
        if (on)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xbb\xf3\xc5\xc2\xc0\xcc\xbb\xf3_\xbe\xf0\xb5\xa5\xb5\xe5.wav");
#else
            PlayWave("statiisa_andede.wav");
#endif
        break;
    case 0x80:
        sound = 8;
        break;
    }
    ShowEnemyStatus(e, sound);
}

int CSession::HasWeapon(int slot)
{
    int id = m_party[slot];
    int who = 1;
    if (m_chars[id].m_weapon == 2)
        who = 0;
    return who;
}

// One melee swing of fighter (index, isPlayer) at the target
// of its battle object.
void CSession::Swing(int index, int isPlayer, float scale)
{
    CBattleActor* self = 0;
    if (isPlayer)
    {
        int chr = m_party[index];
        self = m_chars[chr].m_battleObj;
        CBattleActor* cur = self->m_target;
        if (cur)
        {
            if (cur->m_hasIllusion)
            {
                int damage = AttackPower(index, isPlayer);
                cur->Message(self, 0x2712, damage, 0, 0);
                if (cur->m_state != 0x2723 && cur->m_state != 0x2724)
                    cur->ShowDamage(damage, cur->m_isParty, 0, 0, 0, 0, 0);
                return;
            }
            if (cur->m_state == 0x272B)
                return;
        }
        else
            return;
        int no = cur->m_slot;
        int num = cur->m_isParty;
        float reach = AttackReach(index, isPlayer);
        float dist = cur->Distance2d(self->m_pos.x, self->m_pos.z);
        if (reach * scale > dist && cur->m_hitImmuneTicks == 0)
        {
            if (cur->m_isParty)
                PlayerHitPlayer(index, cur->m_slot);
            else
                PlayerHitEnemy(index, cur->m_slot);
        }
        else
            self->Message(0, 0x273F, 0, 0, 0);
        int w = m_chars[m_party[index]].GetWeapon();
        if (num)
            SetItemAttackFlag(m_chars[m_party[no]].m_engName, g_itemTable.m_items[w]->m_key);
        else
            SetItemAttackFlag(m_enemies[no].m_name, g_itemTable.m_items[w]->m_key);
    }
    else
    {
        self = m_enemies[index].m_battleObj;
        CBattleActor* target = self->m_target;
        if (target)
        {
            if (target->m_hasIllusion)
            {
                int damage = AttackPower(index, isPlayer);
                target->Message(self, 0x2712, damage, 0, 0);
                if (target->m_state != 0x2723 && target->m_state != 0x2724)
                    target->ShowDamage(damage, target->m_isParty, 0, 0, 0, 0, 0);
                return;
            }
            if (target->m_1BC)
            {
                int damage = AttackPower(index, isPlayer);
                target->Message(self, 0x2712, damage, 0, 0);
                if (target->m_state != 0x2723 && target->m_state != 0x2724)
                    target->ShowDamage(damage, target->m_isParty, 0, 0, 0, 0, 0);
                return;
            }
            if (target->m_state == 0x272B)
                return;
        }
        else
            return;
        float reach = AttackReach(index, isPlayer);
        float dist = self->Distance2d(target->m_pos.x, target->m_pos.z);
        if (reach * scale > dist && target->m_hitImmuneTicks == 0)
        {
            if (target->m_isParty)
                EnemyHitPlayer(index, target->m_slot);
            else
                EnemyHitEnemy(index, target->m_slot);
        }
        else
            self->Message(0, 0x273F, 0, 0, 0);
    }
}

// Party member `src` hits enemy `dst` with its weapon
void CSession::PlayerHitEnemy(int src, int dst)
{
    int res = m_party[src];
    CBattlePlayer* self = (CBattlePlayer*)m_chars[res].m_battleObj;
    CBattleActor* tmp = m_enemies[dst].m_battleObj;
    int type = g_itemTable.GetItem(m_chars[res].GetWeapon())->Get(9);
    int st = m_enemies[dst].m_status;
    m_hitResult = HitTest(src, 1, dst, 0);
    if (m_hitResult)
    {
        int idx = MeleeDamage(src, 1, dst, 0);
        if (self->m_attackSub == 2)
        {
            idx = idx / 2;
            if (idx == 0)
                idx = 1;
            if (Rand(3))
                m_hitResult = 1;
        }
        if (m_hitResult == 2)
        {
            m_chars[res].m_gauge = 0;
            self->Message(0, 0x2740, 0, 0, 0);
        }
        int split = 0;
        int aux = 0;
        int pctB = 1;
        if (g_itemTable.GetItem(m_chars[m_party[src]].GetWeapon())->m_key == "\xc1\xfd\xc7\xe0\xc0\xce\xc0\xc7\xb0\xcb"  /* 집행인의검 */)
        {
            aux = 80;
            pctB = 20;
            split = 1;
            tmp->Message(self, 0x274D, idx * aux / 100, idx * pctB / 100, 0);
        }
        else if (g_itemTable.GetItem(m_chars[m_party[src]].GetWeapon())->m_key == "\xc1\xf8\xbe\xd0\xba\xc0"  /* 진압봉 */)
        {
            aux = 0;
            pctB = 100;
            split = 1;
            tmp->Message(self, 0x274D, idx * aux / 100, idx * pctB / 100, 0);
        }
        else if (g_itemTable.GetItem(m_chars[m_party[src]].GetWeapon())->m_key == "\xc5\xd7\xc0\xcf\xc7\xce"  /* 테일핑 */)
        {
            if (!IsBoss(dst))
            {
                tmp->Message(self, 0x2712, idx, self->m_attackSub, self->m_hitKind);
                tmp->Message(0, 0x2739, 0, 0, 0);
            }
            else
                tmp->Message(self, 0x2712, idx, self->m_attackSub, self->m_hitKind);
        }
        else if (g_itemTable.GetItem(m_chars[m_party[src]].GetWeapon())->m_key == "\xba\xea\xb7\xb9\xc0\xcc\xc5\xa9\xba\xed\xb7\xb9\xc0\xcc\xb5\xe5"  /* 브레이크블레이드 */)
            tmp->Message(self, 0x2712, idx, 3, self->m_hitKind);
        else
            tmp->Message(self, 0x2712, idx, self->m_attackSub, self->m_hitKind);
        if (tmp->m_state != 0x2723 && tmp->m_state != 0x2724)
        {
            if (g_itemTable.GetItem(m_chars[m_party[src]].GetWeapon())->m_key == "\xc6\xae\xb8\xae\xc7\xc3\xb4\xeb\xb0\xc5"  /* 트리플대거 */)
            {
            tmp->ShowDamage(idx * 33 / 100, 0, 0, 0, 0, 0, 0);
            tmp->ShowDamage(idx * 30 / 100, 0, 0, 0, 0, -4, 2);
            tmp->ShowDamage(idx * 30 / 100, 0, 0, 0, 0, 4, 2);
            }
            else if (g_itemTable.GetItem(m_chars[m_party[src]].GetWeapon())->m_key == "\xbe\xc6\xc8\xa9\xb2\xbf\xb8\xae\xb0\xed\xbe\xe7\xc0\xcc"  /* 아홉꼬리고양이 */)
            {
            tmp->ShowDamage(idx * 9 / 100, 0, 0, 0, 0, -6, 8);
            tmp->ShowDamage(idx * 10 / 100, 0, 0, 0, 0, -6, 6);
            tmp->ShowDamage(idx * 11 / 100, 0, 0, 0, 0, -5, 4);
            tmp->ShowDamage(idx * 13 / 100, 0, 0, 0, 0, -3, 2);
            tmp->ShowDamage(idx * 14 / 100, 0, 0, 0, 0, 0, 0);
            tmp->ShowDamage(idx * 13 / 100, 0, 0, 0, 0, 3, 2);
            tmp->ShowDamage(idx * 11 / 100, 0, 0, 0, 0, 5, 4);
            tmp->ShowDamage(idx * 10 / 100, 0, 0, 0, 0, 6, 6);
            tmp->ShowDamage(idx * 9 / 100, 0, 0, 0, 0, 6, 8);
            }
            else
                tmp->ShowDamage(idx, 0, 0, 0, 0, 0, 0);
            if (g_itemTable.GetItem(m_chars[m_party[src]].GetWeapon())->m_key == "\xbf\xe4\xb8\xa3\xb9\xae\xb0\xa3\xb5\xe5"  /* 요르문간드 */)
            {
                if (Rand(3) == 0)
                    SetEnemyStatus(&m_enemies[dst], 0x20, 1);
            }
            else if (g_itemTable.GetItem(m_chars[m_party[src]].GetWeapon())->m_key == "\xbd\xba\xc5\xcf\xb0\xc7"  /* 스턴건 */)
                tmp->ChangeState(0x2717);
            else if (g_itemTable.GetItem(m_chars[m_party[src]].GetWeapon())->m_key == "\xbd\xba\xc6\xae\xb7\xce\xc6\xc7\xb5\xe5"  /* 스트로판드 */)
                SetEnemyStatus(&m_enemies[dst], 1, 1);
            if (g_itemTable.GetItem(m_chars[m_party[src]].GetNeck())->m_key == "\xbd\xba\xc5\xe7"  /* 스톨 */)
            {
                if (m_enemies[dst].m_element == 6)
                {
                    m_chars[m_party[src]].m_hp += idx / 10;
                    if (m_chars[m_party[src]].m_hp > m_chars[m_party[src]].m_maxHp)
                        m_chars[m_party[src]].m_hp = m_chars[m_party[src]].m_maxHp;
                }
            }
            else if (g_itemTable.GetItem(m_chars[m_party[src]].GetNeck())->m_key == "\xc8\xed\xc7\xf7\xb1\xcd\xc0\xc7\xb8\xc1\xc5\xe4"  /* 흡혈귀의망토 */)
            {
                if (m_enemies[dst].m_aiType == 3 || m_enemies[dst].m_aiType == 2)
                {
                    m_chars[m_party[src]].m_hp += idx / 10;
                    if (m_chars[m_party[src]].m_hp > m_chars[m_party[src]].m_maxHp)
                        m_chars[m_party[src]].m_hp = m_chars[m_party[src]].m_maxHp;
                }
            }
        }
        if (g_itemTable.GetItem(m_chars[m_party[src]].GetWeapon())->m_key == "\xbd\xba\xc5\xe6\xb4\xeb\xb0\xc5"  /* 스톤대거 */)
            tmp->SpawnEffect(0x3FB);
        else if (g_itemTable.GetItem(m_chars[m_party[src]].GetWeapon())->m_key == "\xb9\xa6\xb8\xa3\xb4\xd2"  /* 묘르닐 */)
            tmp->SpawnEffect(0x3FB);
        else if (g_itemTable.GetItem(m_chars[m_party[src]].GetWeapon())->m_key == "\xb9\xdf\xb9\xb6"  /* 발뭉 */)
            tmp->SpawnEffect(0x108);
        else if (g_itemTable.GetItem(m_chars[m_party[src]].GetWeapon())->m_key == "\xb7\xb9\xb9\xd9\xc6\xbe"  /* 레바틴 */)
            tmp->SpawnEffect(0x3FA);
        else if (g_itemTable.GetItem(m_chars[m_party[src]].GetWeapon())->m_key == "\xc6\xad\xc5\xac\xb7\xb9\xc6\xbc"  /* 튱클레티 */)
        {
            if (Rand(10) == 0)
                SetEnemyStatus(&m_enemies[dst], 2, 1);
        }
        else if (g_itemTable.GetItem(m_chars[m_party[src]].GetWeapon())->m_key == "\xc5\xac\xb8\xae\xb9\xf6"  /* 클리버 */)
        {
            m_chars[res].m_hp += idx * 10 / 100;
            if (m_chars[res].m_hp > m_chars[res].m_maxHp)
                m_chars[res].m_hp = m_chars[res].m_maxHp;
        }
        // BUG-SESSION-005: use the shipped item.txt key 보병용해머 across all builds (2001 family misspelled it as 보형용해머).
        else if (g_itemTable.GetItem(m_chars[m_party[src]].GetWeapon())->m_key == "\xba\xb8\xba\xb4\xbf\xeb\xc7\xd8\xb8\xd3"  /* 보병용해머 */)
        {
            if (m_enemies[dst].m_bp < m_enemies[dst].m_maxBp / 2 && Rand(5) == 0)
                m_enemies[dst].m_bp = 0;
        }
        else if (g_itemTable.GetItem(m_chars[m_party[src]].GetWeapon())->m_key == "\xbf\xf6\xb8\xde\xc0\xcc\xbd\xba"  /* 워메이스 */)
        {
            if (m_enemies[dst].m_bp >= idx / 2)
                m_enemies[dst].m_bp -= idx / 2;
        }
        else if (g_itemTable.GetItem(m_chars[m_party[src]].GetWeapon())->m_key == "\xb7\xa6\xc3\xc4\xb7\xce\xc1\xee"  /* 랩쳐로즈 */)
            SetEnemyStatus(&m_enemies[dst], 1, 1);
        else if (g_itemTable.GetItem(m_chars[m_party[src]].GetWeapon())->m_key == "\xc0\xce\xb5\xf0\xbe\xf0\xc7\xc7\xbd\xba\xc6\xae\xb8\xde\xc0\xcc\xbd\xba"  /* 인디언피스트메이스 */)
        {
            if (Rand(3) == 0)
                m_enemies[dst].m_battleObj->ChangeState(0x2717);
        }
        if (IsSplashWeapon(m_chars[res].m_weapon))
        {
            float reach = AttackReach(src, 1);
            for (int i = 0; i < 6; i++)
            {
                if (m_enemies[i].m_battleObj && dst != i)
                {
                    float dist = self->Distance2d(m_enemies[i].m_battleObj->m_pos.x, m_enemies[i].m_battleObj->m_pos.z);
                    if (reach > dist)
                    {
                        // BUG-SESSION-004: splash victims take a roll against the main target and show its damage.
                        int splash = MeleeDamage(src, 1, i, 0) * 2 / 3;
                        if (split)
                            m_enemies[i].m_battleObj->Message(self, 0x274D, splash * aux / 100, splash * pctB / 100, 0);
                        else
                            m_enemies[i].m_battleObj->Message(self, 0x2712, splash, self->m_attackSub, self->m_hitKind);
                        if (m_enemies[i].m_battleObj->m_state != 0x2723 && m_enemies[i].m_battleObj->m_state != 0x2724)
                            m_enemies[i].m_battleObj->ShowDamage(splash, 0, 0, 0, 0, 0, 0);
                    }
                }
            }
        }
        if (type == 5 && (st & 0x40))
            tmp->Message(0, 0x2739, 0, 0, 0);
    }
    else
        self->Message(0, 0x273F, 0, 0, 0);
}

// Party member `src` hits party member `dst` with its weapon
// (a confused member).
void CSession::PlayerHitPlayer(int src, int dst)
{
    int id = m_party[src];
    int tid = m_party[dst];
    CBattlePlayer* me = (CBattlePlayer*)m_chars[id].m_battleObj;
    CBattleActor* tmp = m_chars[tid].m_battleObj;
    int type = g_itemTable.GetItem(m_chars[id].GetWeapon())->Get(9);
    int num = m_chars[tid].m_status;
    m_hitResult = HitTest(src, 1, dst, 1);
    if (m_hitResult)
    {
        int idx = MeleeDamage(src, 1, dst, 1);
        if (me->m_attackSub == 2)
        {
            idx = idx / 2;
            if (idx == 0)
                idx = 1;
            if (Rand(3))
                m_hitResult = 1;
        }
        if (m_hitResult == 2)
        {
            m_chars[id].m_gauge = 0;
            me->Message(0, 0x2740, 0, 0, 0);
        }
        int split = 0;
        int aux = 0;
        int pctB = 1;
        if (g_itemTable.GetItem(m_chars[m_party[src]].GetWeapon())->m_key == "\xc1\xfd\xc7\xe0\xc0\xce\xc0\xc7\xb0\xcb"  /* 집행인의검 */)
        {
            aux = 80;
            pctB = 20;
            split = 1;
            tmp->Message(me, 0x274D, idx * aux / 100, idx * pctB / 100, 0);
        }
        else
            tmp->Message(me, 0x2712, idx, me->m_attackSub, me->m_hitKind);
        if (tmp->m_state != 0x2723 && tmp->m_state != 0x2724)
        {
            if (g_itemTable.GetItem(m_chars[m_party[src]].GetWeapon())->m_key == "\xc6\xae\xb8\xae\xc7\xc3\xb4\xeb\xb0\xc5"  /* 트리플대거 */)
            {
                tmp->ShowDamage(idx * 33 / 100, 0, 0, 0, 0, 0, 0);
                tmp->ShowDamage(idx * 30 / 100, 0, 0, 0, 0, -4, 2);
                tmp->ShowDamage(idx * 30 / 100, 0, 0, 0, 0, 4, 2);
            }
            else
                tmp->ShowDamage(idx, 1, 0, 0, 0, 0, 0);
        }
        if (type == 5 && (num & 0x40))
            tmp->Message(0, 0x2739, 0, 0, 0);
    }
    else
        me->Message(0, 0x273F, 0, 0, 0);
}

// Empty.
void CSession::EmptyHook3(int a)
{
}

void CSession::EmptyHook4(int a)
{
}

// Enemy `src` hits enemy `dst` (a confused enemy).
void CSession::EnemyHitEnemy(int src, int dst)
{
    CBattleActor* self = m_enemies[src].m_battleObj;
    CBattleActor* tmp = m_enemies[dst].m_battleObj;
    m_hitResult = HitTest(src, 0, dst, 0);
    if (m_hitResult)
    {
        int damage = MeleeDamage(src, 0, dst, 0);
        tmp->Message(self, 0x2712, damage, 0, self->m_hitKind);
        if (tmp->m_state != 0x2723 && tmp->m_state != 0x2724)
            tmp->ShowDamage(damage, tmp->m_isParty, 0, 0, 0, 0, 0);
        if (m_hitResult == 2)
            self->Message(0, 0x2740, 0, 0, 0);
    }
    else
        self->Message(0, 0x273F, 0, 0, 0);
}

// An enemy's melee hit on a party member. The weapon, body armour, feet and shield effects are
// tested by item key.
void CSession::EnemyHitPlayer(int src, int dst)
{
    int slot = m_party[dst];
    CBattleActor* self = m_enemies[src].m_battleObj;
    CBattleActor* idx = m_chars[slot].m_battleObj;
    int tmp = m_enemies[src].m_element;
    DWORD state = m_chars[slot].m_status;
    m_hitResult = HitTest(src, 0, dst, 1);
    if (m_hitResult)
    {
        int damage = MeleeDamage(src, 0, dst, 1);
        if (g_itemTable.GetItem(m_chars[m_party[dst]].GetWeapon())->m_key == "\xbc\xd2\xb5\xe5\xba\xea\xb7\xb9\xc0\xcc\xc4\xbf" && Rand(3) == 0)
        {
            // 소드브레이커: parry, turn to the attacker and gain gauge.
            if (self)
            {
                idx->m_target = self;
                idx->FaceTo(self->m_pos.x, self->m_pos.z);
                idx->m_rot.y += Rand(80) - 40;
            }
            idx->m_hitStop = 10;
            idx->m_hitImmuneTicks = 1;
            AddGauge(dst, 20);
            idx->ChangeState(0x2724);
            self->Message(idx, 0x2714, 0, 0, 0);
        }
        else
        {
            idx->Message(self, 0x2712, damage, 0, self->m_hitKind);
            if (idx->m_state != 0x2723 && idx->m_state != 0x2724)
            {
                idx->ShowDamage(damage, idx->m_isParty, 0, 0, 0, 0, 0);
                if (g_itemTable.GetItem(m_chars[slot].GetBody())->m_key == "\xb8\xae\xc7\xc3\xb7\xba\xbc\xad")
                {
                    // 리플렉서: 20 % goes back to the attacker.
                    self->Message(idx, 0x2712, damage * 20 / 100, 0, self->m_hitKind);
                    if (self->m_state != 0x2723 && self->m_state != 0x2724)
                        self->ShowDamage(damage * 20 / 100, self->m_isParty, 0, 0, 0, 0, 0);
                }
                else if (g_itemTable.GetItem(m_chars[slot].GetBody())->m_key == "\xbe\xc6\xb4\xe4\xc5\xcd\xba\xed\xbe\xc6\xb8\xd3")
                {
                    // 아답터블아머: DEF and BAR grow with each hit, capped.
                    m_vars["__\xbe\xc6\xb4\xe4\xc5\xcd\xba\xed\xbe\xc6\xb8\xd3" "DEF"] += 3;
                    m_vars["__\xbe\xc6\xb4\xe4\xc5\xcd\xba\xed\xbe\xc6\xb8\xd3" "BAR"] += 3;
                    if (g_itemTable.GetItem(m_chars[slot].GetBody())->Get(1) + m_vars["__\xbe\xc6\xb4\xe4\xc5\xcd\xba\xed\xbe\xc6\xb8\xd3" "DEF"] / 10 > 400)
                        m_vars["__\xbe\xc6\xb4\xe4\xc5\xcd\xba\xed\xbe\xc6\xb8\xd3" "DEF"] = (400 - g_itemTable.GetItem(m_chars[slot].GetBody())->Get(1)) * 10;
                    // BUG-BATTLE-002: the adaptable-armour barrier cap tests the wrong stat.
                    if (g_itemTable.GetItem(m_chars[m_party[dst]].GetBody())->Get(6) + m_vars["__\xbe\xc6\xb4\xe4\xc5\xcd\xba\xed\xbe\xc6\xb8\xd3" "BAR"] / 10 > 200)
                        m_vars["__\xbe\xc6\xb4\xe4\xc5\xcd\xba\xed\xbe\xc6\xb8\xd3" "BAR"] = (200 - g_itemTable.GetItem(m_chars[slot].GetBody())->Get(6)) * 10;
                    m_chars[slot].UpdateStats();
                }
                else if (g_itemTable.GetItem(m_chars[slot].GetBody())->m_key == "\xbf\xac\xc0\xa7\xb0\xa9")
                {
                    // 연위갑: the full damage goes back to the attacker.
                    self->Message(idx, 0x2712, damage, 0, self->m_hitKind);
                    if (self->m_state != 0x2723 && self->m_state != 0x2724)
                        self->ShowDamage(damage, self->m_isParty, 0, 0, 0, 0, 0);
                }
                // 본게이터: curses an enemy of #type 2 or 3.
                if (g_itemTable.GetItem(m_chars[m_party[dst]].GetEquip7F4())->m_key == "\xba\xbb\xb0\xd4\xc0\xcc\xc5\xcd"
                    && (m_enemies[src].m_aiType == 2 || m_enemies[src].m_aiType == 3))
                    SetEnemyStatus(&m_enemies[src], 0x10, 1);
            }
            else
            {
                // 포이즌가드: a guarded hit poisons the attacker.
                if (g_itemTable.GetItem(m_chars[m_party[dst]].GetShield())->m_key == "\xc6\xf7\xc0\xcc\xc1\xf0\xb0\xa1\xb5\xe5"
                    && m_enemies[src].m_aiType != 5 && m_enemies[src].m_aiType != 4)
                    SetEnemyStatus(&m_enemies[src], 2, 1);
            }
            if (m_hitResult == 2)
                self->Message(0, 0x2740, 0, 0, 0);
        }
        // A holy attacker against an undead target.
        if (tmp == 5 && (state & 0x40))
            idx->Message(0, 0x2739, 0, 0, 0);
    }
    else
        self->Message(0, 0x273F, 0, 0, 0);
}

// Empty.
void CSession::EmptyHook5(int a)
{
}

void CSession::EmptyHook6(int a)
{
}

// The element table. Rows are the attack
// element, columns the defence element; 0 (none) and 8 (iron) attacks
// pass the damage through.
int CSession::ElementDamage(int damage, int atkElement, int defElement)
{
    int result = damage;
    switch (atkElement)
    {
    case 0:
        result = damage;
        break;
    case 8:
        result = damage;
        break;
    case 1:
        switch (defElement)
        {
        case 0:
            result = damage * 100 / 100;
            break;
        case 1:
            result = damage * 10 / 100;
            break;
        case 2:
            result = damage * 100 / 100;
            break;
        case 3:
            result = damage * 200 / 100;
            break;
        case 4:
            result = damage * 50 / 100;
            break;
        case 5:
            result = damage * 50 / 100;
            break;
        case 6:
            result = damage * 50 / 100;
            break;
        case 7:
            result = damage * 100 / 100;
            break;
        case 8:
            result = damage * 50 / 100;
            break;
        }
        break;
    case 2:
        switch (defElement)
        {
        case 0:
            result = damage * 100 / 100;
            break;
        case 1:
            result = damage * 100 / 100;
            break;
        case 2:
            result = damage * 100 / 100;
            break;
        case 3:
            result = damage * 50 / 100;
            break;
        case 4:
            result = damage * 50 / 100;
            break;
        case 5:
            result = damage * 50 / 100;
            break;
        case 6:
            result = damage * 50 / 100;
            break;
        case 7:
            result = damage * 100 / 100;
            break;
        case 8:
            result = damage * 70 / 100;
            break;
        }
        break;
    case 3:
        switch (defElement)
        {
        case 0:
            result = damage * 100 / 100;
            break;
        case 1:
            result = damage * 10 / 100;
            break;
        case 2:
            result = damage * 150 / 100;
            break;
        case 3:
            result = damage * 10 / 100;
            break;
        case 4:
            result = damage * 100 / 100;
            break;
        case 5:
            result = damage * 50 / 100;
            break;
        case 6:
            result = damage * 50 / 100;
            break;
        case 7:
            result = damage * 100 / 100;
            break;
        case 8:
            result = damage * 50 / 100;
            break;
        }
        break;
    case 4:
        switch (defElement)
        {
        case 0:
            result = damage * 100 / 100;
            break;
        case 1:
            result = damage * 200 / 100;
            break;
        case 2:
            result = damage * 50 / 100;
            break;
        case 3:
            result = damage * 100 / 100;
            break;
        case 4:
            result = damage * 10 / 100;
            break;
        case 5:
            result = damage * 50 / 100;
            break;
        case 6:
            result = damage * 50 / 100;
            break;
        case 7:
            result = damage * 100 / 100;
            break;
        case 8:
            result = damage * 100 / 100;
            break;
        }
        break;
    case 5:
        switch (defElement)
        {
        case 0:
            result = damage * 100 / 100;
            break;
        case 1:
            result = damage * 100 / 100;
            break;
        case 2:
            result = damage * 150 / 100;
            break;
        case 3:
            result = damage * 100 / 100;
            break;
        case 4:
            result = damage * 100 / 100;
            break;
        case 5:
            result = damage * 100 / 100;
            break;
        case 6:
            result = damage * 100 / 100;
            break;
        case 7:
            result = damage * 150 / 100;
            break;
        case 8:
            result = damage * 150 / 100;
            break;
        }
        break;
    case 6:
        switch (defElement)
        {
        case 0:
            result = damage * 100 / 100;
            break;
        case 1:
            result = damage * 100 / 100;
            break;
        case 2:
            result = damage * 150 / 100;
            break;
        case 3:
            result = damage * 100 / 100;
            break;
        case 4:
            result = damage * 100 / 100;
            break;
        case 5:
            result = damage * 100 / 100;
            break;
        case 6:
            result = damage * 100 / 100;
            break;
        case 7:
            result = damage * 150 / 100;
            break;
        case 8:
            result = damage * 150 / 100;
            break;
        }
        break;
    case 7:
        switch (defElement)
        {
        case 0:
            result = damage * 100 / 100;
            break;
        case 1:
            result = damage * 100 / 100;
            break;
        case 2:
            result = damage * 100 / 100;
            break;
        case 3:
            result = damage * 100 / 100;
            break;
        case 4:
            result = damage * 100 / 100;
            break;
        case 5:
            result = damage * 50 / 100;
            break;
        case 6:
            result = damage * 50 / 100;
            break;
        case 7:
            result = damage * 50 / 100;
            break;
        case 8:
            result = damage * 50 / 100;
            break;
        }
        break;
    }
    return result;
}

// Does a weapon hit land? 0 a miss, 1 a hit, 2 a critical
int CSession::HitTest(int srcIndex, int srcIsPlayer, int dstIndex, int dstIsPlayer)
{
    int idx;
    int zone = 1;
    int atk;
    int aux;
    DWORD tmp;
    DWORD buf;
    if (srcIsPlayer)
    {
        int id = m_party[srcIndex];
        if (g_itemTable.GetItem(m_chars[id].GetWeapon())->m_key == "\xb7\xb9\xc0\xcc\xc7\xc7\xbe\xee"  /* 레이피어 */)
        {
            if (Rand(2))
                return 2;
        }
        else if (g_itemTable.GetItem(m_chars[id].GetWeapon())->m_key == "\xb8\xb5\xc8\xdb"  /* 링휩 */)
        {
            if (Rand(3) == 0)
                return 0;
        }
        // BUG-BATTLE-001: the full-gauge critical is thrown away.
        if (m_chars[id].m_gauge == 100)
        {
            m_chars[id].m_gauge = 0;
            return 2;
        }
        atk = m_chars[id].GetBase3() + m_chars[id].m_critical + g_itemTable.m_items[m_chars[id].GetWeapon()]->Get(5);
        atk += m_chars[id].m_level;
        tmp = m_chars[id].m_status;
    }
    else
    {
        atk = m_enemies[srcIndex].m_luck;
        atk += m_enemies[srcIndex].m_level;
        tmp = m_enemies[srcIndex].m_status;
    }
    if (tmp & 0x10)
        atk /= 2;
    if (dstIsPlayer)
    {
        int id = m_party[dstIndex];
        aux = m_chars[id].GetBase3() + m_chars[id].m_critical;
        aux += m_chars[id].m_level;
        buf = m_chars[id].m_status;
    }
    else
    {
        aux = m_enemies[dstIndex].m_luck;
        aux += m_enemies[dstIndex].m_level;
        buf = m_enemies[dstIndex].m_status;
    }
    if (buf & 0x10)
        aux /= 2;
    int d = atk - aux;
    idx = 1;
    if (srcIsPlayer)
    {
        if (d <= -21)
        {
            if (Rand(100) < 20)
                idx = 0;
            else
                idx = 1;
        }
        else if (d <= -16)
        {
            if (Rand(100) < 15)
                idx = 0;
            else
                idx = 1;
        }
        else if (d <= -11)
        {
            if (Rand(100) < 10)
                idx = 0;
            else
                idx = 1;
        }
        else if (d <= -6)
        {
            if (Rand(100) < 5)
                idx = 0;
            else
                idx = 1;
        }
        else if (d <= -1)
            idx = 1;
        else if (d == 0)
        {
            if (Rand(100) < 5)
                idx = 2;
            else
                idx = 1;
        }
        else if (d <= 5)
        {
            if (Rand(100) < 10)
                idx = 2;
            else
                idx = 1;
        }
        else if (d <= 10)
        {
            if (Rand(100) < 15)
                idx = 2;
            else
                idx = 1;
        }
        else if (d <= 15)
        {
            if (Rand(100) < 20)
                idx = 2;
            else
                idx = 1;
        }
        else if (d <= 20)
        {
            if (Rand(100) < 30)
                idx = 2;
            else
                idx = 1;
        }
        else
        {
            if (Rand(100) < 40)
                idx = 2;
            else
                idx = 1;
        }
    }
    else
    {
        if (d <= -21)
        {
            if (Rand(100) < 40)
                idx = 0;
            else
                idx = 1;
        }
        else if (d <= -16)
        {
            if (Rand(100) < 30)
                idx = 0;
            else
                idx = 1;
        }
        else if (d <= -11)
        {
            if (Rand(100) < 20)
                idx = 0;
            else
                idx = 1;
        }
        else if (d <= -6)
        {
            if (Rand(100) < 15)
                idx = 0;
            else
                idx = 1;
        }
        else if (d <= -1)
        {
            if (Rand(100) < 10)
                idx = 0;
            else
                idx = 1;
        }
        else if (d == 0)
        {
            if (Rand(100) < 5)
                idx = 0;
            else
                idx = 1;
        }
        else if (d <= 5)
            idx = 1;
        else if (d <= 10)
        {
            if (Rand(100) < 5)
                idx = 2;
            else
                idx = 1;
        }
        else if (d <= 15)
        {
            if (Rand(100) < 10)
                idx = 2;
            else
                idx = 1;
        }
        else if (d <= 20)
        {
            if (Rand(100) < 15)
                idx = 2;
            else
                idx = 1;
        }
        else
        {
            if (Rand(100) < 20)
                idx = 2;
            else
                idx = 1;
        }
    }
    // Armour that dodges an enemy's hit.
    if (dstIsPlayer && !srcIsPlayer)
    {
        if (g_itemTable.GetItem(m_chars[m_party[dstIndex]].GetBody())->m_key == "\xc6\xe7\xb7\xf9\xbd\xc3\xb5\xe5\xb0\xa1\xba\xea"  /* 펠류시드가브 */ && idx && Rand(3) == 0)
            idx = 0;
        if (m_enemies[srcIndex].m_aiType == 0 || m_enemies[srcIndex].m_aiType == 1)
        {
            if (g_itemTable.GetItem(m_chars[m_party[dstIndex]].GetNeck())->m_key == "\xb3\xec\xbb\xf6\xc0\xc7\xb8\xc1\xc5\xe4"  /* 녹색의망토 */ && idx && Rand(10) == 0)
                idx = 0;
        }
        if (g_itemTable.GetItem(m_chars[m_party[dstIndex]].GetAccessory1())->m_key == "\xc7\xc1\xb7\xce\xc5\xd8\xc6\xae\xb8\xb5"  /* 프로텍트링 */ && idx && Rand(10) == 0)
            idx = 0;
        if (g_itemTable.GetItem(m_chars[m_party[dstIndex]].GetAccessory2())->m_key == "\xc7\xc1\xb7\xce\xc5\xd8\xc6\xae\xb8\xb5"  /* 프로텍트링 */ && idx && Rand(10) == 0)
            idx = 0;
    }
    return idx;
}

// The attack power of fighter (index, isPlayer):
// 1.5x to 2x on a critical, halved by CURSE.
int CSession::AttackPower(int index, int isPlayer)
{
    int power = 0;
    DWORD who;
    if (isPlayer)
    {
        int id = m_party[index];
        power += m_chars[id].m_attack;
        who = m_chars[id].m_status;
    }
    else
    {
        power += m_enemies[index].m_attack;
        who = m_enemies[index].m_status;
    }
    if (m_hitResult == 2)
        power = power + power / 2 + Rand(power / 2 + 1);
    if (who & 0x10)
        power /= 2;
    return power;
}

// The physical defence of fighter (index, isPlayer): halved by
// CURSE, x2/3 by each of the status bits 2 and 4.
int CSession::PhysDefense(int index, int isPlayer)
{
    int defence = 0;
    DWORD status;
    if (isPlayer)
    {
        int id = m_party[index];
        defence += m_chars[id].m_defense;
        status = m_chars[id].m_status;
    }
    else
    {
        defence += m_enemies[index].m_stat6C;
        status = m_enemies[index].m_status;
    }
    if (status & 0x10)
        defence /= 2;
    if (status & 2)
        defence = defence * 2 / 3;
    if (status & 4)
        defence = defence * 2 / 3;
    return defence;
}

// The speed of fighter (index, isPlayer) as a float, at least
// 0.01; halved by CURSE, x2/3 by POISON3.
float CSession::BattleSpeed(int index, int isPlayer)
{
    float speed = 0;
    DWORD status;
    if (isPlayer)
    {
        int id = m_party[index];
        speed = m_chars[id].m_speed;
        status = m_chars[id].m_status;
    }
    else
    {
        speed = m_enemies[index].m_speed;
        status = m_enemies[index].m_status;
    }
    if (speed <= 0.0f)
        speed = 0.01f;
    if (status & 0x10)
        speed /= 2.0f;
    if (status & 4)
        speed = speed * 2.0f / 3.0f;
    return speed;
}

// The attack element of fighter (index, isPlayer).
int CSession::AttackElement(int index, int isPlayer)
{
    int element;
    if (isPlayer)
        element = g_itemTable.m_items[m_chars[m_party[index]].GetWeapon()]->Get(9);
    else
        element = m_enemies[index].m_element;
    return element;
}

// The defence element of fighter (index, isPlayer); a shield
// without one counts as earth (2).
int CSession::DefenseElement(int index, int isPlayer)
{
    int element;
    if (isPlayer)
    {
        element = g_itemTable.GetItem(m_chars[m_party[index]].m_shield)->Get(9);
        if (element == 0)
            element = 2;
    }
    else
        element = m_enemies[index].m_element;
    return element;
}

// The level of fighter (index, isPlayer).
int CSession::GetLevel(int index, int isPlayer)
{
    if (isPlayer)
        return m_chars[m_party[index]].m_level;
    return m_enemies[index].m_level;
}

// The physical (melee) damage of fighter (srcIndex,
// srcIsPlayer) on (dstIndex, dstIsPlayer):
// level-gap scales, weapon and armour special cases by item key, base
// damage, element, height, a random spread, and the 1/3 rule for monsters.
int CSession::MeleeDamage(int srcIndex, int srcIsPlayer, int dstIndex, int dstIsPlayer)
{
    int lo = 0;
    int idx = 0;
    int ret = GetLevel(srcIndex, srcIsPlayer);
    int zone = GetLevel(dstIndex, dstIsPlayer);
    int one = 100;
    int k = 100;
    if (!srcIsPlayer && dstIsPlayer && ret > zone)
    {
        int gap = ret - zone - 1;
        if (gap >= 25)
            gap = 24;
        one += m_levelFactor[gap];
    }
    if (!dstIsPlayer && srcIsPlayer && zone > ret)
    {
        int gap = zone - ret - 1;
        if (gap >= 25)
        {
            gap = 24;
            lo = 1;
        }
        k += m_levelFactor[gap];
    }
    int aux = AttackPower(srcIndex, srcIsPlayer);
    if (srcIsPlayer)
    {
        int id = m_party[srcIndex];
        if (g_itemTable.GetItem(m_chars[id].GetWeapon())->m_key == "\xb9\xd9\xb8\xae\xbb\xe7\xb4\xd9")
        {
            if (dstIsPlayer)
            {
                std::string& name = m_chars[m_party[dstIndex]].m_engName;
                if (name == "sizz" || name == "sizz2" || name == "ai")
                    aux *= 2;
            }
            else if (m_enemies[dstIndex].m_aiType == 3)
                aux *= 2;
        }
        else if (g_itemTable.GetItem(m_chars[id].GetWeapon())->m_key == "\xbc\xb1\xbc\xd2\xb5\xe5")
        {
            if (dstIsPlayer)
            {
                if (m_chars[m_party[dstIndex]].m_status & 0x40)
                    aux *= 2;
            }
            else if (m_enemies[dstIndex].m_status & 0x40)
                aux *= 2;
        }
        else if (g_itemTable.GetItem(m_chars[id].GetWeapon())->m_key == "\xb5\xe0\xb7\xa3\xb4\xde")
        {
            if (HasEquipped(srcIndex, "\xbb\xd4\xc7\xc7\xb8\xae"))
                aux *= 2;
        }
        else if (g_itemTable.GetItem(m_chars[id].GetWeapon())->m_key == "\xbf\xc0\xc5\xa9\xb8\xae\xbd\xba\xc6\xae")
        {
            if (!dstIsPlayer && (m_enemies[dstIndex].m_aiType == 0 || m_enemies[dstIndex].m_aiType == 1))
                aux = aux * 150 / 100;
        }
        else if (g_itemTable.GetItem(m_chars[id].GetWeapon())->m_key == "\xc8\xa3\xc3\xb6")
        {
            if (!dstIsPlayer)
            {
                if (m_enemies[dstIndex].m_aiType == 4)
                    aux = aux * 200 / 100;
                else
                    aux = aux * 50 / 100;
            }
        }
        else if (g_itemTable.GetItem(m_chars[id].GetWeapon())->m_key == "\xbf\xa6\xbd\xc7\xb7\xd0")
        {
            if (!dstIsPlayer && (m_enemies[dstIndex].m_aiType == 0 || m_enemies[dstIndex].m_aiType == 1))
                aux = aux * 120 / 100;
        }
        else if (g_itemTable.GetItem(m_chars[id].GetWeapon())->m_key == "\xba\xf2\xc5\xa9\xb7\xce\xbd\xba")
        {
            if (!dstIsPlayer && (m_enemies[dstIndex].m_status & 0x40))
            {
                aux = 0;
                int charId = id;
                aux += m_chars[charId].GetMagicPower();
            }
        }
        else if (g_itemTable.GetItem(m_chars[id].GetWeapon())->m_key == "\xc6\xae\xb7\xd1\xbd\xba\xba\xa3\xc0\xce"
              || g_itemTable.GetItem(m_chars[id].GetWeapon())->m_key == "\xc8\xa6\xb8\xae\xc8\xdb")
        {
            if (!dstIsPlayer && (m_enemies[dstIndex].m_aiType == 0 || m_enemies[dstIndex].m_aiType == 1))
            {
                aux = 0;
                int charId = id;
                aux += m_chars[charId].GetMagicPower();
            }
        }
        if (g_itemTable.GetItem(m_chars[id].GetNeck())->m_key == "\xc7\xec\xb8\xa3")
        {
            if (g_itemTable.GetItem(m_chars[id].GetWeapon())->Get(9) == 3)
                aux = aux * 150 / 100;
        }
        if (g_itemTable.GetItem(m_chars[id].GetAccessory1())->m_key == "\xc8\xb0\xb0\xf1\xb9\xab" && m_chars[id].m_engName == "celine")
            aux = aux * 110 / 100;
        if (g_itemTable.GetItem(m_chars[id].GetAccessory2())->m_key == "\xc8\xb0\xb0\xf1\xb9\xab" && m_chars[id].m_engName == "celine")
            aux = aux * 110 / 100;
    }
    if (dstIsPlayer)
    {
        int id = m_party[dstIndex];
        if (!srcIsPlayer)
        {
            if (g_itemTable.GetItem(m_chars[id].GetEquip7F0())->m_key == "\xb0\xed\xb1\xdb")
            {
                if (m_enemies[srcIndex].m_element == 4)
                    aux = aux * 90 / 100;
            }
            else if (g_itemTable.GetItem(m_chars[id].GetEquip7F0())->m_key == "\xbc\xb1\xb1\xdb\xb6\xf3\xbd\xba")
            {
                if (m_enemies[srcIndex].m_element == 3)
                    aux = aux * 80 / 100;
            }
            else if (g_itemTable.GetItem(m_chars[id].GetEquip7F0())->m_key == "\xbb\xf1\xb0\xab")
            {
                if (m_enemies[srcIndex].m_element == 1)
                    aux = aux * 80 / 100;
            }
            else if (g_itemTable.GetItem(m_chars[id].GetEquip7F0())->m_key == "\xba\xbb\xc7\xef\xb8\xa7")
            {
                if (m_enemies[srcIndex].m_aiType == 2 || m_enemies[srcIndex].m_aiType == 3)
                    aux = aux * 95 / 100;
            }
            else if (g_itemTable.GetItem(m_chars[id].GetEquip7F0())->m_key == "\xba\xf1\xb7\xb9\xc5\xb8"
                  || g_itemTable.GetItem(m_chars[id].GetEquip7F0())->m_key == "\xc0\xab\xc7\xc3")
            {
                if (m_enemies[srcIndex].m_element == 6)
                    aux = aux * 70 / 100;
            }
            else if (g_itemTable.GetItem(m_chars[id].GetEquip7F0())->m_key == "\xb0\xa1\xbd\xc3\xb8\xe9\xb7\xf9\xb0\xfc")
            {
                if (m_enemies[srcIndex].m_element == 5)
                    aux = 0;
            }
            else if (g_itemTable.GetItem(m_chars[id].GetEquip7F0())->m_key == "\xb3\xc3\xb1\xe2\xc0\xc7\xbc\xad\xc5\xac\xb8\xb4")
            {
                if (m_enemies[srcIndex].m_element == 3)
                    aux = aux * 50 / 100;
            }
            if (g_itemTable.GetItem(m_chars[id].GetNeck())->m_key == "\xb9\xac\xc1\xd6")
            {
                if (m_enemies[srcIndex].m_element == 6)
                    aux = aux * 50 / 100;
            }
            else if (g_itemTable.GetItem(m_chars[id].GetNeck())->m_key == "\xc3\xb5\xbb\xe7\xc0\xc7\xba\xea\xb7\xce\xc4\xa1")
            {
                if (m_enemies[srcIndex].m_element == 5)
                    aux = aux * 50 / 100;
            }
        }
    }
    int foe = PhysDefense(dstIndex, dstIsPlayer) * k / 100;
    if (dstIsPlayer)
    {
        int id = m_party[dstIndex];
        if (g_itemTable.GetItem(m_chars[id].GetWeapon())->m_key == "\xb9\xd9\xb8\xae\xbb\xe7\xb4\xd9")
        {
            if (srcIsPlayer)
            {
                int srcId = m_party[srcIndex];
                std::string& name = m_chars[srcId].m_engName;
                if (name == "sizz" || name == "sizz2" || name == "ai")
                    foe *= 2;
            }
            else if (m_enemies[srcIndex].m_aiType == 3)
                foe *= 2;
        }
        if (g_itemTable.GetItem(m_chars[id].GetShield())->m_key == "\xc4\xab\xbf\xc0\xbd\xba\xbd\xaf\xb5\xe5")
        {
            if (srcIsPlayer)
            {
                int srcId = m_party[srcIndex];
                if (g_itemTable.GetItem(m_chars[srcId].GetWeapon())->Get(9) == 5)
                    foe = 0;
                else
                    foe = foe * 150 / 100;
            }
            else
            {
                if (m_enemies[srcIndex].m_element == 5)
                    foe = 0;
                else
                    foe = foe * 150 / 100;
            }
        }
        else if (g_itemTable.GetItem(m_chars[id].GetShield())->m_key == "\xbf\xc0\xb4\xf5\xbd\xaf\xb5\xe5")
        {
            if (srcIsPlayer)
            {
                int srcId = m_party[srcIndex];
                if (g_itemTable.GetItem(m_chars[srcId].GetWeapon())->Get(9) == 6)
                    foe = 0;
                else
                    foe = foe * 150 / 100;
            }
            else
            {
                if (m_enemies[srcIndex].m_element == 6)
                    foe = 0;
                else
                    foe = foe * 150 / 100;
            }
        }
        else if (g_itemTable.GetItem(m_chars[id].GetShield())->m_key == "\xc6\xf8\xb5\xbf\xc1\xf8\xbe\xd0\xbf\xeb\xb9\xe6\xc6\xd0")
        {
            if (srcIsPlayer)
            {
                int srcId = m_party[srcIndex];
                int val = g_itemTable.GetItem(m_chars[srcId].GetWeapon())->Get(9);
                if (val == 1 || val == 2 || val == 3 || val == 4)
                    foe *= 2;
            }
            else
            {
                int element = m_enemies[srcIndex].m_element;
                if (element == 1 || element == 2 || element == 3 || element == 4)
                    foe *= 2;
            }
        }
        if (g_itemTable.GetItem(m_chars[id].GetNeck())->m_key == "\xbd\xba\xc5\xe6\xc0\xcc\xbe\xee\xb8\xb5")
            foe /= 2;
    }
    {
        int srcLv;
        if (srcIsPlayer)
            srcLv = m_chars[m_party[srcIndex]].m_level;
        else
            srcLv = m_enemies[srcIndex].m_level;
        int dstLv;
        if (dstIsPlayer)
            dstLv = m_chars[m_party[dstIndex]].m_level;
        else
            dstLv = m_enemies[dstIndex].m_level;
        idx = BaseDamage(aux, srcLv, foe, dstLv, srcIsPlayer, dstIsPlayer);
    }
    if (idx < 0)
        idx = 0;
    if (dstIsPlayer)
    {
        int id = m_party[dstIndex];
        if (g_itemTable.GetItem(m_chars[id].GetBody())->m_key == "\xc7\xae\xc7\xc3\xb7\xb9\xc0\xcc\xc6\xae\xbe\xc6\xb8\xd3")
        {
            int element;
            if (srcIsPlayer)
            {
                int srcId = m_party[srcIndex];
                element = g_itemTable.GetItem(m_chars[srcId].GetWeapon())->Get(9);
            }
            else
                element = m_enemies[srcIndex].m_element;
            if (element == 3)
                idx = idx * 70 / 100;
            else if (element == 4)
                idx = idx * 130 / 100;
        }
        if (g_itemTable.GetItem(m_chars[id].GetEquip7F4())->m_key == "\xba\xbb\xb0\xd4\xc0\xcc\xc5\xcd")
        {
            if (!srcIsPlayer && (m_enemies[srcIndex].m_aiType == 2 || m_enemies[srcIndex].m_aiType == 3))
                idx = idx * 150 / 100;
        }
    }
    int buf = AttackElement(srcIndex, srcIsPlayer);
    int res = DefenseElement(dstIndex, dstIsPlayer);
    if (dstIsPlayer)
    {
        int id = m_party[dstIndex];
        if (g_itemTable.GetItem(m_chars[id].GetBody())->m_key == "\xbd\xc3\xc0\xa7\xc1\xf8\xbe\xd0\xbf\xeb\xc0\xaf\xb4\xcf\xc6\xfb")
        {
            if (buf == 1 || buf == 2 || buf == 3 || buf == 4 || buf == 7)
                goto noElement;
        }
        // BUG-SESSION-006: use the shipped item.txt key 가시면류관 across all builds (2001 family swapped the last two syllables).
        if (g_itemTable.GetItem(m_chars[id].GetEquip7F0())->m_key == "\xb0\xa1\xbd\xc3\xb8\xe9\xb7\xf9\xb0\xfc")
        {
            if (buf == 5)
                goto noElement;
        }
        else if (g_itemTable.GetItem(m_chars[id].GetEquip7F0())->m_key == "\xbd\xc3\xc0\xa7\xc1\xf8\xbe\xd0\xbf\xeb\xc7\xef\xb8\xe4")
        {
            if ((buf == 1 || buf == 2 || buf == 3 || buf == 4) && Rand(2) == 0)
                goto noElement;
        }
    }
    idx = ElementDamage(idx, buf, res);
    if (dstIsPlayer)
    {
        int id = m_party[dstIndex];
        if (m_chars[id].m_flag6F8 && buf == 3)
            idx /= 2;
    }
noElement:
    float tmp = GetHeight(srcIndex, srcIsPlayer);
    float num = GetHeight(dstIndex, dstIsPlayer);
    idx = HeightSpread(idx, tmp, num);
    idx = idx + Rand(idx / 5) - idx / 10;
    idx = idx * one / 100;
    if (!srcIsPlayer)
    {
        idx /= 3;
        if (!dstIsPlayer)
            idx *= 3;
    }
    return idx != 0 ? idx : 1;
}

// +10 % from 10 units above the target, -10 % from
// 10 below (the skill version).
int CSession::HeightSpread(int damage, float srcHeight, float dstHeight)
{
    int result = damage;
    float diff = srcHeight - dstHeight;
    if (diff >= 10.0f)
        result += result * 10 / 100;
    else if (diff <= -10.0f)
        result -= result * 10 / 100;
    return result;
}

// +20 % from 10 units above the target, -20 % from
// 10 below.
int CSession::HeightBonus(int damage, float srcHeight, float dstHeight)
{
    int result = damage;
    float diff = srcHeight - dstHeight;
    if (diff >= 10.0f)
        result += result * 20 / 100;
    else if (diff <= -10.0f)
        result -= result * 20 / 100;
    return result;
}

// The height (y) of fighter (index, isPlayer), 0 without a
// battle object.
float CSession::GetHeight(int index, int isPlayer)
{
    float y = 0;
    if (isPlayer)
    {
        if (m_chars[m_party[index]].m_battleObj)
            y = m_chars[m_party[index]].m_battleObj->m_pos.y;
    }
    else
    {
        if (m_enemies[index].m_battleObj)
            y = m_enemies[index].m_battleObj->m_pos.y;
    }
    return y;
}

// Revive a dead party fighter who wears the scarab in either
// accessory slot, while fewer than 4 fighters are listed. Each slot
// holding the scarab gives it back to the inventory and is reset to the
// placeholder id 5.
void CSession::ScarabRevive(int index, int isPlayer)
{
    if (isPlayer)
    {
        CCharRecord* c = &m_chars[m_party[index]];
        if (c->m_battleObj && c->m_battleObj->m_state == 0x272B)
        {
            if (g_itemTable.GetItem(c->GetAccessory1())->m_key == "\xbd\xba\xc4\xab\xb6\xf3\xba\xa3"     // 스카라베
                || g_itemTable.GetItem(c->GetAccessory2())->m_key == "\xbd\xba\xc4\xab\xb6\xf3\xba\xa3")
            {
                if (g_gameFrame->GetWorld()->m_party13C.size() <= 3)
                {
                    c->m_hp = 1;
                    c->m_battleObj->ChangeState(0x271E);
                    SetStatus(c, 0x80, 0);
                    CBattlePlayer* actor = (CBattlePlayer*)c->m_battleObj;
                    g_gameFrame->GetWorld()->m_party13C.push_back(actor);
                    if (g_itemTable.GetItem(c->GetAccessory1())->m_key == "\xbd\xba\xc4\xab\xb6\xf3\xba\xa3")
                    {
                        AddToInventory(c->GetAccessory1(), 1);
                        *c->Accessory1Slot() = 5;
                    }
                    if (g_itemTable.GetItem(c->GetAccessory2())->m_key == "\xbd\xba\xc4\xab\xb6\xf3\xba\xa3")
                    {
                        AddToInventory(c->GetAccessory2(), 1);
                        *c->Accessory2Slot() = 5;
                    }
                }
            }
        }
    }
}

// The carrying capacity, the sum of the members' C+0x24.
int CSession::GetCapacity()
{
    int tmp = 0;
    int i;
    for (i = 0; i < m_partySize; i++)
        tmp += m_chars[m_party[i]].m_024;
    return tmp;
}

// The weight carried: each carried item's count times its
// m_supplyVolume (an m_type 5 item whose stat 7 is 3 weighs 1 however many
// are carried), plus the eight equipment slots of every member.
int CSession::GetCarried()
{
    int tmp = 0;
    int i;
    for (i = 0; i < g_itemTable.m_count; i++)
    {
        if (GetItemCount(i) > 0)
        {
            if (g_itemTable.m_items[i]->m_type == 5)
            {
                if (g_itemTable.m_items[i]->Get(7) == 3)
                    tmp += 1;
                else
                    tmp += g_itemTable.m_items[i]->m_supplyVolume * GetItemCount(i);
            }
            else
                tmp += g_itemTable.m_items[i]->m_supplyVolume * GetItemCount(i);
        }
    }
    int j;
    for (j = 0; j < m_partySize; j++)
    {
        tmp += g_itemTable.m_items[m_chars[m_party[j]].GetWeapon()]->m_supplyVolume;
        tmp += g_itemTable.m_items[m_chars[m_party[j]].GetBody()]->m_supplyVolume;
        tmp += g_itemTable.m_items[m_chars[m_party[j]].GetShield()]->m_supplyVolume;
        tmp += g_itemTable.m_items[m_chars[m_party[j]].GetEquip7F0()]->m_supplyVolume;
        tmp += g_itemTable.m_items[m_chars[m_party[j]].GetEquip7F4()]->m_supplyVolume;
        tmp += g_itemTable.m_items[m_chars[m_party[j]].GetNeck()]->m_supplyVolume;
        tmp += g_itemTable.m_items[m_chars[m_party[j]].GetAccessory1()]->m_supplyVolume;
        tmp += g_itemTable.m_items[m_chars[m_party[j]].GetAccessory2()]->m_supplyVolume;
    }
    return tmp;
}

// Over the weight limit? 0 when the script variable
// _disablesupplylimit is 1; otherwise the cached answer, recomputed
// when the inventory has changed (m_invChanged is never cleared here).
int CSession::IsOverweight()
{
    if (m_vars["_disablesupplylimit"] == 1)
        return 0;
    if (m_invChanged)
    {
        if (GetCarried() > GetCapacity())
        {
            m_overWeight = 1;
            return 1;
        }
        m_overWeight = 0;
        return 0;
    }
    return m_overWeight;
}

// Put `count` of item `id` (above the placeholder ids 0-6)
// in the inventory, clamped to 0-255; nothing when 255 are carried.
void CSession::AddToInventory(int id, int count)
{
    if (id < 7)
        return;
    if (m_inventory[id] >= 255)
        return;
    m_inventory[id] += count;
    m_inventory[id] = m_inventory[id] > 0 ? m_inventory[id] : 0;
    m_inventory[id] = m_inventory[id] < 255 ? m_inventory[id] : 255;
    SetDiaryItem(id, 1);
    m_invChanged = 1;
}

// Take n of item `id` from the inventory (never below 0).
void CSession::RemoveItem(int id, int n)
{
    if (m_inventory[id] < 0)
        m_inventory[id] = 0;
    else
    {
        m_inventory[id] -= n;
        m_inventory[id] = m_inventory[id] > 0 ? m_inventory[id] : 0;
        if (m_inventory[id] < 0)
            m_inventory[id] = 0;
        m_invChanged = 1;
    }
}

// The inventory count of item `id`, clamped (in place) to
// 0-255.
int CSession::GetItemCount(int id)
{
    m_inventory[id] = m_inventory[id] > 0 ? m_inventory[id] : 0;
    m_inventory[id] = m_inventory[id] < 255 ? m_inventory[id] : 255;
    return m_inventory[id];
}

// How many of item `id` the party owns: the inventory count
// plus the copies the members have equipped.
int CSession::GetOwnedCount(int id)
{
    int equipped = 0;
    int i;
    for (i = 0; i < m_partySize; i++)
    {
        if (m_chars[m_party[i]].GetWeapon() == id)
            equipped++;
        if (m_chars[m_party[i]].GetBody() == id)
            equipped++;
        if (m_chars[m_party[i]].GetShield() == id)
            equipped++;
        if (m_chars[m_party[i]].GetEquip7F0() == id)
            equipped++;
        if (m_chars[m_party[i]].GetEquip7F4() == id)
            equipped++;
        if (m_chars[m_party[i]].GetNeck() == id)
            equipped++;
        if (m_chars[m_party[i]].GetAccessory1() == id)
            equipped++;
        if (m_chars[m_party[i]].GetAccessory2() == id)
            equipped++;
    }
    return m_inventory[id] + equipped;
}

// Set the inventory count of item `id`; a non-zero count also
// enters the item diary.
void CSession::SetItemCount(int id, int count)
{
    m_inventory[id] = count;
    m_invChanged = 1;
    if (count)
        SetDiaryItem(id, 1);
}

// The count of item `id` in the inn storage.
int CSession::GetStoredCount(int id)
{
    return m_storage[id];
}

// The partner of a cooperative spell for `member`: ai for
// sizz or sizz2, and for ai sizz before the end of chapter 1 (the story
// variable 제1장끝) and sizz2 after it; 0 when the partner is not in the
// party.
CBattleActor* CSession::FindPartner(CBattleActor* member)
{
    if (((CBattlePlayer*)member)->m_char->m_engName == "sizz"
        || ((CBattlePlayer*)member)->m_char->m_engName == "sizz2")
    {
        if (IsInParty(std::string("ai")))
            return PartyBattleObj(GetPartySlot(FindCharacter("ai")));
    }
    if (((CBattlePlayer*)member)->m_char->m_engName == "ai")
    {
        if (m_vars["\xc1\xa6\x31\xc0\xe5\xb3\xa1"])     // 제1장끝
        {
            if (IsInParty(std::string("sizz2")))
                return PartyBattleObj(GetPartySlot(FindCharacter("sizz2")));
        }
        else
        {
            if (IsInParty(std::string("sizz")))
                return PartyBattleObj(GetPartySlot(FindCharacter("sizz")));
        }
    }
    return 0;
}

// The status and equipment tick of fighter (index, isPlayer),
// called by the battle objects' update methods. Poison drains HP every 30/60/120 frames,
// the tint follows the strongest status every 60 frames, MP regenerates
// every 120 frames, and for characters the skill pools and the item
// effects run every 240 frames (shoe and earring regeneration every 480).
void CSession::ProcessException(int index, int isPlayer)
{
    if (isPlayer)
    {
        CCharRecord* c = &m_chars[m_party[index]];
        if (!c->m_battleObj)
        {
            ShowError("playerData->battlePtr == NULL In CSession :: ProcessException()");
            return;
        }
        if (g_gameFrame->m_game.m_stateTime % 30 == 0 && HasCharStatus(c, 4))
        {
            c->m_hp -= 1;
            if (c->m_hp <= 0)
            {
                c->m_hp = 0;
                c->m_battleObj->Message(0, 0x2739, 0, 0, 0);
            }
        }
        if (g_gameFrame->m_game.m_stateTime % 60 == 0)
        {
            if (c->m_battleObj && c->m_battleObj->m_state != 0x275F)
                SetStatus(c, 0x20, 0);
            if (HasCharStatus(c, 2))
            {
                c->m_hp -= 1;
                if (c->m_hp <= 0)
                {
                    c->m_hp = 0;
                    c->m_battleObj->Message(0, 0x2739, 0, 0, 0);
                }
            }
            if (HasCharStatus(c, 0x20))
                c->m_battleObj->m_tint = (c->m_battleObj->m_tint & 0xFF000000) + 0x777777;
            else if (HasCharStatus(c, 0x40))
                c->m_battleObj->m_tint = (c->m_battleObj->m_tint & 0xFF000000) + 0xFF;
            else if (HasCharStatus(c, 8))
                c->m_battleObj->m_tint = (c->m_battleObj->m_tint & 0xFF000000) + 0xFF0000;
            else if (HasCharStatus(c, 0x10))
                c->m_battleObj->m_tint = (c->m_battleObj->m_tint & 0xFF000000) + 0xFF00FF;
            else if (HasCharStatus(c, 4))
                c->m_battleObj->m_tint = (c->m_battleObj->m_tint & 0xFF000000) + 0xFF00;
            else if (HasCharStatus(c, 2))
                c->m_battleObj->m_tint = (c->m_battleObj->m_tint & 0xFF000000) + 0xAA00;
            else if (HasCharStatus(c, 1))
                c->m_battleObj->m_tint = (c->m_battleObj->m_tint & 0xFF000000) + 0x7700;
            else if (c->m_battleObj->m_state != 0x275F
                  && c->m_battleObj->m_state != 0x274B
                  && c->m_battleObj->m_state != 0x2718)
                c->m_battleObj->m_tint = (c->m_battleObj->m_tint & 0xFF000000) + 0xFFFFFF;
        }
        int oldMp = c->m_mp;
        if (g_gameFrame->m_game.m_stateTime % 120 == 0)
        {
            c->m_mp += 1;
            if (c->m_mp > c->m_maxMp)
                c->m_mp = c->m_maxMp;
            if (HasCharStatus(c, 1))
            {
                c->m_hp -= 1;
                if (c->m_hp <= 0)
                {
                    c->m_hp = 0;
                    c->m_battleObj->Message(0, 0x2739, 0, 0, 0);
                }
            }
        }
        int period = 240;
        if (g_gameFrame->m_game.m_stateTime % period == 0)
        {
            c->m_sp1 += 7;
            if (c->m_sp1 > c->m_maxSp1)
                c->m_sp1 = c->m_maxSp1;
            c->m_sp2 += 7;
            if (c->m_sp2 > c->m_maxSp2)
                c->m_sp2 = c->m_maxSp2;
            c->m_sp3 += 7;
            if (c->m_sp3 > c->m_maxSp3)
                c->m_sp3 = c->m_maxSp3;
            c->m_battleObj->m_tint = (c->m_battleObj->m_tint & 0xFFFFFF) + 0xFF000000;
            if (g_itemTable.GetItem(c->GetWeapon())->m_key == "\xbe\xde\xb0\xc5\xb9\xd9\xb5\xa8")
            {
                if (g_gameFrame->m_game.m_stateTime % 600 == 0)
                {
                    if (m_vars["\xc1\xa6\x31\xc0\xe5\xb3\xa1"])
                        c->m_battleObj->SpawnEffect(0x3F2);
                }
            }
            else if (g_itemTable.GetItem(m_chars[m_party[index]].GetWeapon())->m_key == "\xc1\xea\xc7\xc1\xb6\xf3\xb0\xa1")
            {
                if (!c->m_usesMagic)
                {
                    c->m_sp2 += 7;
                    if (c->m_sp2 > c->m_maxSp2)
                        c->m_sp2 = c->m_maxSp2;
                }
            }
            else if (g_itemTable.GetItem(m_chars[m_party[index]].GetWeapon())->m_key == "\xb4\xd9\xb8\xb6\xbd\xba\xc4\xbf\xbd\xba")
            {
                c->m_hp += 1;
                if (c->m_hp > c->m_maxHp)
                    c->m_hp = c->m_maxHp;
            }
            if (g_itemTable.GetItem(c->GetBody())->m_key == "\xc6\xe4\xb4\xf5\xbd\xb4\xc3\xf7")
            {
                if (c->m_engName == "sizz" || c->m_engName == "sizz2")
                {
                    c->m_sp2 += 7;
                    if (c->m_sp2 > c->m_maxSp2)
                        c->m_sp2 = c->m_maxSp2;
                }
            }
            else if (g_itemTable.GetItem(c->GetBody())->m_key == "\xbc\xd5\xb3\xeb\xb8\xae\xbc\xc5\xc3\xf7")
            {
                if (!c->m_usesMagic)
                {
                    c->m_sp2 += 7;
                    if (c->m_sp2 > c->m_maxSp2)
                        c->m_sp2 = c->m_maxSp2;
                }
            }
            else if (g_itemTable.GetItem(c->GetBody())->m_key == "\xc8\xfa\xb8\xb5\xb8\xde\xc0\xcf")
            {
                c->m_hp += c->m_maxHp / 100 + 1;
                if (c->m_hp > c->m_maxHp)
                    c->m_hp = c->m_maxHp;
            }
            else if (g_itemTable.GetItem(c->GetBody())->m_key == "\xbf\xfe\xb5\xf9\xb5\xe5\xb7\xb9\xbd\xba")
            {
                if (c->m_engName == "peach" && g_itemTable.GetItem(c->GetEquip7F0())->m_key == "\xb8\xe9\xbb\xe7\xc6\xf7")
                {
                    c->m_sp1 = c->m_maxSp1;
                    c->m_sp2 = c->m_maxSp2;
                    c->m_sp3 = c->m_maxSp3;
                }
            }
            else if (g_itemTable.GetItem(c->GetBody())->m_key == "\xc6\xe7\xb7\xf9\xbd\xc3\xb5\xe5\xb0\xa1\xba\xea")
                c->m_battleObj->m_tint = (c->m_battleObj->m_tint & 0xFFFFFF) + 0x77000000;
            else if (g_itemTable.GetItem(c->GetBody())->m_key == "\xb9\xb0\xc0\xc7\xb7\xce\xba\xea")
            {
                if (c->m_engName == "ai")
                {
                    c->m_sp2 += 1;
                    if (c->m_sp2 > c->m_maxSp2)
                        c->m_sp2 = c->m_maxSp2;
                }
            }
            else if (g_itemTable.GetItem(c->GetBody())->m_key == "\xb6\xa5\xc0\xc7\xb7\xce\xba\xea")
            {
                if (c->m_engName == "ai" || c->m_engName == "sizz" || c->m_engName == "sizz2")
                {
                    c->m_sp3 += 1;
                    if (c->m_sp3 > c->m_maxSp3)
                        c->m_sp3 = c->m_maxSp3;
                }
            }
            else if (g_itemTable.GetItem(c->GetBody())->m_key == "\xba\xd2\xc0\xc7\xb7\xce\xba\xea")
            {
                if (c->m_engName == "ai" || c->m_engName == "sizz" || c->m_engName == "sizz2")
                {
                    c->m_sp1 += 1;
                    if (c->m_sp1 > c->m_maxSp1)
                        c->m_sp1 = c->m_maxSp1;
                }
            }
            else if (g_itemTable.GetItem(c->GetBody())->m_key == "\xb9\xd9\xb6\xf7\xc0\xc7\xb7\xce\xba\xea")
            {
                if (c->m_engName == "sizz" || c->m_engName == "sizz2")
                {
                    c->m_sp2 += 1;
                    if (c->m_sp2 > c->m_maxSp2)
                        c->m_sp2 = c->m_maxSp2;
                }
            }
            else if (g_itemTable.GetItem(c->GetBody())->m_key == "\xb9\xcc\xb6\xf3\xc1\xea\xb7\xce\xba\xea")
            {
                c->m_mp += 7;
                if (c->m_mp > c->m_maxMp)
                    c->m_mp = c->m_maxMp;
            }
            if (g_itemTable.GetItem(c->GetEquip7F4())->m_key == "\xc1\xf6\xbe\xd0\xb1\xb8\xb5\xce")
            {
                if (g_gameFrame->m_game.m_stateTime % (period * 2) == 0)
                {
                    c->m_mp += c->m_maxMp / 100 > 0 ? c->m_maxMp / 100 : 1;
                    if (c->m_mp > c->m_maxMp)
                        c->m_mp = c->m_maxMp;
                }
            }
            else if (g_itemTable.GetItem(c->GetEquip7F4())->m_key == "\xb0\xc7\xb0\xad\xb1\xb8\xb5\xce")
            {
                if (g_gameFrame->m_game.m_stateTime % (period * 2) == 0)
                {
                    // BUG-SESSION-001: HP regeneration scaled by max MP.
                    c->m_hp += c->m_maxHp / 100 > 0 ? c->m_maxHp / 100 : 1;
                    if (c->m_hp > c->m_maxHp)
                        c->m_hp = c->m_maxHp;
                }
            }
            else if (g_itemTable.GetItem(c->GetEquip7F4())->m_key == "\xba\xbb\xb7\xb9\xb1\xd7\xc7\xc3\xb7\xb9\xc0\xcc\xc6\xae")
                c->m_mp = oldMp;
            if (g_itemTable.GetItem(c->GetNeck())->m_key == "\xc6\xde\xb3\xd7\xc5\xac\xb8\xae\xbd\xba")
            {
                if (!c->m_usesMagic)
                {
                    c->m_sp1 += 1;
                    if (c->m_sp1 > c->m_maxSp1)
                        c->m_sp1 = c->m_maxSp1;
                    c->m_sp2 += 1;
                    if (c->m_sp2 > c->m_maxSp2)
                        c->m_sp2 = c->m_maxSp2;
                    c->m_sp3 += 1;
                    if (c->m_sp3 > c->m_maxSp3)
                        c->m_sp3 = c->m_maxSp3;
                }
            }
            else if (g_itemTable.GetItem(c->GetNeck())->m_key == "\xc6\xde\xc0\xcc\xbe\xee\xb8\xb5")
            {
                if (!c->m_usesMagic)
                    c->m_sp2 = c->m_maxSp2;
            }
            else if (g_itemTable.GetItem(c->GetNeck())->m_key == "\xc8\xfa\xb8\xb5\xc0\xcc\xbe\xee\xb8\xb5")
            {
                if (g_gameFrame->m_game.m_stateTime % (period * 2) == 0)
                {
                    // BUG-SESSION-001: HP regeneration scaled by max MP.
                    c->m_hp += c->m_maxHp / 100 > 0 ? c->m_maxHp / 100 : 1;
                    if (c->m_hp > c->m_maxHp)
                        c->m_hp = c->m_maxHp;
                }
            }
            if (g_itemTable.GetItem(c->GetAccessory1())->m_key == "\xbb\xe7\xc0\xda\xc0\xc7\xb9\xdd\xc1\xf6" && c->m_hp <= 10)
            {
                c->m_hp -= 1;
                if (c->m_hp <= 0)
                    c->m_battleObj->Message(0, 0x2739, 0, 0, 0);
            }
            if (g_itemTable.GetItem(c->GetAccessory2())->m_key == "\xbb\xe7\xc0\xda\xc0\xc7\xb9\xdd\xc1\xf6" && c->m_hp <= 10)
            {
                c->m_hp -= 1;
                if (c->m_hp <= 0)
                    c->m_battleObj->Message(0, 0x2739, 0, 0, 0);
            }
            if (c->m_hp <= 0)
            {
                c->m_hp = 0;
                c->m_battleObj->Message(0, 0x2739, 0, 0, 0);
            }
        }
    }
    else
    {
        CEnemyRecord* e = &m_enemies[index];
        if (!e->m_battleObj)
        {
            ShowError("enemyData->battlePtr == NULL In CSession :: ProcessException()");
            return;
        }
        if (g_gameFrame->m_game.m_stateTime % 30 == 0 && HasEnemyStatus(e, 4))
        {
            e->m_hp -= 1;
            if (e->m_hp <= 0)
            {
                e->m_hp = 0;
                e->m_battleObj->Message(0, 0x2739, 0, 0, 0);
            }
        }
        if (g_gameFrame->m_game.m_stateTime % 60 == 0)
        {
            if (e->m_battleObj->m_state != 0x275F)
                SetEnemyStatus(e, 0x20, 0);
            if (HasEnemyStatus(e, 2))
            {
                e->m_hp -= 1;
                if (e->m_hp <= 0)
                {
                    e->m_hp = 0;
                    e->m_battleObj->Message(0, 0x2739, 0, 0, 0);
                }
            }
            if (HasEnemyStatus(e, 0x20))
                e->m_battleObj->m_tint = (e->m_battleObj->m_tint & 0xFF000000) + 0x777777;
            else if (HasEnemyStatus(e, 0x40))
                e->m_battleObj->m_tint = (e->m_battleObj->m_tint & 0xFF000000) + 0xFF;
            else if (HasEnemyStatus(e, 8))
                e->m_battleObj->m_tint = (e->m_battleObj->m_tint & 0xFF000000) + 0xFF0000;
            else if (HasEnemyStatus(e, 0x10))
                e->m_battleObj->m_tint = (e->m_battleObj->m_tint & 0xFF000000) + 0xFF00FF;
            else if (HasEnemyStatus(e, 4))
                e->m_battleObj->m_tint = (e->m_battleObj->m_tint & 0xFF000000) + 0xFF00;
            else if (HasEnemyStatus(e, 2))
                e->m_battleObj->m_tint = (e->m_battleObj->m_tint & 0xFF000000) + 0xAA00;
            else if (HasEnemyStatus(e, 1))
                e->m_battleObj->m_tint = (e->m_battleObj->m_tint & 0xFF000000) + 0x7700;
            else if (e->m_battleObj->m_state != 0x275F
                  && e->m_battleObj->m_state != 0x274B
                  && e->m_battleObj->m_state != 0x2718)
                e->m_battleObj->m_tint = (e->m_battleObj->m_tint & 0xFF000000) + 0xFFFFFF;
        }
        if (g_gameFrame->m_game.m_stateTime % 120 == 0)
        {
            e->m_bp += 1;
            if (e->m_bp > e->m_maxBp)
                e->m_bp = e->m_maxBp;
            if (HasEnemyStatus(e, 1))
            {
                e->m_hp -= 1;
                if (e->m_hp <= 0)
                {
                    e->m_hp = 0;
                    e->m_battleObj->Message(0, 0x2739, 0, 0, 0);
                }
            }
            if (e->m_hp <= 0)
            {
                e->m_hp = 0;
                e->m_battleObj->Message(0, 0x2739, 0, 0, 0);
            }
        }
    }
}

// `savestate`: move the money and the inventory into the
// stash and zero the carried amounts.
void CSession::SaveState()
{
    m_stashMoney = m_money;
    m_money = 0;
    int i;
    for (i = 0; i < 1000; i++)
    {
        m_stash[i] = m_inventory[i];
        m_inventory[i] = 0;
    }
}

// `joinstate`: add the stash back and clear it.
void CSession::JoinState()
{
    m_money += m_stashMoney;
    m_stashMoney = 0;
    int i;
    for (i = 0; i < 1000; i++)
    {
        m_inventory[i] += m_stash[i];
        m_stash[i] = 0;
    }
    m_invChanged = 1;
}

// Re-run the level-up grants of every party member as if at
// level 99. No callers (a leftover debug helper).
void CSession::GrantAllLevels()
{
    int i;
    for (i = 0; i < m_partySize; i++)
    {
        CNameList learned;
        LevelSkills(&m_chars[m_party[i]], &learned, 1);
    }
}

// Mark every spell learned for the magic users (sizz, sizz2,
// ai) in the party. No callers (a debug "learn everything").
void CSession::LearnAllSpells()
{
    int i;
    for (i = 0; i < m_partySize; i++)
    {
        if (m_chars[m_party[i]].m_usesMagic)
        {
            if (m_chars[m_party[i]].m_engName == "sizz"
                || m_chars[m_party[i]].m_engName == "sizz2")
            {
                for (int j = 0; j < g_magicTable.GetCount(); j++)
                    m_chars[m_party[i]].m_learned[j] = 1;
            }
            else if (m_chars[m_party[i]].m_engName == "ai")
            {
                for (int k = 0; k < g_magicTable.GetCount(); k++)
                    m_chars[m_party[i]].m_learned[k] = 1;
            }
        }
    }
}

// Add n to party slot `slot`'s gauge, doubled with the P-셔츠
// body armour, capped at 100.
void CSession::AddGauge(int slot, int n)
{
    int mul = 1;
    if (g_itemTable.GetItem(m_chars[m_party[slot]].GetBody())->m_key == "\x50\x2d\xbc\xc5\xc3\xf7")     // P-셔츠
        mul = 2;
    m_chars[m_party[slot]].m_gauge += n * mul;
    if (m_chars[m_party[slot]].m_gauge > 100)
        m_chars[m_party[slot]].m_gauge = 100;
}

// The base damage from attack, defence and the two levels
// 0 or less becomes rand(5) + 1.
int CSession::BaseDamage(int attack, int atkLevel, int defence, int defLevel,
                         int atkIsPlayer, int defIsPlayer)
{
    int damage = 0;
    if (atkIsPlayer && !defIsPlayer)
    {
        int gap = defLevel - atkLevel;
        int x = attack - attack * defence / 500;
        damage = x - x * gap / 22;
    }
    else if (!atkIsPlayer && defIsPlayer)
    {
        if (atkLevel >= defLevel)
        {
            int gap = atkLevel - defLevel;
            int x = attack - attack * defence / 900;
            // BUG-BATTLE-028: enemy damage to the party falls as the enemy's level rises above the target's.
            damage = (int)((x + x * gap / 33) * 0.8f);
        }
        else
        {
            int gap = defLevel - atkLevel;
            int x = attack - attack * defence / 900;
            damage = (int)((x - x * gap / 40) * 0.8f);
        }
    }
    else
        damage = attack - defence;
    if (damage <= 0)
        damage = Rand(5) + 1;
    return damage;
}

// The hit effect of a weapon hit on `actor`: by the weapon's
// stat 7 for a party member, else a random one of 0xCA-0xCC.
void CSession::HitEffect(int index, int isPlayer, CArcturusActor* actor)
{
    if (isPlayer)
    {
        int id = m_party[index];
        int kindt = g_itemTable.GetItem(m_chars[id].GetWeapon())->Get(7);
        switch (kindt)
        {
        case 0:  actor->SpawnEffect(0xCB); break;
        case 1:  actor->SpawnEffect(0xCA); break;
        case 2:  actor->SpawnEffect(0xCB); break;
        case 3:  actor->SpawnEffect(0xCB); break;
        case 4:  actor->SpawnEffect(0xCC); break;
        case 5:  actor->SpawnEffect(0xCC); break;
        case 6:  actor->SpawnEffect(0xCD); break;
        case 7:  actor->SpawnEffect(0xCC); break;
        case 8:  actor->SpawnEffect(0xCC); break;
        case 9:  actor->SpawnEffect(0xCC); break;
        case 10: actor->SpawnEffect(0xCD); break;
        case 11: actor->SpawnEffect(0xCA); break;
        case 12: actor->SpawnEffect(0xCD); break;
        case 13: actor->SpawnEffect(0xCD); break;
        }
    }
    else
        actor->SpawnEffect(0xCA + Rand(3));
}
