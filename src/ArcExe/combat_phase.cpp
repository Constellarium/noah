// combat_phase.cpp - the battle part of CArcturusFrame (the
// commands, the phase handler, the cursors, the HUD and the frame
// function). The phase is m_game.m_battleView (+0x94).

#include "Common.h"
#include "platform/dialogue_history.h"
#include "platform/settings.h"
#include "ArcturusFrame.h"
#include "ArcturusActor.h"
#include "BattleActor.h"
#include "3dContext.h"
#include "Ground.h"
#include "Session.h"
#include "Item.h"
#include "Magic.h"
#include "Skill.h"
#include "MenuLists.h"
#include "UI.h"
#include "Wave.h"
#include "App.h"
#include "ArcturusView.h"
#include "BattleUI.h"
#include "BattleEnemy.h"
#include "Attr.h"
#include "Controller.h"
#include "Input.h"
#include "RC.h"
#include "ResMgr.h"
#include "BitmapRes.h"
#include "ActRes.h"
#include "UiHud.h"
#include "Monster.h"
#include "RmaRes.h"
#include "Texture.h"
#include "TgaTexture.h"
#include "BattleTotals.h"
#include "SceneManager.h"
#include <math.h>
#include <stdio.h>

// The battle totals record (BattleTotals.h). Its owner is
// unknown; the data sits just before g_groundPick, so it is defined
// here (placement inferred). With the precompiled header the first
// .bss group runs in reverse declaration order, so it is declared after
// g_groundPick (it has no constructor, so the initialiser order of the
// file does not change).
CGroundPick g_groundPick;           // 00E2A918
CBattleTotals g_battleTotals;

extern float g_brightness;          // 006642F0 (textures.cpp)

// The original's .bss order: g_hudLine, g_battleTotals,
// g_groundPick (first group, reverse declaration order with the
// precompiled header), then offX, ux, panZ, vx, g_frame, zzzFrame (= 0,
// second group, declaration order). g_frame is defined
// after UpdatePhase for that reason.

// The debug overlay switch (arcturus_frame.cpp) and its
// counters. The HUD prints into its own line buffer.
extern int   g_debugOverlay;
char g_hudLine[200];          // 00E2A7F8
extern DWORD g_frameDelta;
extern int   g_framesDrawn;
extern int   g_framesSkipped;
extern int   g_facesDrawn;

// Carry out what the AI decided for fighter `index`. The three messages go
// to the fighter's battle object: the skill, spell or item id, the move
// destination, and the target with the action. A target with an
// after-image is swapped for it one time in three. A party member's
// attack on a full gauge is flagged; an enemy's attack may instead go
// to a random summon. A party member pays the cost of a spell or skill
// here.
void CArcturusFrame::RunDecision(int index, int isPlayer)
{
    if (isPlayer) {
        g_session.AiDecide(index, isPlayer);
        CAiDecision* d = &g_session.m_decision;
        int deed = d->m_action;
        float x = d->m_x;
        float z = d->m_z;
        int id = d->m_id;
        CBattleActor* tgt = d->m_target;
        CBattleActor* pc = g_session.PartyBattleObj(index);
        m_game.m_actingMember = pc;
        m_game.m_turnMember = pc;
        if (tgt) {
            m_game.m_target = tgt;
            if (tgt->m_illusion) {
                if (!Rand(3))
                    tgt = tgt->m_illusion;
            }
        }
        int full = 0;
        if (deed == 0) {
            if (g_session.m_chars[g_session.m_party[index]].m_gauge == 100)
                full = 1;
        }
        pc->Message(NULL, 0x273E, id, 0, 0);
        pc->Message(NULL, 0x2728, (intptr_t)&x, (intptr_t)&z, 0);
        pc->Message(NULL, 0x2727, (intptr_t)tgt, deed, full);
        if (deed == 9)
            g_session.PayMagicCost(index, id);
        else if (deed == 10)
            g_session.PaySkillCost(index, id);
    } else {
        g_session.AiDecide(index, isPlayer);
        CAiDecision* d = &g_session.m_decision;
        int deed = d->m_action;
        float x = d->m_x;
        float z = d->m_z;
        int id = d->m_id;
        CBattleActor* tgt = d->m_target;
        CBattleActor* actor = g_session.m_enemies[index].m_battleObj;
        if (tgt) {
            if (tgt->m_illusion && !Rand(3)) {
                tgt = tgt->m_illusion;
            } else if (deed == 0 && !Rand(3)) {
                CBattleRecall* recall = GetWorld()->RandomRecall();
                if (recall)
                    tgt = recall;
            }
        }
        actor->Message(NULL, 0x273E, id, 0, 0);
        actor->Message(NULL, 0x2728, (intptr_t)&x, (intptr_t)&z, 0);
        actor->Message(NULL, 0x2727, (intptr_t)tgt, deed, 0);
    }
}

// Carry out the command the player picked in the battle menu.
// `index` is the row picked in the sub-menu.
void CArcturusFrame::DoCommand(int action, int index)
{
    int kind;
    m_action = action;
    m_game.m_target = m_game.m_menuActor;
    CBattleActor* target = m_game.m_target;

    switch (m_action)
    {
    case 1:     // defend
        m_game.m_battleView = 0;
        m_game.m_phaseStep = 0;
        m_game.m_lastTarget = NULL;
        m_game.m_menuActor->Message(NULL, 0x2727, (intptr_t)target, m_action, 0);
        break;

    case 2:     // move
        m_game.m_battleView = 4;
        m_groundCursor = 1;
        break;

    case 0:     // attack
        if (g_session.HasWeapon(m_game.m_menuActor->m_slot))
        {
            // BUG-BATTLE-031: do not enter target view if no targets remain.
            if (BuildTargets(0))
                m_game.m_battleView = 2;
        }
        else
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate.
            Message(NULL, 3, (intptr_t)"\xc0\xe5\xc2\xf8\xb5\xc8 \xb9\xab\xb1\xe2\xb0\xa1 \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9", 0, 0);
#else
            Message(NULL, 3, (intptr_t)Translate("\xc0\xe5\xc2\xf8\xb5\xc8 \xb9\xab\xb1\xe2\xb0\xa1 \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9"), 0, 0);
#endif
        break;

    case 9:     // magic
    {
        int why = 0;
        m_actionId = g_spells.m_ids[index];
        m_game.m_effectActor = NULL;
        if (g_magicTable.IsCooperative(m_actionId))
            m_game.m_effectActor = g_session.FindPartner(m_game.m_menuActor);
        if (m_game.m_effectActor)
            m_game.m_effectActor->Message(NULL, 0x2750, 0, 0, 0);
        if (g_session.CanCast(m_game.m_menuActor->m_slot, g_spells.m_ids[index], &why))
        {
            m_targetKind = g_magicTable.GetMagicTypeInfo(g_spells.m_ids[index])->targetType;
            m_game.m_menuActor->Message(NULL, 0x273E, m_actionId, 0, 0);
            switch (m_targetKind)
            {
            case 0:
                if (g_magicTable.GetMagicTypeInfo(g_spells.m_ids[index])->name == "\xb8\xae\xc0\xfa\xb7\xba\xbc\xc7")
                {
                    if (GetWorld()->m_party13C.size() >= 4)
#if defined(ARC_FAMILY_2001)
                        // The 2001 family does not translate.
                        Message(NULL, 3, (intptr_t)"\xbb\xe7\xbf\xeb\xc7\xd2 \xbc\xf6 \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9", 0, 0);
#else
                        Message(NULL, 3, (intptr_t)Translate("\xbb\xe7\xbf\xeb\xc7\xd2 \xbc\xf6 \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9"), 0, 0);
#endif
                    else
                    {
                        if (BuildTargets(3))
                            m_game.m_battleView = 3;
                        else
#if defined(ARC_FAMILY_2001)
                            // The 2001 family does not translate.
                            Message(NULL, 3, (intptr_t)"\xc4\xa1\xb7\xe1\xc7\xd2 \xb4\xeb\xbb\xf3\xc0\xcc \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9", 0, 0);
#else
                            Message(NULL, 3, (intptr_t)Translate("\xc4\xa1\xb7\xe1\xc7\xd2 \xb4\xeb\xbb\xf3\xc0\xcc \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9"), 0, 0);
#endif
                    }
                }
                else
                {
                    BuildTargets(1);
                    m_game.m_battleView = 3;
                }
                break;
            case 1:
                m_game.m_menuActor->Message(NULL, 0x2727, (intptr_t)target, m_action, 0);
                m_game.m_battleView = 0;
                m_game.m_phaseStep = 0;
                g_session.PayMagicCost(m_game.m_menuActor->m_slot, g_spells.m_ids[index]);
                break;
            case 2:
                // BUG-BATTLE-031: do not enter target view if no targets remain.
                if (BuildTargets(0))
                    m_game.m_battleView = 2;
                break;
            case 3:
                m_game.m_menuActor->Message(NULL, 0x2727, (intptr_t)target, m_action, 0);
                m_game.m_battleView = 0;
                m_game.m_phaseStep = 0;
                g_session.PayMagicCost(m_game.m_menuActor->m_slot, g_spells.m_ids[index]);
                break;
            case 4:
                m_game.m_battleView = 4;
                m_groundCursor = 1;
                break;
            case 5:
                m_game.m_menuActor->Message(NULL, 0x2727, (intptr_t)target, m_action, 0);
                m_game.m_battleView = 0;
                m_game.m_phaseStep = 0;
                g_session.PayMagicCost(m_game.m_menuActor->m_slot, g_spells.m_ids[index]);
                break;
            case 6:
                m_game.m_menuActor->Message(NULL, 0x2727, (intptr_t)target, m_action, 0);
                m_game.m_battleView = 0;
                m_game.m_phaseStep = 0;
                g_session.PayMagicCost(m_game.m_menuActor->m_slot, g_spells.m_ids[index]);
                break;
            }
        }
        else
        {
            if (why == 0)
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate.
                Message(NULL, 3, (intptr_t)"\xb8\xc5\xc1\xf7\xc6\xf7\xc0\xce\xc6\xae\xb0\xa1 \xba\xce\xc1\xb7\xc7\xd5\xb4\xcf\xb4\xd9", 0, 0);
#else
                Message(NULL, 3, (intptr_t)Translate("\xb8\xc5\xc1\xf7\xc6\xf7\xc0\xce\xc6\xae\xb0\xa1 \xba\xce\xc1\xb7\xc7\xd5\xb4\xcf\xb4\xd9"), 0, 0);
#endif
            else if (why == 1)
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate.
                Message(NULL, 3, (intptr_t)"\xb5\xf0\xbd\xba\xb8\xbb\xc0\xcc \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9", 0, 0);
#else
                Message(NULL, 3, (intptr_t)Translate("\xb5\xf0\xbd\xba\xb8\xbb\xc0\xcc \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9"), 0, 0);
#endif
            else if (why == 2)
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate.
                Message(NULL, 3, (intptr_t)"\xc5\xa9\xb7\xce\xb3\xaa\xc0\xd3\xc0\xcc \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9", 0, 0);
#else
                Message(NULL, 3, (intptr_t)Translate("\xc5\xa9\xb7\xce\xb3\xaa\xc0\xd3\xc0\xcc \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9"), 0, 0);
#endif
            else if (why == 3)
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate.
                Message(NULL, 3, (intptr_t)"\xc8\xd6\xbf\xbb\xc0\xcc \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9", 0, 0);
#else
                Message(NULL, 3, (intptr_t)Translate("\xc8\xd6\xbf\xbb\xc0\xcc \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9"), 0, 0);
#endif
            else
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate.
                Message(NULL, 3, (intptr_t)"\xc7\xf9\xb7\xc2 \xb8\xb6\xb9\xfd\xc0\xd4\xb4\xcf\xb4\xd9", 0, 0);
#else
                Message(NULL, 3, (intptr_t)Translate("\xc7\xf9\xb7\xc2 \xb8\xb6\xb9\xfd\xc0\xd4\xb4\xcf\xb4\xd9"), 0, 0);
#endif
        }
        break;
    }

    case 10:    // skill
        if (!g_session.HasWeapon(m_game.m_menuActor->m_slot))
        {
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate.
            Message(NULL, 3, (intptr_t)"\xc0\xe5\xc2\xf8\xb5\xc8 \xb9\xab\xb1\xe2\xb0\xa1 \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9", 0, 0);
#else
            Message(NULL, 3, (intptr_t)Translate("\xc0\xe5\xc2\xf8\xb5\xc8 \xb9\xab\xb1\xe2\xb0\xa1 \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9"), 0, 0);
#endif
            break;
        }
        if (g_session.CanUseSkill(m_game.m_menuActor->m_slot, g_skillList.m_ids[index]))
        {
            m_targetKind = g_skillTable.GetSkillTypeInfo(g_skillList.m_ids[index])->targetType;
            m_actionId = g_skillList.m_ids[index];
            m_game.m_menuActor->Message(NULL, 0x273E, m_actionId, 0, 0);
            switch (m_targetKind)
            {
            case 0:
                if (g_skillTable.GetSkillTypeInfo(m_actionId)->name == "\xbb\xe7\xc7\xf7_\xbb\xef\xb8\xaa\xc4\xa7\xbc\xfa(\xde\xe1\xfa\xec_\xdf\xb2\xd7\xd2\xf6\xdc\xe2\xfa)")
                {
                    if (GetWorld()->m_party13C.size() >= 4)
#if defined(ARC_FAMILY_2001)
                        // The 2001 family does not translate.
                        Message(NULL, 3, (intptr_t)"\xbb\xe7\xbf\xeb\xc7\xd2 \xbc\xf6 \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9", 0, 0);
#else
                        Message(NULL, 3, (intptr_t)Translate("\xbb\xe7\xbf\xeb\xc7\xd2 \xbc\xf6 \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9"), 0, 0);
#endif
                    else
                    {
                        if (BuildTargets(3))
                            m_game.m_battleView = 3;
                        else
#if defined(ARC_FAMILY_2001)
                            // The 2001 family does not translate.
                            Message(NULL, 3, (intptr_t)"\xc4\xa1\xb7\xe1\xc7\xd2 \xb4\xeb\xbb\xf3\xc0\xcc \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9", 0, 0);
#else
                            Message(NULL, 3, (intptr_t)Translate("\xc4\xa1\xb7\xe1\xc7\xd2 \xb4\xeb\xbb\xf3\xc0\xcc \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9"), 0, 0);
#endif
                    }
                }
                else
                {
                    m_game.m_battleView = 3;
                    BuildTargets(1);
                }
                break;
            case 1:
                m_game.m_menuActor->Message(NULL, 0x2727, (intptr_t)target, m_action, 0);
                m_game.m_battleView = 0;
                m_game.m_phaseStep = 0;
                g_session.PaySkillCost(m_game.m_menuActor->m_slot, g_skillList.m_ids[index]);
                break;
            case 2:
                // BUG-BATTLE-031: do not enter target view if no targets remain.
                if (BuildTargets(0))
                    m_game.m_battleView = 2;
                break;
            case 3:
                m_game.m_menuActor->Message(NULL, 0x2727, (intptr_t)target, m_action, 0);
                m_game.m_battleView = 0;
                m_game.m_phaseStep = 0;
                g_session.PaySkillCost(m_game.m_menuActor->m_slot, g_skillList.m_ids[index]);
                break;
            case 4:
                m_game.m_battleView = 4;
                m_groundCursor = 1;
                break;
            case 5:
                m_game.m_menuActor->Message(NULL, 0x2727, (intptr_t)target, m_action, 0);
                m_game.m_battleView = 0;
                m_game.m_phaseStep = 0;
                g_session.PaySkillCost(m_game.m_menuActor->m_slot, g_skillList.m_ids[index]);
                break;
            case 6:
                m_game.m_menuActor->Message(NULL, 0x2727, (intptr_t)target, m_action, 0);
                m_game.m_battleView = 0;
                m_game.m_phaseStep = 0;
                g_session.PaySkillCost(m_game.m_menuActor->m_slot, g_skillList.m_ids[index]);
                break;
            }
        }
        else
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate.
            Message(NULL, 3, (intptr_t)"\xbd\xba\xc5\xb3\xc6\xf7\xc0\xce\xc6\xae\xb0\xa1 \xba\xce\xc1\xb7\xc7\xd5\xb4\xcf\xb4\xd9", 0, 0);
#else
            Message(NULL, 3, (intptr_t)Translate("\xbd\xba\xc5\xb3\xc6\xf7\xc0\xce\xc6\xae\xb0\xa1 \xba\xce\xc1\xb7\xc7\xd5\xb4\xcf\xb4\xd9"), 0, 0);
#endif
        break;

    case 3:     // item
    {
        kind = g_itemTable.m_items[g_items.m_ids[index]]->m_type;
        if (kind != 7 && kind != 8 && kind != 9 && kind != 10 && kind != 11)
        {
            ShowError("Invalid Item Type");
            return;
        }
        m_targetKind = g_itemTable.m_items[g_items.m_ids[index]]->Get(0x10);
        m_actionId = g_items.m_ids[index];
        m_game.m_menuActor->Message(NULL, 0x273E, m_actionId, 0, 0);
        switch (m_targetKind)
        {
        case 0:
            if (g_itemTable.GetItem(m_actionId)->m_key == "\xbc\xbc\xc0\xcc\xc1\xf6")
            {
                if (GetWorld()->m_party13C.size() >= 4)
#if defined(ARC_FAMILY_2001)
                    // The 2001 family does not translate.
                    Message(NULL, 3, (intptr_t)"\xbb\xe7\xbf\xeb\xc7\xd2 \xbc\xf6 \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9", 0, 0);
#else
                    Message(NULL, 3, (intptr_t)Translate("\xbb\xe7\xbf\xeb\xc7\xd2 \xbc\xf6 \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9"), 0, 0);
#endif
                else
                {
                    if (BuildTargets(3))
                        m_game.m_battleView = 3;
                    else
#if defined(ARC_FAMILY_2001)
                        // The 2001 family does not translate.
                        Message(NULL, 3, (intptr_t)"\xc4\xa1\xb7\xe1\xc7\xd2 \xb4\xeb\xbb\xf3\xc0\xcc \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9", 0, 0);
#else
                        Message(NULL, 3, (intptr_t)Translate("\xc4\xa1\xb7\xe1\xc7\xd2 \xb4\xeb\xbb\xf3\xc0\xcc \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9"), 0, 0);
#endif
                }
            }
            else
            {
                BuildTargets(1);
                m_game.m_battleView = 3;
            }
            break;
        case 1:
            m_game.m_menuActor->Message(NULL, 0x2727, (intptr_t)target, m_action, 0);
            m_game.m_battleView = 0;
            m_game.m_phaseStep = 0;
            break;
        case 2:
            // BUG-BATTLE-031: do not enter target view if no targets remain.
            if (BuildTargets(0))
                m_game.m_battleView = 2;
            break;
        case 3:
            m_game.m_menuActor->Message(NULL, 0x2727, (intptr_t)target, m_action, 0);
            m_game.m_battleView = 0;
            m_game.m_phaseStep = 0;
            break;
        case 4:
            m_game.m_battleView = 4;
            m_groundCursor = 1;
            break;
        }
        break;
    }

    case 8:     // equip
        if (!g_session.Equip(m_game.m_menuActor->m_slot, g_items.m_ids[index]))
        {
#if defined(ARC_FAMILY_2001)
            // The 2001 family uses the item key
            // (+0x04; its ITM has no m_name) and the literal,
            // which starts with a space, with no Translate.
            std::string text = g_itemTable.m_items[g_items.m_ids[index]]->m_key
                             + " \xc0\xe5\xc2\xf8\xc7\xd2 \xbc\xf6 \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9";
#else
            std::string text = g_itemTable.m_items[g_items.m_ids[index]]->m_name
                             + Translate("\xc0\xe5\xc2\xf8\xc7\xd2 \xbc\xf6 \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9");
#endif
            Message(NULL, 3, (intptr_t)text.c_str(), 0, 0);
        }
        break;

    case 4:     // flee
        if (m_tables.m_neverFleeMsg.size())
        {
            m_action = 7;
            m_game.m_battleView = 0;
            m_game.m_menuActor->m_gauge = 0;
            int line = Rand(m_tables.m_neverFleeMsg.size());
            Message(NULL, 3, (intptr_t)m_tables.m_neverFleeMsg[line].c_str(), 0, 0);
        }
        else if (!g_session.TryEscape())
        {
            m_action = 7;
            m_game.m_battleView = 0;
            m_game.m_menuActor->m_gauge = 0;
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate.
            Message(NULL, 3, (intptr_t)"\xb5\xb5\xc1\xd6 \xbd\xc7\xc6\xd0", 0, 0);
#else
            Message(NULL, 3, (intptr_t)Translate("\xb5\xb5\xc1\xd6 \xbd\xc7\xc6\xd0"), 0, 0);
#endif
        }
        break;

    case 5:     // tactics
        ((CBattlePlayer*)m_game.m_menuActor)->m_char->m_tactic = index + 1;
        m_game.m_battleView = 0;
        m_game.m_phaseStep = 0;
        RunDecision(m_game.m_menuActor->m_slot, 1);
        break;
    }

    if (action == 7)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xbe\xb5\xbc\xf6\xbe\xf8\xb4\xc2\xb8\xde\xb4\xba\xbc\xb1\xc5\xc3\xbd\xc3\xb3\xaa\xb4\xc2\xb0\xe6\xb0\xed\xc0\xbd.wav");
#else
        PlayWave("slsuupnnmenulntksinanngngoum.wav");
#endif
    else
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xc0\xfc\xc5\xf5 \xb8\xde\xb4\xba \xbc\xb1\xc5\xc3\xbd\xc3 \xb3\xaa\xb4\xc2 \xbc\xd2\xb8\xae.wav");
#else
        PlayWave("jutu menu lntksi nann cwri.wav");
#endif
}

// The phase handler, run once per
// battle frame. The first switch places the camera, the second reads the
// player's input.
void CArcturusFrame::UpdatePhase()
{
    // The edge-pan offsets of phases 2 to 4.
    // Zero-initialised: they sit in the second .bss group, before g_frame.
    static float offX = 0;
    static float ux = 0;
    static float panZ = 0;
    static float vx = 0;
    float head;
    float elev;
    float sc = 4.86f;
    int h = 350;
    float zoom;
    float cdist;

    switch (m_game.m_battleView) {
    case 5:
    {
        head = ((C3dView*)GetView())->GetYaw();
        cdist = 35 - m_game.m_actingMember->Distance2d(m_game.m_target->m_pos.x, m_game.m_target->m_pos.z);
        if (cdist < 0)
            cdist = 0;
        if (m_4C4)
            h = 190;
        float fit = (float)abs((int)(m_game.m_actingMember->m_pos.x - m_game.m_target->m_pos.x)) * sc;
        // Parenthesised arms: VC6 then loads them through the FPU (fld/fstp) as the original does.
        float y5 = m_game.m_actingMember->m_pos.y <= m_game.m_target->m_pos.y
                   ? (m_game.m_actingMember->m_pos.y) : (m_game.m_target->m_pos.y);
        // The float on the left (also below): the 2001 family's /O2 build compares with
        // fld + fcomp st(1); the /Od builds
        // compile either order to the same object.
        if (fit < h)
            fit = h;
        float ox = -cdist * sin(DegToRad(head));
        float oz = cdist * cos(DegToRad(head));
        ((CArcturusView*)GetView())->UpdateBattleAt(
            (m_game.m_actingMember->m_destX + m_game.m_target->m_pos.x) / 2 + ox, y5,
            (m_game.m_actingMember->m_destZ + m_game.m_target->m_pos.z) / 2 + oz, fit);
        break;
    }
    case 0:
        if (m_eventActor && m_eventRunning) {
            head = ((C3dView*)GetView())->GetYaw();
            cdist = 35.0f;
            if (cdist < 0)
                cdist = 0;
            h = 190;
            float zoomE = h;
            float yE = m_eventActor->m_pos.y;
            ((CArcturusView*)GetView())->UpdateBattleAt(m_eventActor->m_pos.x, yE, m_eventActor->m_pos.z, zoomE);
        } else {
            head = ((C3dView*)GetView())->GetYaw();
            cdist = 35 - m_game.m_actingMember->Distance2d(m_game.m_target->m_pos.x, m_game.m_target->m_pos.z);
            if (cdist < 0)
                cdist = 0;
            if (m_4C4)
                h = 190;
            float zoom0 = (float)abs((int)(m_game.m_actingMember->m_pos.x - m_game.m_target->m_pos.x)) * sc;
            float ymin = m_game.m_actingMember->m_pos.y <= m_game.m_target->m_pos.y
                       ? (m_game.m_actingMember->m_pos.y) : (m_game.m_target->m_pos.y);
            if (zoom0 < h)
                zoom0 = h;
            ((CArcturusView*)GetView())->UpdateBattleAt(
                (m_game.m_actingMember->m_pos.x + m_game.m_target->m_pos.x) / 2, ymin,
                (m_game.m_actingMember->m_pos.z + m_game.m_target->m_pos.z) / 2, zoom0);
        }
        break;
    case 1:
        ((CArcturusView*)GetView())->UpdateBattleAt(m_game.m_menuActor->m_pos.x,
            m_game.m_menuActor->m_pos.y, m_game.m_menuActor->m_pos.z, 250.0f);
        break;
    case 2:
    case 3:
    {
        zoom = (float)abs((int)(m_game.m_actingMember->m_pos.x - m_game.m_target->m_pos.x)) * sc;
        elev = m_game.m_actingMember->m_pos.y <= m_game.m_target->m_pos.y
            ? (m_game.m_actingMember->m_pos.y) : (m_game.m_target->m_pos.y);
        if (zoom < h - elev)
            zoom = h - elev;
        if (g_keyPad->GetButton(8) == 1 || g_keyPad->GetButton(8) == 2)
            zoom += 150.0f;
        else if (g_keyPad->GetButton(9) == 1 || g_keyPad->GetButton(9) == 2)
            zoom -= 150.0f;
        int mx = g_mouse.GetX();
        int my = g_mouse.GetY();
        float look = ((C3dView*)GetView())->GetYaw();
        if (mx < 3) {
            offX = sin(DegToRad(look + 270.0f)) * (zoom * 23 / 250);
            ux = -cos(DegToRad(look + 270.0f)) * (zoom * 23 / 250);
        } else if (mx >= m_rc->m_width - 3) {
            offX = sin(DegToRad(look + 90.0f)) * (zoom * 23 / 250);
            ux = -cos(DegToRad(look + 90.0f)) * (zoom * 23 / 250);
        }
        if (my < 3) {
            panZ = sin(DegToRad(look + 180.0f)) * (zoom * 23 / 250);
            vx = -cos(DegToRad(look + 180.0f)) * (zoom * 23 / 250);
        } else if (my >= m_rc->m_height - 3) {
            panZ = sin(DegToRad(look + 0.0f)) * (zoom * 23 / 250);
            vx = -cos(DegToRad(look + 0.0f)) * (zoom * 23 / 250);
        }
        if (mx > m_rc->m_width * 5 / 12 && mx < m_rc->m_width * 7 / 12) {
            offX = 0;
            ux = 0;
        }
        if (my > m_rc->m_height * 5 / 12 && my < m_rc->m_height * 7 / 12) {
            panZ = 0;
            vx = 0;
        }
        ((CArcturusView*)GetView())->UpdateBattleAt(
            (m_game.m_menuActor->m_pos.x + m_game.m_target->m_pos.x) / 2 + panZ + offX,
            m_game.m_menuActor->m_pos.y,
            (m_game.m_menuActor->m_pos.z + m_game.m_target->m_pos.z) / 2 + ux + vx, zoom);
        break;
    }
    case 4:
    {
        zoom = 250.0f;
        if (g_keyPad->GetButton(8) == 1 || g_keyPad->GetButton(8) == 2)
            zoom += 150.0f;
        else if (g_keyPad->GetButton(9) == 1 || g_keyPad->GetButton(9) == 2)
            zoom -= 150.0f;
        int mx = g_mouse.GetX();
        int my = g_mouse.GetY();
        float look = ((C3dView*)GetView())->GetYaw();
        if (mx < 3) {
            offX = sin(DegToRad(look + 270.0f)) * (zoom * 23 / 250);
            ux = -cos(DegToRad(look + 270.0f)) * (zoom * 23 / 250);
        } else if (mx >= m_rc->m_width - 3) {
            offX = sin(DegToRad(look + 90.0f)) * (zoom * 23 / 250);
            ux = -cos(DegToRad(look + 90.0f)) * (zoom * 23 / 250);
        }
        if (my < 3) {
            panZ = sin(DegToRad(look + 180.0f)) * (zoom * 23 / 250);
            vx = -cos(DegToRad(look + 180.0f)) * (zoom * 23 / 250);
        } else if (my >= m_rc->m_height - 3) {
            panZ = sin(DegToRad(look + 0.0f)) * (zoom * 23 / 250);
            vx = -cos(DegToRad(look + 0.0f)) * (zoom * 23 / 250);
        }
        if (mx > m_rc->m_width * 5 / 12 && mx < m_rc->m_width * 7 / 12) {
            offX = 0;
            ux = 0;
        }
        if (my > m_rc->m_height * 5 / 12 && my < m_rc->m_height * 7 / 12) {
            panZ = 0;
            vx = 0;
        }
        ((CArcturusView*)GetView())->UpdateBattleAt(
            (m_game.m_menuActor->m_pos.x + m_game.m_target->m_pos.x) / 2 + panZ + offX,
            m_game.m_menuActor->m_pos.y,
            (m_game.m_menuActor->m_pos.z + m_game.m_target->m_pos.z) / 2 + ux + vx, zoom);
        break;
    }
    }

    if ((m_game.m_battleView == 1 || m_game.m_battleView == 2
         || m_game.m_battleView == 3 || m_game.m_battleView == 4)
        && !g_session.IsEnemyStanding())
    {
        g_battleDesk.DeleteAll();
        m_groundCursor = false;
        m_4CC = 0;
        m_4C8 = 0;
        m_game.m_battleView = 0;
        m_game.m_phaseStep = 0;
    }

    switch (m_game.m_battleView) {
    case 8:
        if (m_game.m_phaseStep == 0) {
            m_game.m_fade = 10;
            m_game.m_fadeTime = 0;
            m_game.m_darkFrom = m_game.m_darkTo;
            m_game.m_darkTo = 0xC0;
            float x = m_game.m_centerX + m_game.m_fieldSize;
            float z = m_game.m_centerZ + m_game.m_fieldSize;
            std::list<CBattlePlayer*>& pals = GetWorld()->m_party13C;
            std::list<CBattlePlayer*>::iterator it = pals.begin();
            while (it != pals.end()) {
                if ((*it)->m_state != BATTLE_STATE_DOWN && (*it)->m_state != 0x2760) {
                    (*it)->Message(NULL, 0x2728, (intptr_t)&x, (intptr_t)&z, 0);
                    (*it)->Message(NULL, 0x271D, 0, 0, 0);
                }
                it++;
            }
        }
        {
            std::list<CBattlePlayer*>& party = GetWorld()->m_party13C;
            std::list<CBattlePlayer*>::iterator it = party.begin();
            while (it != party.end()) {
                (*it)->m_gauge = 0;
                (*it)->Update();
                it++;
            }
        }
        if (m_game.m_phaseStep > 35) {
            m_game.m_fade = 11;
            m_game.m_fadeTime = 0;
            m_game.m_battleView = 9;
        }
        m_game.m_phaseStep++;
        break;
    case 7:
        g_brightness -= 0.05f;
        if (g_brightness < 0.3f)
            g_brightness = 0.3f;
        m_game.m_phaseStep++;
        if (m_game.m_phaseStep > m_game.m_phaseArg) {
            m_game.m_battleView = 0;
            m_game.m_phaseStep = 0;
        }
        break;
    case 5: {
        // The 64.0f comes from this file's own constant; a literal would be shared with display's.
        static const float kState64 = 64.0f;
        if (m_game.m_stateTime > kState64) {
            m_game.m_battleView = 0;
            m_game.m_phaseStep = 0;
        }
        break;
    }
    case 0:
        if (m_game.m_phaseStep == 0)
            m_game.m_keyHeld = 0;
        if (g_keyPad->GetButton(4) == 1 || g_mouse.GetLeftButton() == 1 || g_mouse.GetLeftButton() == 4)
            m_game.m_keyHeld = 1;
        if (g_brightness < 1.0f)
            g_brightness += 0.007f;
        if (g_brightness > 1.0f)
            g_brightness = 1.0f;
        m_game.m_phaseStep++;
        break;
    case 1:
        g_battleDesk.Pump();
        break;
    case 2:
    {
        int over = TargetCursor();
        if (g_keyPad->GetButton(4) == 1 || (g_mouse.GetLeftButton() == 1 && over)) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xc0\xfc\xc5\xf5\xb8\xde\xb4\xba \xbc\xb1\xc5\xc3 \xc8\xc4 \xb0\xf8\xb0\xdd\xc7\xcf\xb0\xc5\xb3\xaa \xb8\xb6\xb9\xfd \xb0\xc9 \xc4\xb3\xb8\xaf\xc5\xcd\xb8\xa6 \xbc\xb1\xc5\xc3\xc7\xd2 \xb6\xa7\xc0\xc7 \xbc\xd2\xb8\xae.wav");
#else
            PlayWave("jutumenu lntk hu attkhakena mabp gl charicll lntkgf deui cwri.wav");
#endif
            m_game.m_battleView = 0;
            m_game.m_phaseStep = 0;
            if (!m_game.m_targets[m_game.m_targetCursor]->m_isParty)
                m_game.m_lastTarget = m_game.m_targets[m_game.m_targetCursor];
            int full = 0;
            if (m_action == 0) {
                if (g_session.m_chars[g_session.m_party[m_game.m_menuActor->m_slot]].m_gauge == 100)
                    full = 1;
            }
            m_game.m_menuActor->Message(NULL, 0x2727, (intptr_t)m_game.m_targets[m_game.m_targetCursor], m_action, full);
            if (m_action == 10)
                g_session.PaySkillCost(m_game.m_menuActor->m_slot, m_game.m_menuActor->m_skillId);
            else if (m_action == 9)
                g_session.PayMagicCost(m_game.m_menuActor->m_slot, m_game.m_menuActor->m_skillId);
        }
        m_game.m_target = m_game.m_targets[m_game.m_targetCursor];
        break;
    }
    case 3:
    {
        int over = TargetCursor();
        if (g_keyPad->GetButton(4) == 1 || (g_mouse.GetLeftButton() == 1 && over)) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xc0\xfc\xc5\xf5\xb8\xde\xb4\xba \xbc\xb1\xc5\xc3 \xc8\xc4 \xb0\xf8\xb0\xdd\xc7\xcf\xb0\xc5\xb3\xaa \xb8\xb6\xb9\xfd \xb0\xc9 \xc4\xb3\xb8\xaf\xc5\xcd\xb8\xa6 \xbc\xb1\xc5\xc3\xc7\xd2 \xb6\xa7\xc0\xc7 \xbc\xd2\xb8\xae.wav");
#else
            PlayWave("jutumenu lntk hu attkhakena mabp gl charicll lntkgf deui cwri.wav");
#endif
            m_game.m_battleView = 0;
            m_game.m_phaseStep = 0;
            int full = 0;
            if (m_action == 0) {
                if (g_session.m_chars[g_session.m_party[m_game.m_menuActor->m_slot]].m_gauge == 100)
                    full = 1;
            }
            m_game.m_menuActor->Message(NULL, 0x2727, (intptr_t)m_game.m_targets[m_game.m_targetCursor], m_action, full);
            if (m_action == 10)
                g_session.PaySkillCost(m_game.m_menuActor->m_slot, m_game.m_menuActor->m_skillId);
            else if (m_action == 9)
                g_session.PayMagicCost(m_game.m_menuActor->m_slot, m_game.m_menuActor->m_skillId);
        }
        m_game.m_target = m_game.m_targets[m_game.m_targetCursor];
        break;
    }
    case 4:
    {
        float x;
        float z;
        GroundCursor(&x, &z);
        if (g_keyPad->GetButton(4) == 1 || g_mouse.GetLeftButton() == 1) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xc0\xfc\xc5\xf5\xb8\xde\xb4\xba \xbc\xb1\xc5\xc3 \xc8\xc4 \xb0\xf8\xb0\xdd\xc7\xcf\xb0\xc5\xb3\xaa \xb8\xb6\xb9\xfd \xb0\xc9 \xc4\xb3\xb8\xaf\xc5\xcd\xb8\xa6 \xbc\xb1\xc5\xc3\xc7\xd2 \xb6\xa7\xc0\xc7 \xbc\xd2\xb8\xae.wav");
#else
            PlayWave("jutumenu lntk hu attkhakena mabp gl charicll lntkgf deui cwri.wav");
#endif
            m_groundCursor = false;
            m_game.m_menuActor->Message(NULL, 0x2728, (intptr_t)&x, (intptr_t)&z, 0);
            m_4CC = 0;
            m_4C8 = 0;
            switch (m_action) {
            case 2:
            case 9:
            case 10:
                m_game.m_battleView = 0;
                m_game.m_phaseStep = 0;
                m_game.m_menuActor->Message(NULL, 0x2727, (intptr_t)m_game.m_targets[m_game.m_targetCursor], m_action, 0);
                break;
            default:
                ShowError("Error In\t( case BM_SELECT_GROUND )");
            }
            if (m_action == 10)
                g_session.PaySkillCost(m_game.m_menuActor->m_slot, m_game.m_menuActor->m_skillId);
            else if (m_action == 9)
                g_session.PayMagicCost(m_game.m_menuActor->m_slot, m_game.m_menuActor->m_skillId);
        }
        break;
    }
    }
}

// The battle frame counter. UpdateBattle adds one every frame;
// the HUD blinks with it. Defined here, after UpdatePhase,
// because the original has it after UpdatePhase's statics (see above).
int g_frame = 0;

// Fills the target candidate list. Mode 0:
// the enemies, then the party members other than the menu actor that
// are stoned or panicked; mode 1: the party; mode 3: the dead members
// of the second party list (returns 0 when there are none).
int CArcturusFrame::BuildTargets(int mode)
{
    m_game.m_targetCount = 0;
    for (int i = 0; i < 12; i++)
        m_game.m_targets[i] = NULL;

    if (mode == 0) {
        int cnt = 0;
        std::list<CBattleEnemy*>& mobs = GetWorld()->m_foes;
        // BUG-BATTLE-007: the target list offers enemies that are already fading (0x2750) or gone (0x2760).
        for (std::list<CBattleEnemy*>::iterator e = mobs.begin(); e != mobs.end(); e++) {
            if ((*e)->m_state != ENEMY_DYING && (*e)->m_state != BATTLE_STATE_DOWN
                && (*e)->m_state != 0x2750 && (*e)->m_state != 0x2760) {
                m_game.m_targets[cnt] = *e;
                cnt++;
            }
        }
        std::list<CBattlePlayer*>& party = GetWorld()->m_party13C;
        for (std::list<CBattlePlayer*>::iterator p = party.begin(); p != party.end(); p++) {
            if ((*p)->m_state != ENEMY_DYING && (*p)->m_state != BATTLE_STATE_DOWN
                && m_game.m_menuActor != *p
                && ((*p)->m_char->m_status & 0x20 || (*p)->m_char->m_status & 8)) {
                m_game.m_targets[cnt] = *p;
                cnt++;
            }
        }
        // BUG-BATTLE-031: an empty target list when a turn opens on the last kill crashes Attack.
        if (cnt == 0)
            return 0;
        m_game.m_targetCount = cnt;
        if (m_game.m_lastTarget) {
            m_game.m_targetCursor = 0;
            for (int j = 0; j < m_game.m_targetCount; j++) {
                if (m_game.m_lastTarget == m_game.m_targets[j])
                    m_game.m_targetCursor = j;
            }
        } else {
            m_game.m_targetCursor = 0;
            m_game.m_lastTarget = m_game.m_targets[0];
        }
    } else if (mode == 1) {
        int cnt = 0;
        std::list<CBattlePlayer*>& party = GetWorld()->m_party13C;
        for (std::list<CBattlePlayer*>::iterator pit = party.begin(); pit != party.end(); pit++) {
            if ((*pit)->m_state != ENEMY_DYING && (*pit)->m_state != BATTLE_STATE_DOWN) {
                m_game.m_targets[cnt] = *pit;
                cnt++;
            }
        }
        m_game.m_targetCount = cnt;
        if (m_game.m_turnMember) {
            m_game.m_targetCursor = 0;
            for (int j = 0; j < m_game.m_targetCount; j++) {
                if (m_game.m_turnMember == m_game.m_targets[j])
                    m_game.m_targetCursor = j;
            }
        } else {
            m_game.m_targetCursor = 0;
        }
    } else if (mode == 3) {
        int cnt = 0;
        std::list<CBattlePlayer*>& party = GetWorld()->m_party148;
        for (std::list<CBattlePlayer*>::iterator pit = party.begin(); pit != party.end(); pit++) {
            if ((*pit)->m_state == BATTLE_STATE_DOWN) {
                m_game.m_targets[cnt] = *pit;
                cnt++;
            }
        }
        if (cnt == 0)
            return 0;
        m_game.m_targetCount = cnt;
        m_game.m_targetCursor = 0;
    }
    return 1;
}

// The battle ground cursor. Picks the .gat cell under the mouse, or moves a cell offset
// with the arrow buttons, turned by the camera yaw. Stores the cell in
// m_cursorX/m_cursorZ and its centre in map units in *x, *z. A blocked
// cell (attribute type 1) clears the cell to (0, 0).
void CArcturusFrame::GroundCursor(float* x, float* z)
{
    static bool s_mouse = true;     // 00673460

    *z = 0;
    *x = 0;

    bool key = false;
    if (g_keyPad->GetButton(1) == 1 || g_keyPad->GetButton(1) == 4)
        key = true;
    if (g_keyPad->GetButton(2) == 1 || g_keyPad->GetButton(2) == 4)
        key = true;
    if (g_keyPad->GetButton(0) == 1 || g_keyPad->GetButton(0) == 4)
        key = true;
    if (g_keyPad->GetButton(3) == 1 || g_keyPad->GetButton(3) == 4)
        key = true;

#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA)
    // RotP and China: on the field (state 0)
    // always stay in mouse mode so UpdateField can pick a cell.
    if (g_mouse.GetDX() || g_mouse.GetDY() || m_game.m_state == 0)
        s_mouse = true;
    else if (key)
        s_mouse = false;
#else
    if (g_mouse.GetDX() || g_mouse.GetDY())
        s_mouse = true;
    else if (key)
        s_mouse = false;
#endif

    if (s_mouse)
    {
        m_4CC = 0;
        m_4C8 = 0;
        CScreenPoint xy((float)g_mouse.GetX(), (float)g_mouse.GetY());
        C3dGroundPickInfo* tri = g_groundPick.Pick(xy);
        if (tri)
        {
            CCellIndex cell = tri->GetCell();
            m_cursorX = cell.x;
            m_cursorZ = cell.z;
            C3dGround* floor = GetWorld()->m_ground;
            int ts = floor->m_tileSize;
            int w = floor->m_width;
            int h = floor->m_height;
            *x = (cell.x - w / 2) * ts + ts / 2;
            *z = (cell.z - h / 2) * ts + ts / 2;
        }
    }
    else
    {
        int dir = -1;
        if (g_keyPad->GetButton(1) == 1 || g_keyPad->GetButton(1) == 4)
            dir = 2;
        else if (g_keyPad->GetButton(2) == 1 || g_keyPad->GetButton(2) == 4)
            dir = 6;
        else if (g_keyPad->GetButton(0) == 1 || g_keyPad->GetButton(0) == 4)
            dir = 4;
        else if (g_keyPad->GetButton(3) == 1 || g_keyPad->GetButton(3) == 4)
            dir = 0;

        if (dir != -1)
        {
            float yaw = ((C3dView*)GetView())->GetYaw();
            if (yaw < 22.5 && yaw > 337.5)
                dir -= 0;
            else if (yaw < 67.5 && yaw > 22.5)
                dir -= 1;
            else if (yaw < 112.5 && yaw > 67.5)
                dir -= 2;
            else if (yaw < 157.5 && yaw > 112.5)
                dir -= 3;
            else if (yaw < 202.5 && yaw > 157.5)
                dir -= 4;
            else if (yaw < 247.5 && yaw > 202.5)
                dir -= 5;
            else if (yaw < 292.5 && yaw > 247.5)
                dir -= 6;
            else if (yaw < 337.5 && yaw > 292.5)
                dir -= 7;
            if (dir < 0)
                dir += 8;
        }

        switch (dir)
        {
        case 0:
            m_4CC--;
            break;
        case 1:
            m_4C8--;
            m_4CC--;
            break;
        case 2:
            m_4C8--;
            break;
        case 3:
            m_4C8--;
            m_4CC++;
            break;
        case 4:
            m_4CC++;
            break;
        case 5:
            m_4CC++;
            m_4C8++;
            break;
        case 6:
            m_4C8++;
            break;
        case 7:
            m_4C8++;
            m_4CC--;
            break;
        }

        if (m_4C8 > 13)
            m_4C8 = 13;
        if (m_4C8 < -13)
            m_4C8 = -13;
        if (m_4CC > 13)
            m_4CC = 13;
        if (m_4CC < -13)
            m_4CC = -13;

        CScreenPoint centre((float)m_rc->m_halfWidth, (float)m_rc->m_halfHeight);
        C3dGroundPickInfo* tri = g_groundPick.Pick(centre);
        if (tri)
        {
            CCellIndex cell = tri->GetCell();
            cell.x += m_4C8;
            cell.z += m_4CC;
            m_cursorX = cell.x;
            m_cursorZ = cell.z;
            C3dGround* floor = GetWorld()->m_ground;
            int ts = floor->m_tileSize;
            int w = floor->m_width;
            int h = floor->m_height;
            *x = (cell.x - w / 2) * ts + ts / 2;
            *z = (cell.z - h / 2) * ts + ts / 2;
        }
    }

#if !defined(ARC_FAMILY_2001)
    // The 2001 family's GroundCursor never calls
    // C3dAttr::GetCellType; both branches end with the *x / *z stores.
    if (GetWorld()->m_attr->GetCellType(*x, *z) == 1)
    {
        // BUG-GFX-019: use -1 as the "no cursor" sentinel instead of (0, 0).
        m_cursorX = -1;
        m_cursorZ = -1;
    }
#endif
}

// Ten ints in this file's .data, right after GroundCursor's
// s_mouse and before the file's string literals. Nothing in
// the image refers to them. Values are the original bytes.
int g_combatUnrefTable[10] = { 17, 12, 16, 15, 17, 16, 16, 16, 16, 15 };

// The target cursor. A mouse move over a battle actor (pick kind 5) puts the
// cursor on that actor's entry; button 0 moves back and button 3 forward,
// wrapping. Returns nonzero while the mouse is over an actor or a model,
// which lets a click confirm.
int CArcturusFrame::TargetCursor()
{
    float scale = 4.86f;             // unused
    int   dist = 350;               // unused
    CActor* actor = 0;
    CActor* mdl = 0;

    if (g_pickList.HitTest(g_mouse.GetX(), g_mouse.GetY(), &actor, &mdl) == 5
        && (g_mouse.GetDX() || g_mouse.GetDY()))
    {
        for (int i = 0; i < m_game.m_targetCount; i++)
        {
            if (m_game.m_targets[i] == actor)
            {
                m_game.m_targetCursor = i;
                break;
            }
        }
    }

    if (g_keyPad->GetButton(0) == 1 || g_keyPad->GetButton(0) == 4)
        m_game.m_targetCursor--;
    if (g_keyPad->GetButton(3) == 1 || g_keyPad->GetButton(3) == 4)
        m_game.m_targetCursor++;
    if (m_game.m_targetCursor < 0)
        m_game.m_targetCursor = m_game.m_targetCount - 1;
    if (m_game.m_targetCursor > m_game.m_targetCount - 1)
        m_game.m_targetCursor = 0;

    if (actor || mdl)
        return 1;
    return 0;
}

// The battle HUD: the party panels, the card
// of the member whose turn it is, the target card, the turn bar and the
// debug overlay.
void CArcturusFrame::DrawBattleHud()
{
    static int zzzFrame = 0;           // 00E2A938 the 3D target card's frame

    if (!m_noEvent)
        return;
    if (m_game.m_battleView == 8 || m_game.m_battleView == 9)
        return;

    int h = m_rc->m_height;
    int half = m_rc->m_halfWidth;
    std::list<CBattlePlayer*>* party = &GetWorld()->m_party13C;
    std::list<CBattleEnemy*>* enmy = &GetWorld()->m_foes;

    if (m_comboTimer > 0 && m_comboHits > 1 && m_comboShown > 1)
        DrawBattleNumber(m_rc, 10, 150, m_comboHits);

    CActRes* act = (CActRes*)GetResMgr()->Get("system/battle.act");
    CSprRes* gfx = (CSprRes*)GetResMgr()->Get("system/battle.spr");

    // The party panels, 155 pixels apart.
    int i = 0;
    for (std::list<CBattlePlayer*>::iterator pit = party->begin(); pit != party->end(); pit++)
    {
        CBattlePlayer* pc = *pit;
        int id = pc->m_charId;
        if (id == 0 || id == 9)
            m_rc->DrawAct(i * 155 + half - 238, h - 23, act, gfx, 0, 0, 1.0f, 0, 0xFFFFFFFF, 1);
        else if (id == 3)
            m_rc->DrawAct(i * 155 + half - 238, h - 23, act, gfx, 1, 0, 1.0f, 0, 0xFFFFFFFF, 1);
        else
            m_rc->DrawAct(i * 155 + half - 238, h - 23, act, gfx, 2, 0, 1.0f, 0, 0xFFFFFFFF, 1);

        int fill = pc->m_char->m_sp1 * 22 / pc->m_char->m_maxSp1;
        if (fill != 22)
        {
            m_rc->DrawAct(i * 155 + half - 192, h - 95, act, gfx, 5, 22 - fill, 1.0f, 0, 0xFFFFFFFF, 1);
            m_rc->DrawAct(i * 155 + half - 192, h - 94, act, gfx, 5, 22 - fill, 1.0f, 0, 0xFFFFFFFF, 1);
        }
        fill = pc->m_char->m_sp2 * 22 / pc->m_char->m_maxSp2;
        if (fill != 22)
        {
            m_rc->DrawAct(i * 155 + half - 192, h - 78, act, gfx, 5, 22 - fill, 1.0f, 0, 0xFFFFFFFF, 1);
            m_rc->DrawAct(i * 155 + half - 192, h - 77, act, gfx, 5, 22 - fill, 1.0f, 0, 0xFFFFFFFF, 1);
        }
        fill = pc->m_char->m_sp3 * 22 / pc->m_char->m_maxSp3;
        if (fill != 22)
        {
            m_rc->DrawAct(i * 155 + half - 192, h - 61, act, gfx, 5, 22 - fill, 1.0f, 0, 0xFFFFFFFF, 1);
            m_rc->DrawAct(i * 155 + half - 192, h - 60, act, gfx, 5, 22 - fill, 1.0f, 0, 0xFFFFFFFF, 1);
        }

        // The MP and HP bars: black covers the empty part; a restored
        // pool flashes white.
        RECT r;
        if (pc->m_bpFlash && (g_frame / 5) % 2 == 0)
        {
            r.top = h - 51;
            r.bottom = h - 48;
            r.left = i * 155 + half - 288;
            r.right = i * 155 + half - 182;
            m_rc->FillRect(&r, 0xFFFFFFFF, 0xFFFFFFFF);
        }
        else
        {
            r.top = h - 51;
            r.bottom = h - 48;
            if (pc->m_char->GetMaxBp())
                r.left = i * 155 + pc->m_char->m_mp * 106 / pc->m_char->GetMaxBp() + half - 288;
            else
                r.left = i * 155 + half - 288;
            r.right = i * 155 + half - 182;
            m_rc->FillRect(&r, 0xFF000000, 0xFF000000);
        }
        if (pc->m_hpFlash && (g_frame / 5) % 2 == 0)
        {
            r.top = h - 24;
            r.bottom = h - 21;
            r.left = i * 155 + half - 288;
            r.right = i * 155 + half - 182;
            m_rc->FillRect(&r, 0xFFFFFFFF, 0xFFFFFFFF);
        }
        else
        {
            r.top = h - 24;
            r.bottom = h - 21;
            r.left = i * 155 + pc->m_char->m_hp * 106 / pc->m_char->m_maxHp + half - 288;
            r.right = i * 155 + half - 182;
            m_rc->FillRect(&r, 0xFF000000, 0xFF000000);
        }

        if ((g_frame / 5) % 2 == 0 && pc->IsBpLow())
        {
            DrawBattleDigitsRight(m_rc, i * 155 + half - 222, h - 27, pc->m_char->m_mp, 2);
            DrawBattleDigitsRight(m_rc, i * 155 + half - 184, h - 27, pc->m_char->GetMaxBp(), 1);
        }
        else
        {
            DrawBattleDigitsRight(m_rc, i * 155 + half - 222, h - 27, pc->m_char->m_mp, 0);
            DrawBattleDigitsRight(m_rc, i * 155 + half - 184, h - 27, pc->m_char->GetMaxBp(), 1);
        }
        if ((g_frame / 5) % 2 == 0 && pc->IsHpLow())
        {
            DrawBattleDigitsRight(m_rc, i * 155 + half - 222, h - 1, pc->m_char->m_hp, 2);
            DrawBattleDigitsRight(m_rc, i * 155 + half - 184, h - 1, pc->m_char->m_maxHp, 1);
        }
        else
        {
            DrawBattleDigitsRight(m_rc, i * 155 + half - 222, h - 1, pc->m_char->m_hp, 0);
            DrawBattleDigitsRight(m_rc, i * 155 + half - 184, h - 1, pc->m_char->m_maxHp, 1);
        }

        // The status icons, four to a row. Bits 0 to 2 share icon 0.
        int flags = pc->m_char->m_status;
        if (flags)
        {
            int n = 0;
            for (int b = 0; b < 8; b++)
            {
                if (flags & 1)
                {
                    int icon;
                    if (b >= 3)
                        icon = b - 2;
                    else
                        icon = 0;
                    if (icon == 0)
                        n = 0;
                    m_rc->DrawSpr(i * 155 + n % 4 * 25 + half - 277, h - 137 - n / 4 * 25,
                                  (CSprRes*)GetResMgr()->Get("system/abnormal.spr"), icon, 0xFFFFFFFF);
                    n++;
                }
                flags >>= 1;
            }
        }
        i++;
    }

    // The card of the member whose turn it is.
    int pcx = half - 300;
    if (m_game.m_turnMember)
    {
        CBattlePlayer* mem = (CBattlePlayer*)m_game.m_turnMember;
        std::string apath(mem->m_char->m_engName);
        std::string spath(mem->m_char->m_engName);
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        apath = "\xc1\xd6\xbf\xac\xb1\xde\\\xc7\xca\xb5\xe5\\" + apath;
        spath = "\xc1\xd6\xbf\xac\xb1\xde\\\xc7\xca\xb5\xe5\\" + spath;
#else
        apath = "juyeon\\fild\\" + apath;
        spath = "juyeon\\fild\\" + spath;
#endif
        if (mem->m_charId == 0)
        {
            apath += ".act";
            spath += ".spr";
        }
        else
        {
            apath += ".act";
            spath += ".spr";
        }
        CActRes* pa = (CActRes*)GetResMgr()->Get(apath.c_str());
        CSprRes* psr = (CSprRes*)GetResMgr()->Get(spath.c_str());
        m_rc->DrawAct(pcx + 50, 90, pa, psr, 0, 0, 1.0f, 0, 0xFFFFFFFF, 1);
        m_rc->DrawAct(pcx + 13, 104, act, gfx, 0x1D, 0, 1.0f, 0, 0xFFFFFFFF, 1);

        RECT r;
        r.top = 96;
        r.bottom = r.top + 5;
        r.left = pcx + 15;
        r.right = pcx + 82;
        m_rc->FillRect(&r, 0x88888888, 0x88888888);
        r.left = pcx + 15;
        r.right = pcx + mem->m_char->m_gauge * 68 / 100 + 14 < pcx + 82
                ? pcx + mem->m_char->m_gauge * 68 / 100 + 14 : pcx + 82;
        if (mem->m_char->m_gauge == 100)
        {
            if ((g_frame / 5) % 2 == 0)
                m_rc->FillRect(&r, 0xAAFF0000, 0xAAFF0000);
            m_rc->DrawAct(pcx + 13, 104, act, gfx, 0x1F, Rand(2), 1.0f, 0, 0xFFFFFFFF, 1);
        }
        else
        {
            m_rc->FillRect(&r, 0xAAFF0000, 0xAAFF0000);
            m_rc->DrawAct(pcx + 13, 104, act, gfx, 0x1E, 0, 1.0f, 0, 0xFFFFFFFF, 1);
        }
    }

    // The target card.
    int tcx = half + 180;
    if ((m_game.m_battleView == 2 || m_game.m_battleView == 3)
        && m_game.m_targets[m_game.m_targetCursor])
    {
        if (m_game.m_targets[m_game.m_targetCursor]->m_isParty)
        {
            CBattlePlayer* t = (CBattlePlayer*)m_game.m_targets[m_game.m_targetCursor];
            if (t->m_char)
            {
                std::string apath(t->m_char->m_engName);
                std::string spath(t->m_char->m_engName);
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                apath = "\xc1\xd6\xbf\xac\xb1\xde\\\xc7\xca\xb5\xe5\\" + apath;
                spath = "\xc1\xd6\xbf\xac\xb1\xde\\\xc7\xca\xb5\xe5\\" + spath;
#else
                apath = "juyeon\\fild\\" + apath;
                spath = "juyeon\\fild\\" + spath;
#endif
                if (t->m_190 == 0)
                {
                    apath += ".act";
                    spath += ".spr";
                }
                else
                {
                    apath += ".act";
                    spath += ".spr";
                }
                CActRes* ta = (CActRes*)GetResMgr()->Get(apath.c_str());
                CSprRes* tsr = (CSprRes*)GetResMgr()->Get(spath.c_str());
                m_rc->DrawAct(tcx + 50, 95, ta, tsr, 0, 0, 1.0f, 0, 0xFFFFFFFF, 1);
                DrawFontText(m_rc, tcx + 27, 103, "Level", 1);
                DrawFontNumber(m_rc, tcx + 67, 103, t->m_char->m_level, 1);
                DrawFontText(m_rc, tcx - 7, 120, "B.P.", 1);
                DrawFontText(m_rc, tcx - 7, 138, "H.P.", 1);
                if ((g_frame / 5) % 2 == 0 && t->IsBpLow())
                {
                    DrawBattleDigitsRight(m_rc, tcx + 57, 123, t->m_char->m_mp, 2);
                    DrawBattleDigitsRight(m_rc, tcx + 103, 123, t->m_char->GetMaxBp(), 1);
                }
                else
                {
                    DrawBattleDigitsRight(m_rc, tcx + 57, 123, t->m_char->m_mp, 0);
                    DrawBattleDigitsRight(m_rc, tcx + 103, 123, t->m_char->GetMaxBp(), 1);
                }
                if ((g_frame / 5) % 2 == 0 && t->IsHpLow())
                {
                    DrawBattleDigitsRight(m_rc, tcx + 57, 141, t->m_char->m_hp, 2);
                    DrawBattleDigitsRight(m_rc, tcx + 103, 141, t->m_char->m_maxHp, 1);
                }
                else
                {
                    DrawBattleDigitsRight(m_rc, tcx + 57, 141, t->m_char->m_hp, 0);
                    DrawBattleDigitsRight(m_rc, tcx + 103, 141, t->m_char->m_maxHp, 1);
                }
                int y0 = 7;
                int bits = t->m_char->m_status;
                if (bits)
                {
                    int n = 0;
                    for (int b = 0; b < 8; b++)
                    {
                        if (bits & 1)
                        {
                            int icon;
                            if (b >= 3)
                                icon = b - 2;
                            else
                                icon = 0;
                            if (icon == 0)
                                n = 0;
                            m_rc->DrawSpr(tcx + n % 4 * 25 + 4, n / 4 * 25 + y0 + 137,
                                          (CSprRes*)GetResMgr()->Get("system/abnormal.spr"), icon, 0xFFFFFFFF);
                            n++;
                        }
                        bits >>= 1;
                    }
                }
            }
        }
        else
        {
            CBattleEnemy* te = (CBattleEnemy*)m_game.m_targets[m_game.m_targetCursor];
            MonsterTypeInfo info = g_monsterTable.GetMonsterTypeInfo(
                g_monsterTable.Find(m_game.m_targets[m_game.m_targetCursor]->m_name.c_str()));
            if (te->m_data)
            {
                float scale = (float)m_rc->m_height / 480;
                if (info.is3d)
                {
                    int rot = m_game.m_stateTime % 360;
                    if (rot < 0)
                        rot += 360;
                    CRmaRes* rma = (CRmaRes*)GetResMgr()->Get(info.rmaName.c_str());
                    int offX = rma->m_interiorOffsetX;
                    int offY = rma->m_interiorOffsetY;
                    float zoom = rma->m_interiorZoom;
                    int fst = rma->m_interiorFrames[0];
                    int last = rma->m_interiorFrames[1];
                    if (zzzFrame < fst || zzzFrame > last)
                        zzzFrame = fst;
                    C3dAnimModelRes* model = (C3dAnimModelRes*)GetResMgr()->Get(rma->m_models[0].c_str());
                    ((CArcturusView*)GetView())->DrawModel(m_rc, tcx + offX + 60, offY + 134, model, zoom,
                                                         CVector(0, (float)rot, 0), -1, zzzFrame);
                    zzzFrame++;
                }
                else
                {
                    CActRes* ea = (CActRes*)GetResMgr()->Get(info.actName.c_str());
                    CSprRes* es = (CSprRes*)GetResMgr()->Get(info.sprName.c_str());
                    m_rc->DrawAct(tcx + 60, 85, ea, es, 0, 0, te->m_captionZoom, 0, 0xFFFFFFFF, 1);
                }
                {
                    std::string attr;
                    switch (info.attr)
                    {
                    case 1: attr = "Water"; break;
                    case 2: attr = "Earth"; break;
                    case 3: attr = "Fire"; break;
                    case 4: attr = "Wind"; break;
                    case 5: attr = "Holy"; break;
                    case 6: attr = "Dark"; break;
                    case 7: attr = "Poison"; break;
                    case 8: attr = "Iron"; break;
                    default: attr = "None"; break;
                    }
                    DrawFontText(m_rc, tcx + 27, 91, "Attr", 1);
                    DrawFontText(m_rc, tcx + 67, 91, attr.c_str(), 0);
                }
                DrawFontText(m_rc, tcx + 27, 103, "Level", 1);
                DrawFontNumber(m_rc, tcx + 67, 103, info.level, 1);
                m_rc->DrawAct(tcx + 56, 115, act, gfx, te->m_190 + 0x12, 0, 1.0f, 0, 0xFFFFFFFF, 1);
                int dy = 0;
                if (te->m_data->m_maxBp)
                {
                    DrawFontText(m_rc, tcx - 6, 143, "B.P.", 1);
                    if ((g_frame / 5) % 2 == 0 && te->IsBpLow())
                    {
                        DrawBattleDigitsRight(m_rc, tcx + 63, 143, te->m_data->m_bp, 2);
                        DrawBattleDigits(m_rc, tcx + 74, 143, te->m_data->m_maxBp, 1);
                    }
                    else
                    {
                        DrawBattleDigitsRight(m_rc, tcx + 63, 143, te->m_data->m_bp, 0);
                        DrawBattleDigits(m_rc, tcx + 74, 143, te->m_data->m_maxBp, 1);
                    }
                    dy = 24;
                }
                DrawFontText(m_rc, tcx - 6, dy + 143, "H.P.", 1);
                if ((g_frame / 5) % 2 == 0 && te->IsHpLow())
                {
                    DrawBattleDigitsRight(m_rc, tcx + 63, dy + 143, te->m_data->m_hp, 2);
                    DrawBattleDigits(m_rc, tcx + 74, dy + 143, te->m_data->m_maxHp, 1);
                }
                else
                {
                    DrawBattleDigitsRight(m_rc, tcx + 63, dy + 143, te->m_data->m_hp, 0);
                    DrawBattleDigits(m_rc, tcx + 74, dy + 143, te->m_data->m_maxHp, 1);
                }
                int flags = te->m_data->m_status;
                if (flags)
                {
                    int n = 0;
                    for (int b = 0; b < 8; b++)
                    {
                        if (flags & 1)
                        {
                            int icon;
                            if (b >= 3)
                                icon = b - 2;
                            else
                                icon = 0;
                            if (icon == 0)
                                n = 0;
                            m_rc->DrawSpr(tcx + n % 4 * 25 + 4, n / 4 * 25 + dy + 150,
                                          (CSprRes*)GetResMgr()->Get("system/abnormal.spr"), icon, 0xFFFFFFFF);
                            n++;
                        }
                        flags >>= 1;
                    }
                }
            }
        }
    }

    // The turn bar: the party moves right from 160 to 270 and the
    // enemies left from 490 to 370 as their gauges fill.
    int spare = 15;
    RECT rect;
    rect.left = half - 169;
    rect.right = half - 32;
    rect.top = 54;
    rect.bottom = 65;
    m_rc->FillRect(&rect, 0xAF0000FF, 0xBFFF00FF);
    rect.left = half + 32;
    rect.right = half + 171;
    m_rc->FillRect(&rect, 0xBFFF00FF, 0xAF0000FF);
    m_rc->DrawAct(half - 169, 64, act, gfx, 3, 0, 1.0f, 0, 0xFFFFFFFF, 1);
    m_rc->DrawAct(half + 170, 64, act, gfx, 4, 0, 1.0f, 0, 0xFFFFFFFF, 1);
    m_rc->DrawAct(half, 64, act, gfx, 0x1C, 0, 1.0f, 0, 0xFFFFFFFF, 1);
    if (m_game.m_battleView)
        m_rc->DrawAct(half, 54, act, gfx, 0x20, 0, 1.0f, 0, 0xFFFFFFFF, 1);
    else
        m_rc->DrawAct(half + 1, 67, act, gfx, 0x21, 0, 1.0f, 0, 0xFFFFFFFF, 1);

    for (std::list<CBattlePlayer*>::iterator pit = party->begin(); pit != party->end(); pit++)
    {
        CBattlePlayer* p = *pit;
        float atb = p->m_gauge;
        if (p->m_charId <= 11 && p->m_charId >= 0)
        {
            int ofs;
            switch (p->m_state)
            {
            case 0x2713: case 0x2718: case 0x271B: case 0x271D:
            case 0x271E: case 0x2720: case 0x2738: case 0x273F:
                ofs = 160;
                break;
            case 0x2712:
                if (p->m_attackSub == 2)
#if defined(ARC_FAMILY_2001)
                    // The 2001 family (turn bar, here and at the six
                    // other gauge sites below) multiplies by 110.0 (enemies 120.0) and
                    // then by 0.01, so the product is rounded to a
                    // float before the division. Without that rounding point VC6 /O2 folds
                    // 110/100 into one multiply by 1.1. The bytes need a float conversion or
                    // a store there; the cast is one such form (a named temp gives the same
                    // code). The /Od releases have no rounding point (their objects change
                    // with the cast).
                    ofs = (int)((float)(110.0f * atb) / 100.0f + 160.0f);
#else
                    ofs = (int)(110.0f * atb / 100.0f + 160.0f);
#endif
                else
                    ofs = 320;
                break;
            case 10000: case 0x2714: case 0x2723:
#if defined(ARC_FAMILY_2001)
                ofs = (int)((float)(110.0f * atb) / 100.0f + 160.0f);
#else
                ofs = (int)(110.0f * atb / 100.0f + 160.0f);
#endif
                break;
            default:
#if defined(ARC_FAMILY_2001)
                ofs = (int)((float)(110.0f * atb) / 100.0f + 160.0f);
#else
                ofs = (int)(110.0f * atb / 100.0f + 160.0f);
#endif
                break;
            }
            if (atb >= 100.0f)
                m_rc->DrawAct(half, 64, act, gfx, p->m_charId + 6, 0, 1.0f, 0, 0xFFFFFFFF, 1);
            else
                m_rc->DrawAct(ofs + half - 320, 64, act, gfx, p->m_charId + 6, 0, 1.0f, 0, 0xFFFFFFFF, 1);
        }
    }

    for (std::list<CBattleEnemy*>::iterator en = enmy->begin(); en != enmy->end(); en++)
    {
        CBattleEnemy* enm = *en;
        float atb = enm->m_gauge;
        CBattleActor* tsel = m_game.m_targets[m_game.m_targetCursor];
        int ofs;
        switch (enm->m_state)
        {
        case 10000: case 0x2714:
#if defined(ARC_FAMILY_2001)
            ofs = (int)(490.0f - (float)(atb * 120.0f) / 100.0f);
#else
            ofs = (int)(490.0f - atb * 120.0f / 100.0f);
#endif
            break;
        case 0x2718: case 0x272B: case 0x272C: case 0x2760:
            ofs = 490;
            break;
        default:
#if defined(ARC_FAMILY_2001)
            ofs = (int)(490.0f - (float)(atb * 120.0f) / 100.0f);
#else
            ofs = (int)(490.0f - atb * 120.0f / 100.0f);
#endif
            break;
        }
        if (tsel != enm || m_game.m_battleView != 2)
        {
            enm->DrawTimelineIcon(m_rc, ofs + half - 320, 57, 0);
            m_rc->DrawAct(ofs + half - 320, 64, act, gfx, enm->m_190 + 0x12, 0, 1.0f, 0, 0xFFFFFFFF, 1);
        }
    }

    // The enemy under the cursor goes on top, with the big marker.
    if (m_game.m_battleView == 2 && !m_game.m_targets[m_game.m_targetCursor]->m_isParty)
    {
        CBattleEnemy* enm = (CBattleEnemy*)m_game.m_targets[m_game.m_targetCursor];
        float atb = enm->m_gauge;
        int ofs;
        switch (enm->m_state)
        {
        case 10000: case 0x2714:
#if defined(ARC_FAMILY_2001)
            ofs = (int)(490.0f - (float)(atb * 120.0f) / 100.0f);
#else
            ofs = (int)(490.0f - atb * 120.0f / 100.0f);
#endif
            break;
        case 0x2718: case 0x272B: case 0x272C: case 0x2760:
            ofs = 490;
            break;
        default:
#if defined(ARC_FAMILY_2001)
            ofs = (int)(490.0f - (float)(atb * 120.0f) / 100.0f);
#else
            ofs = (int)(490.0f - atb * 120.0f / 100.0f);
#endif
            break;
        }
        enm->DrawTimelineIcon(m_rc, ofs + half - 320, 57, 1);
        m_rc->DrawAct(ofs + half - 320, 64, act, gfx, enm->m_190 + 0x12, 0, 1.0f, 0, 0xFFFFFFFF, 1);
    }

    if (g_debugOverlay)
    {
        if (g_frameDelta)
        {
            sprintf(g_hudLine, "%.2f FPS  %.2f Percent",
                    1000.0f / g_frameDelta,
                    (float)g_framesDrawn / (g_framesDrawn + g_framesSkipped) * 100.0f);
            DrawFontText(m_rc, 20, 40, g_hudLine, 0);
        }
        sprintf(g_hudLine, "%3d Resource Object in Memory", GetResMgr()->GetLoadedCount());
        DrawFontText(m_rc, 320, 40, g_hudLine, 0);
        sprintf(g_hudLine, "%3d Texture in Memory", g_textures.GetCount0() + g_textures.GetCount1());
        DrawFontText(m_rc, 320, 52, g_hudLine, 0);
        sprintf(g_hudLine, "%3d TgaTexture in Memory", g_tgaTextures.GetLoadedCount());
        DrawFontText(m_rc, 320, 64, g_hudLine, 0);
        sprintf(g_hudLine, "%3d Faces Per Frames", g_facesDrawn);
        DrawFontText(m_rc, 320, 76, g_hudLine, 0);
        if (((CArcturusContext*)m_context)->m_focus)
        {
            CVector pos = ((CArcturusContext*)m_context)->m_focus->m_pos;
            sprintf(g_hudLine, "Player Pos %.2f %.2f %.2f", pos.x, pos.y, pos.z);
            DrawFontText(m_rc, 320, 100, g_hudLine, 0);
        }
    }
}

// The party portraits, one face per panel.
void CArcturusFrame::DrawBattleFaces()
{
    if (!m_noEvent)
        return;
    if (m_game.m_battleView == 8 || m_game.m_battleView == 9)
        return;

    std::list<CBattlePlayer*>* party = &GetWorld()->m_party13C;
    int h = m_rc->m_height;
    int mid = m_rc->m_halfWidth;
    int i = 0;
    CBitmapRes* photo;
    for (std::list<CBattlePlayer*>::iterator pit = party->begin(); pit != party->end(); pit++)
    {
        CBattlePlayer* pc = *pit;
        int id = pc->m_charId;
        std::string name("UserInterface\\");
        name += g_session.m_chars[id].m_engName;
        name += "_face.bmp";
        photo = dynamic_cast<CBitmapRes*>(GetResMgr()->Get(name));
        m_rc->DrawBitmap(i * 155 + mid - 283, h - 105, photo, 1);
        i++;
    }
}

// The frame function of the battle states. Escape asks to quit; the right button turns
// the camera. Then the fight end: all enemies gone for 300 frames, or
// views 6 and 9, add up the results and go to state 3; a wiped party
// goes to state 10. Otherwise one tick of the battle objects, the event
// script and the phase handler, and the screen: the 3D scene and the
// HUD, the faces, the captions and the message window, the cursors, and
// the flash, fade and wipe effects of messages 4, 14 and 13.
void CArcturusFrame::UpdateBattle()
{
    if (!noah::settings::redrawingBackground)
    {
    m_turning = 0;

    if (IsActionDown(ACTION_CANCEL) && ConfirmQuit() == IDYES)
    {
        m_groundCursor = false;
        g_sceneManager.ChangeScene("title");
        GetWorld()->EndBattle();
        return;
    }

    if (g_mouse.GetLeftButton() == 0 && g_mouse.GetRightButton() != 0
        && ((CArcturusView*)GetView())->m_keyLock == 0
        && ((CArcturusView*)GetView())->m_noMap == 0 && m_compassOn)
    {
        m_turning = 1;
        ((CArcturusView*)GetView())->TurnGoalYaw((float)g_mouse.GetDX());
    }

    std::list<CBattleEnemy*>*  foes  = &GetWorld()->m_foes;
    std::list<CBattlePlayer*>* party = &GetWorld()->m_party13C;

    if (m_action == 4 && m_game.m_battleView != 8 && m_game.m_battleView != 9)
    {
        m_game.m_phaseStep = 0;
        m_game.m_battleView = 8;
        return;
    }

    // Every 240 frames: is anyone in the party still standing?
    bool wipe = false;
    if (m_game.m_stateTime % 240 == 0)
    {
        bool any = false;
        for (int i = 0; i < g_session.m_partySize; i++)
        {
            if (g_session.m_chars[g_session.m_party[i]].m_battleObj != 0
                && (g_session.m_chars[g_session.m_party[i]].m_status & 0x40) == 0
                && (g_session.m_chars[g_session.m_party[i]].m_status & 0x80) == 0)
            {
                any = true;
                break;
            }
        }
        if (!any)
            wipe = true;
    }

    if ((foes->size() == 0 && m_52C > 300)
        || m_game.m_battleView == 6 || m_game.m_battleView == 9)
    {
        g_battleTotals.m_partySize = party->size();
        if (g_battleTotals.m_partySize > 4)
            ShowError("\xc0\xb8\xc7\xe4");     // "ugh"
        std::list<CBattlePlayer*>::iterator iter = party->begin();
        int i = 0;
        while (iter != party->end())
        {
            CBattlePlayer* p = *iter;
            int id = g_session.m_party[p->m_slot];
            g_battleTotals.m_party[i] = id;
            iter++;
            i++;
        }
        g_session.m_money += g_battleTotals.m_gold;

        {
            // The Tiger Mask doubles every drop rate.
            int times = 1;
            bool mask = false;
            for (int j = 0; j < g_session.m_partySize; j++)
            {
                int member = g_session.m_party[j];
                if (g_session.HasEquipped(member, "\xc5\xb8\xc0\xcc\xb0\xc5\xb8\xb6\xbd\xba\xc5\xa9"))
                    mask = true;
            }
            if (mask)
                times = 2;

            // BUG-BATTLE-038: battle drops are stored at the drop line's index, not at the count.
            g_battleTotals.m_itemCount = 0;
            for (int j = 0; j < m_tables.m_itemCount; j++)
            {
                if (Rand(100) < m_tables.m_itemRate[j] * times && g_battleTotals.m_itemCount < 10)
                {
                    g_battleTotals.m_items[g_battleTotals.m_itemCount++] = g_itemTable.FindKey(m_tables.m_itemName[j].c_str());
                }
            }
        }

        if (m_game.m_battleView == 6)
            ;
        else if (m_game.m_battleView == 9)
            g_battleTotals.m_result = 1;
        else
            g_battleTotals.m_result = 0;

        m_headerTimer = 0;
        m_messageState = 4;
        m_messageTimer = 0;
        m_message.erase();
        CloseMessage();
        m_groundCursor = false;
        m_game.m_actingMember = 0;
        m_game.m_lastTarget = 0;
        GetWorld()->EndBattle();
        int saved = m_prevState;
        ChangeState(3);
        m_prevState = saved;
        return;
    }

    if (party->size() == 0 || wipe)
    {
        m_headerTimer = 0;
        m_messageState = 4;
        m_messageTimer = 0;
        m_message.erase();
        CloseMessage();
        m_groundCursor = false;
        m_game.m_actingMember = 0;
        m_game.m_lastTarget = 0;
        GetWorld()->EndBattle();
        ChangeState(10);
        return;
    }

    if ((m_game.m_battleView == 2 || m_game.m_battleView == 3 || m_game.m_battleView == 4)
        && (IsActionDown(ACTION_LEAVE_TARGET)
            || (g_mouse.GetRightButton() != 0
                && (g_mouse.GetLeftButton() == 1 || g_mouse.GetLeftButton() == 4))))
    {
        // Space or the right button leaves the target pick.
        m_game.m_battleView = 1;
        m_groundCursor = false;
        m_4CC = 0;
        m_4C8 = 0;
    }
    else
    {
        if (m_headerTimer != 0)
            m_headerTimer--;

        if (m_game.m_battleView == 0 || m_game.m_battleView == 5)
        {
            if (!g_session.IsEnemyStanding())
            {
                m_52C++;
                if (m_52C == 150)
                {
                    // The MVP cheers.
                    std::list<CBattlePlayer*>* members = &GetWorld()->m_party13C;
                    std::list<CBattlePlayer*>::iterator it = members->begin();
                    while (it != members->end())
                    {
                        if ((*it)->m_state != 0x272B && (*it)->m_state != 0x2760
                            && g_battleTotals.m_mvp == (*it)->m_char->m_charId)
                        {
                            (*it)->Message(0, 0x2751, 0, 0, 0);
                            m_game.m_actingMember = *it;
                            break;
                        }
                        it++;
                    }
                }
#if defined(ARC_FAMILY_2001)
                // The 2001 family has one copy of the
                // four update calls. The slow-motion test jumps past it
                // (m_52C % 3 == 0 && m_52C < 121), and the
                // "enemy still standing" path falls into it. The DVD source has the four
                // calls twice (the slow-motion branch and the else branch). With that form
                // VC6 /O2 keeps both copies, so the 2001 form is written with a goto.
                if (m_52C % 3 == 0 && m_52C <= 120)
                    goto slowSkip;
            }
            GetWorld()->UpdateBattle();
            GetWorld()->UpdateAfterimages();
            GetWorld()->TickModels();
            UpdateEffects();
        }
        else
        {
            if (m_game.m_battleView == 7)
            {
                GetWorld()->UpdateAfterimages();
                UpdateEffects();
            }
            GetWorld()->TickBattle();
            GetWorld()->TickEffects();
            ((C3dView*)GetView())->SetShake(0, 0, 0);
        }
    slowSkip:
#else
                // Slow motion for the first 120 frames after the last enemy fell.
                if (m_52C % 3 != 0 || m_52C > 120)
                {
                    GetWorld()->UpdateBattle();
                    GetWorld()->UpdateAfterimages();
                    GetWorld()->TickModels();
                    UpdateEffects();
                }
            }
            else
            {
                GetWorld()->UpdateBattle();
                GetWorld()->UpdateAfterimages();
                GetWorld()->TickModels();
                UpdateEffects();
            }
        }
        else
        {
            if (m_game.m_battleView == 7)
            {
                GetWorld()->UpdateAfterimages();
                UpdateEffects();
            }
            GetWorld()->TickBattle();
            GetWorld()->TickEffects();
            ((C3dView*)GetView())->SetShake(0, 0, 0);
        }
#endif

        if (!m_eventRunning && (m_game.m_battleView == 0 || m_game.m_battleView == 5)
            && m_eventResume == -1)
        {
            m_eventRunning = 1;
            RunBattleEvent(m_eventStart, &m_ifStack, &m_eventStack);
        }

        UpdatePhase();

        if (m_eventRunning)
        {
            UpdateBattleMessage();
            if (m_messageState == 5 && m_eventResume != -1
                && (g_keyPad->GetButton(4) == 1 || g_keyPad->GetButton(5) == 1
                    || g_mouse.GetLeftButton() == 1))
            {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                PlayWave("\xb4\xeb\xbb\xe7\xb3\xd1\xb1\xe6\xb6\xa7\xb3\xaa\xbf\xc0\xb4\xc2\xbc\xd2\xb8\xae.wav");
#else
                PlayWave("desanmwydenaohnncwri.wav");
#endif
                m_980 = -1;
                if (g_keyPad->GetButton(4) == 1)
                    g_keyPad->Consume(4);
                if (g_keyPad->GetButton(5) == 1)
                    g_keyPad->Consume(5);
                if (m_message.empty())
                {
                    m_messageState = 2;
                    m_messageLine--;
                    while (!m_messageFlow.empty() && m_messageFlow.back() == '\0')
                        m_messageFlow.pop_back();
                    m_messageTimer = 0;
                }
                else
                {
                    m_messageState = 0;
                    m_messageTimer = 0;
                    m_message.erase();
                    RunBattleEvent(m_eventResume, &m_ifStack, &m_eventStack);
                }
            }
        }
    }

    g_frame++;
    if (m_4C4 != 0)
        m_4C4--;
    if (m_4D4 != 0)
        m_4D4--;
    if (m_comboTimer != 0 && m_game.m_battleView == 0)
    {
        m_comboTimer--;
        if (m_comboHits > m_comboShown)
            m_comboShown++;
    }
    if (m_comboTimer == 0)
    {
        m_comboHits = 0;
        m_comboShown = 0;
    }
    if ((m_game.m_battleView == 2 || m_game.m_battleView == 3)
        && m_game.m_targets[m_game.m_targetCursor] != 0)
        m_game.m_targets[m_game.m_targetCursor]->m_68 = 2;

    }

    RECT scr;
    scr.top = 0;
    scr.bottom = m_rc->m_height;
    scr.left = 0;
    scr.right = m_rc->m_width;
    int ht = m_rc->m_height;

    if (m_game.m_battleView == 6)
    {
        // The results are coming: the scene under a dark veil.
        if (noah::settings::redrawingBackground || WaitFrame())
        {
            m_rc->Clear(1);
            if (m_rc->BeginScene())
            {
                ((CArcturusView*)GetView())->DrawBattle(m_rc);
                m_rc->FillRect(&scr, 0xAA000000, 0xAA000000);
                m_rc->EndScene();
            }
            if (!noah::settings::redrawingBackground)
            {
                CheckScreenshot();
                noah::settings::noteBackgroundScreen(noah::settings::BackgroundScreen::Battle);
                m_rc->Present();
            }
        }
    }
    else if (noah::settings::redrawingBackground || WaitFrame())
    {
        m_rc->Clear(1);
        if (m_rc->BeginScene())
        {
            g_pickList.Clear();
            ((CArcturusView*)GetView())->DrawBattle(m_rc);
            UpdateFade();
            DrawBattleHud();
            m_rc->EndScene();
        }
        if (m_rc->Lock())
        {
            DrawBattleFaces();
            m_rc->Unlock();
        }

        if (m_rc->BeginScene())
        {
            DrawCaptions();
            if (!m_message.empty() && !noah::dialogue::hideMessageBox())
                DrawFrameRow(m_rc, m_rc->m_width / 2 - GetStringWidth(m_message.c_str()) / 40 * 20 - 20,
                             153, GetStringWidth(m_message.c_str()) / 40, 0, 0xFFFFFFFF);
            if (m_messageState > 0
                && ((m_messageState != 5 && m_messageState != 4) || m_messageLine != 0)
                && !noah::dialogue::hideMessageBox())
                DrawMessageFrame(m_rc, m_rc->m_halfWidth - 300, m_rc->m_height - 100, 14, 5,
                                 m_messageStyle, 0xCCFFFFFF);
            m_rc->EndScene();
        }

        if (m_rc->Lock())
        {
            DrawCrowdText();
            if (!m_message.empty() && !noah::dialogue::hideMessageBox())
            {
                // RotP, China and the 2001 family use 145 for this Y;
                // the DVD is 135. A macro, not a local: a function-scope
                // const would add a slot and move every later stack use.
#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
#define kBattleMsgY 145
#else
#define kBattleMsgY 135
#endif
                if (m_980 != -1)
                {
                    char name[80];
                    m_rc->DrawStringInv((m_rc->m_width - GetStringWidth(m_message.c_str())) / 2 + 15,
                                        kBattleMsgY, m_message.c_str(), 0, 255, 255, 255);
                    sprintf(name, "%s", g_itemTable.m_items[m_980]->m_sprite.c_str());
                    m_rc->DrawBitmap((m_rc->m_width - GetStringWidth(m_message.c_str())) / 2 - 10,
                                     kBattleMsgY, (CBitmapRes*)GetResMgr()->Get(name), 1);
                }
                else
                {
                    m_rc->DrawStringInv((m_rc->m_width - GetStringWidth(m_message.c_str())) / 2,
                                        kBattleMsgY, m_message.c_str(), 0, 255, 255, 255);
                }
#undef kBattleMsgY
            }
            if (m_messageState > 1 && m_messageState != 4 && !noah::dialogue::hideMessageBox())
            {
                if (!m_portrait.empty())
                {
                    CBitmapRes* face = dynamic_cast<CBitmapRes*>(GetResMgr()->Get(m_portrait));
                    if (face != 0)
                        m_rc->DrawBitmap(m_rc->m_width - 320, m_rc->m_height - 480, face, 1);
                }
                if (m_messageState == 3 || m_messageState == 6)
                {
                    for (int i = 0; i < 5; i++)
                    {
                        m_rc->DrawStringInv(m_rc->m_halfWidth - 290,
                                            m_rc->m_height - 117 - m_messageTimer * 2 + i * 20,
                                            m_messageLines[i].c_str(), 1, 255, 255, 255);
                    }
                }
                else
                {
                    for (int i = 0; i <= m_messageLine; i++)
                    {
                        m_rc->DrawStringInv(m_rc->m_halfWidth - 290, m_rc->m_height - 117 + i * 20,
                                            m_messageLines[i].c_str(), 1, 255, 255, 255);
                    }
                }
            }
            m_rc->Unlock();
        }

        if (m_game.m_battleView == 1)
            g_battleDesk.DrawTree(m_rc);

        if (m_rc->BeginScene())
        {
            if (m_headerTimer != 0)
                DrawFrameRow(m_rc, m_rc->m_width / 2 - GetStringWidth(m_headerText.c_str()) / 40 * 20 - 20,
                             (int)(m_rc->m_height * (115.0f / 480.0f)),
                             GetStringWidth(m_headerText.c_str()) / 40, 0, 0xFFFFFFFF);
            if ((m_messageState == 5 || m_messageState == 7) && !noah::dialogue::hideMessageBox())
                DrawMoreMark(m_rc, m_rc->m_width - 40, m_rc->m_height - 30);
            DrawTimeAttack();

            int mouseX = g_mouse.GetX();
            int mouseY = g_mouse.GetY();
            if (m_turning)
                m_rc->DrawAct(mouseX, mouseY, (CActRes*)GetResMgr()->Get("system\\cursors.act"),
                              (CSprRes*)GetResMgr()->Get("system\\cursors.spr"),
                              5, 0, 1.0f, 0, 0xFFFFFFFF, 1);
            else
                m_rc->DrawAct(mouseX, mouseY, (CActRes*)GetResMgr()->Get("system\\cursors.act"),
                              (CSprRes*)GetResMgr()->Get("system\\cursors.spr"),
                              2, 0, 1.0f, 0, 0xFFFFFFFF, 1);

            // The blinking target arrow over every pick rectangle of the target.
            CBattleActor* target;
            if ((m_game.m_battleView == 2 || m_game.m_battleView == 3)
                && (target = m_game.m_targets[m_game.m_targetCursor]) != 0)
            {
                target->m_68 = 2;
                if (g_frame / 7 % 2 == 0)
                {
                    std::list<CPickRect*>::iterator it = g_pickList.begin();
                    while (it != g_pickList.end())
                    {
                        CPickRect* r = *it;
                        if (r->object == (CActor*)target)
                            m_rc->DrawAct((r->x0 + r->x1) / 2, r->y1,
                                          (CActRes*)GetResMgr()->Get("system/cursors.act"),
                                          (CSprRes*)GetResMgr()->Get("system/cursors.spr"),
                                          0, 0, 1.0f, 0, 0xFFFFFFFF, 1);
                        it++;
                    }
                }
            }
            m_rc->EndScene();
        }

        if (m_rc->Lock())
        {
            if (m_headerTimer != 0)
            {
                int cols = GetStringWidth(m_headerText.c_str()) / 40;
                int x = m_rc->m_width / 2 - cols * 20 - 20;
                int sh = m_rc->m_height;
                int w = m_rc->m_width;
                m_rc->DrawStringInv(x, (int)(sh * (115.0f / 480.0f) - 20.0f),
                                    m_headerText.c_str(), 0, 255, 255, 255);
            }
            if (g_debugOverlay)
                m_rc->DrawString(320, 240,
                                 ("&r" + ((CArcturusContext*)m_context)->m_mapName + ".rsw").c_str(),
                                 0, 255, 255, 255);
            m_rc->Unlock();
        }

        // Message 4: a flash over the whole screen.
        if (m_4D0 != 0 && m_4D4 == 0)
        {
            if (m_rc->BeginScene())
            {
                if (m_4D8 == 0)
                    m_rc->FillRect(&scr, 0x88FFFFFF, 0x88FFFFFF);
                else if (m_4D8 == 1)
                    m_rc->FillRect(&scr, 0x88FF0000, 0x88FF0000);
                else if (m_4D8 == 2)
                    m_rc->FillRect(&scr, 0xFFFFFFFF, 0xFFFFFFFF);
                else
                    m_rc->FillRect(&scr, 0xEEFFFFFF, 0xEEFFFFFF);
                m_rc->EndScene();
            }
            if (!noah::settings::redrawingBackground)
                m_4D0--;
        }

        // Message 14: fade in from white over m_500 frames.
        if (m_4F8 != 0)
        {
            float t = (float)m_4FC / m_500;
            if (t < 0.0f)
                t = 0.0f;
            if (t > 1.0f)
                t = 1.0f;
            m_rc->Flush();
            RECT rect;
            rect.top = 0;
            rect.bottom = m_rc->m_height;
            rect.left = 0;
            rect.right = m_rc->m_width;
            DWORD hue = ((int)((1.0f - t) * 255.0f) << 24) + 0xFFFFFF;
            if (m_rc->BeginScene())
            {
                m_rc->FillRect(&rect, hue, hue);
                m_rc->EndScene();
            }
            if (!noah::settings::redrawingBackground)
            {
                if (m_4FC > m_500)
                    m_4F8 = 0;
                m_4FC++;
            }
        }

        // Message 13, first slot: a triangle closes in from the top right
        // corner, then grows over the screen.
        if (m_4DC != 0)
        {
            CScreenVertex v[3];
            v[0].sz = 0;
            v[0].rhw = 1.0f;
            v[0].tu = 0;
            v[0].tv = 0;
            v[0].color = m_4F4;
            v[0].sx = (float)(m_rc->m_width - m_rc->m_width / 32);
            v[0].sy = 0;
            v[1].sz = 0;
            v[1].rhw = 1.0f;
            v[1].tu = 0;
            v[1].tv = 0;
            v[1].color = m_4F4;
            v[1].sx = (float)m_rc->m_width;
            v[1].sy = (float)(m_rc->m_height / 24);
            v[2].sz = 0;
            v[2].rhw = 1.0f;
            v[2].tu = 0;
            v[2].tv = 0;
            v[2].color = m_4F4;
            v[2].sx = (float)m_rc->m_width;
            v[2].sy = 0;
            for (int k = 0; k < 2; k++)
            {
                switch (k)
                {
                case 0:
                    v[2].sx = (float)m_rc->m_width;
                    v[2].sy = 0;
                    if (m_4E4 > m_4EC)
                    {
                        v[0].sx = (float)(m_rc->m_width - m_rc->m_width / 32
                                          + m_rc->m_width / 32 / (m_4F0 - m_4EC) * (m_4E4 - m_4EC));
                        // sx on the left: the 2001 family's /O2 compares with fld + fcomp
                        // st(1); /Od compiles either order the same.
                        if (v[0].sx > m_rc->m_width)
                            v[0].sx = (float)m_rc->m_width;
                        v[1].sy = (float)(m_rc->m_height / 24
                                          - m_rc->m_height / 24 / (m_4F0 - m_4EC) * (m_4E4 - m_4EC));
                        if (v[1].sy < 0.0f)
                            v[1].sy = 0;
                    }
                    break;
                case 1:
                    v[2].sx = (float)(m_rc->m_width - m_4E4 * (m_rc->m_width / m_4EC));
                    v[2].sy = (float)(m_4E4 * (m_rc->m_width / m_4EC)) * 0.75f;
                    break;
                }
                if (m_rc->BeginScene())
                {
                    m_rc->FillTriangle(v);
                    m_rc->EndScene();
                }
            }
            if (!noah::settings::redrawingBackground)
            {
                m_4E4++;
                if (m_4E4 > m_4F0)
                    m_4DC = 0;
            }
        }

        // The second slot: the same from the top left corner.
        if (m_4E0 != 0)
        {
            CScreenVertex v[3];
            v[0].sz = 0;
            v[0].rhw = 1.0f;
            v[0].tu = 0;
            v[0].tv = 0;
            v[0].color = m_4F4;
            v[0].sx = (float)(m_rc->m_width / 32);
            v[0].sy = 0;
            v[1].sz = 0;
            v[1].rhw = 1.0f;
            v[1].tu = 0;
            v[1].tv = 0;
            v[1].color = m_4F4;
            v[1].sx = 0;
            v[1].sy = (float)(m_rc->m_height / 24);
            v[2].sz = 0;
            v[2].rhw = 1.0f;
            v[2].tu = 0;
            v[2].tv = 0;
            v[2].color = m_4F4;
            v[2].sx = 0;
            v[2].sy = 0;
            for (int k = 0; k < 2; k++)
            {
                switch (k)
                {
                case 0:
                    v[2].sx = 0;
                    v[2].sy = 0;
                    // BUG-BATTLE-039: the second screen wipe tests the first wipe's timer.
                    if (m_4E8 > m_4EC)
                    {
                        v[0].sx = (float)(m_rc->m_width / 32
                                          - m_rc->m_width / 32 / (m_4F0 - m_4EC) * (m_4E8 - m_4EC));
                        if (v[0].sx < 0.0f)
                            v[0].sx = 0;
                        v[1].sy = (float)(m_rc->m_height / 24
                                          - m_rc->m_height / 24 / (m_4F0 - m_4EC) * (m_4E8 - m_4EC));
                        if (v[1].sy < 0.0f)
                            v[1].sy = 0;
                    }
                    break;
                case 1:
                    v[2].sx = (float)(m_4E8 * (m_rc->m_width / m_4EC));
                    v[2].sy = (float)(m_4E8 * (m_rc->m_width / m_4EC)) * 0.75f;
                    break;
                }
                if (m_rc->BeginScene())
                {
                    m_rc->FillTriangle(v);
                    m_rc->EndScene();
                }
            }
            if (!noah::settings::redrawingBackground)
            {
                m_4E8++;
                if (m_4E8 > m_4F0)
                    m_4E0 = 0;
            }
        }

        if (!noah::settings::redrawingBackground)
        {
            CheckScreenshot();
            noah::settings::noteBackgroundScreen(noah::settings::BackgroundScreen::Battle);
            m_rc->Present();
        }
    }
}
