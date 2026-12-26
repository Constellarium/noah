// battle_ui.cpp - the battle command menu: the BICaption widget tree,
// the desktop (g_battleDesk) that routes the keypad and the mouse into
// it, the menu windows, their rows, scroll bar, tabs and title bar, the
// equipment preview with its release buttons and the help line. The
// menus come from the menu table (MenuTable.h).

#include "Common.h"
#include <stdio.h>
#include <string.h>
#include "App.h"
#include "RC.h"
#include "Input.h"
#include "Controller.h"
#include "ArcturusFrame.h"
// BattleUI.h before MenuTable.h: the original has the list/map<BICaption*>
// members before the vector<CMenuRow> members.
#include "BattleUI.h"
#include "MenuTable.h"
#include "ResMgr.h"
#include "BitmapRes.h"
#include "Sprite.h"
#include "ActRes.h"
#include "Wave.h"
#include "BattleActor.h"
#include "Item.h"
#include "Session.h"
#include "MenuLists.h"
#include "Magic.h"
#include "Skill.h"
#include "UI.h"
#include "UiHud.h"

BICaptionDeskTop g_battleDesk;

// Set once the first menu has been centred on the screen.
// Explicit zero-init so these PODs follow the C++ desk in .bss (VC6
// otherwise emits uninit POD before dynamic-init), matching fan
// desk, then menuCentred, keys and noHelp.
static int s_menuCentred = 0;

// One latch per letter hotkey (A, D, T, I, E, U, M,
// F), set while the key is held so that a held letter fires once.
static bool s_keyA = 0;
static bool s_keyD = 0;
static bool s_keyT = 0;
static bool s_keyI = 0;
static bool s_keyE = 0;
static bool s_keyU = 0;
static bool s_keyM = 0;
static bool s_keyF = 0;

// Two empty strings, the help line for rows that
// have no description.
#if defined(ARC_RELEASE_ROTP)
// RotP stores each of these as a one-byte "" literal.
#define s_noHelp1 ""
#define s_noHelp2 ""
#else
static char s_noHelp1[4] = { 0 };
static char s_noHelp2[4] = { 0 };
#endif

// ---------------------------------------------------------------------
// BICaption: the tree
// ---------------------------------------------------------------------

BICaption::BICaption()
{
    m_parent = NULL;
    m_capture = NULL;
    m_active = 0;
}

BICaption::~BICaption()
{
    DeleteAll();
}

void BICaption::DrawTree(CRC* rc)
{
    Draw(rc);
    std::list<BICaption*>::reverse_iterator it = m_children.rbegin();
    while (it != m_children.rend()) {
        (*it)->DrawTree(rc);
        it++;
    }
}

void BICaption::AddChild(BICaption* child)
{
    m_children.push_front(child);
    child->m_parent = this;
}

void BICaption::AddChildBack(BICaption* child)
{
    m_children.push_back(child);
    child->m_parent = this;
}

void BICaption::RemoveChild(BICaption* child)
{
    std::list<BICaption*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        if (*it == child) {
            (*it)->DeleteAll();
            delete *it;
#if !defined(ARC_FAMILY_2001)
            // The 2001 family does not store NULL after the delete.
            *it = NULL;
#endif
            m_children.erase(it);
            break;
        }
        it++;
    }
}

void BICaption::DeleteAll()
{
    std::list<BICaption*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        (*it)->DeleteAll();
        delete *it;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *it = NULL;
#endif
        it++;
    }
    m_children.erase(m_children.begin(), m_children.end());
}

void BICaption::DeleteAllExcept(BICaption* keep)
{
    std::list<BICaption*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        if (*it != keep) {
            (*it)->DeleteAll();
            delete *it;
#if !defined(ARC_FAMILY_2001)
            // The 2001 family does not store NULL after the delete.
            *it = NULL;
#endif
            it = m_children.erase(it);
            continue;
        }
        it++;
    }
}

void BICaption::GetAbsPos(int* x, int* y)
{
    *x = m_x;
    *y = m_y;
    BICaption* p = m_parent;
    while (p) {
        *x += p->m_x;
        *y += p->m_y;
        p = p->m_parent;
    }
}

// Fills `menu` with the rows of menu `id` from the menu table and
// places it. `tabBar` is the tab bar of
// the menu being replaced when the player switches tabs: it is kept,
// and the new menu stays where the old one was.
void BICaption::BuildMenu(BIMenu* menu, int id, BIMenuTab* tabBar)
{
    BIMenuList* rowsx[1200];
    int index;
    BICaptionDeskTop* desk;
    int i;
    int maxWidth;
    BIScroller* title2;
    int count;

    menu->m_rowCount = 0;
    menu->m_scroll = 0;
    maxWidth = 0;

    desk = (BICaptionDeskTop*)m_parent;
    if (!desk)
        desk = (BICaptionDeskTop*)this;
    while (desk->m_parent)
        desk = (BICaptionDeskTop*)desk->m_parent;

    // A list menu reopens on the tab used last.
    switch (id) {
    case 19: case 20: case 21: case 22:
        id = desk->m_itemTab + 19;
        break;
    case 14: case 15: case 16: case 17:
        id = desk->m_equipTab + 14;
        break;
    case 9: case 10: case 11: case 12:
        id = desk->m_magicTab + 9;
        break;
    }

    switch (id) {
    case 9: case 10: case 11: case 12: case 13: case 14: case 15:
    case 16: case 17: case 18: case 19: case 20: case 21: case 22: {
        int actor = g_gameFrame->m_game.m_menuActor->m_slot;
        index = g_menuTable.BuildList(id, actor);
        break;
    }
    default: {
        int j, found = 0;
        for (j = 0; j < g_menuTable.m_menus.size(); j++) {
            if (id == g_menuTable.m_menus[j].m_id) {
                index = j;
                found = 1;
                break;
            }
        }
        if (!found) {
            ShowError("Menu Does Not Exist");
            return;
        }
        break;
    }
    }

    menu->m_hotkeys = g_menuTable.m_menus[index].m_flag;
    count = g_menuTable.m_menus[index].m_rows.size();
    for (i = 0; i < count; i++) {
        rowsx[i] = new BIMenuList;
        strcpy(rowsx[i]->m_text, g_menuTable.m_menus[index].m_rows[i].m_text);
        rowsx[i]->m_submenu = g_menuTable.m_menus[index].m_rows[i].m_submenu;
        rowsx[i]->m_kind = g_menuTable.m_menus[index].m_rows[i].m_kind;
        rowsx[i]->m_hotkey = g_menuTable.m_menus[index].m_rows[i].m_hotkey;
        rowsx[i]->m_index = g_menuTable.m_menus[index].m_rows[i].m_index;
        rowsx[i]->m_disabled = g_menuTable.m_menus[index].m_rows[i].m_disabled;
        int w = GetStringWidth(rowsx[i]->m_text);
        if (w > maxWidth)
            maxWidth = w;
        rowsx[i]->m_parent = menu;
        rowsx[i]->m_x = 0;
        rowsx[i]->m_y = menu->m_rowCount * 20 + 20;
        rowsx[i]->m_height = 20;
        rowsx[i]->Layout();
        menu->m_rowCount++;
        menu->AddChild(rowsx[i]);
    }

    menu->m_height = menu->m_rowCount * 20 + 40 < 200 ? menu->m_rowCount * 20 + 40 : 200;
    menu->m_width = maxWidth > 100 ? maxWidth : 100;
    menu->m_width -= menu->m_width % 20;
    for (i = 0; i < count; i++)
        rowsx[i]->m_width = menu->m_width;
    menu->m_width += 30;

    if (tabBar) {
        int x, y;
        menu->GetAbsPos(&x, &y);
        if (x + menu->m_width > g_gameFrame->GetRC()->m_width - 5)
            menu->m_x -= menu->m_opener->m_parent->m_width + menu->m_width;
        if (y + menu->m_height > g_gameFrame->GetRC()->m_height)
            menu->m_y -= y + menu->m_height - g_gameFrame->GetRC()->m_height;
    } else if (menu->m_opener) {
        // A submenu: right of the row that opened it, one row higher.
        int ry;
        int pys;
        int rx;
        int px2;
        menu->m_opener->m_parent->GetAbsPos(&px2, &pys);
        menu->m_opener->GetAbsPos(&rx, &ry);
        menu->m_x = px2 + menu->m_opener->m_parent->m_width + 20;
        menu->m_y = ry - 20;
        menu->GetAbsPos(&px2, &pys);
        if (menu->m_x + menu->m_width > g_gameFrame->GetRC()->m_width - 12)
            menu->m_x -= menu->m_opener->m_parent->m_width + menu->m_width + 40;
        if (pys + menu->m_height > g_gameFrame->GetRC()->m_height)
            menu->m_y -= pys + menu->m_height - g_gameFrame->GetRC()->m_height;
    } else {
        menu->m_x = desk->m_menuX;
        menu->m_y = desk->m_menuY;
    }

    if (!tabBar) {
        if (g_menuTable.m_menus[index].m_tab != -1) {
            BIMenuTab* tab = new BIMenuTab;
            tab->m_parent = this;
            tab->m_x = 0;
            tab->m_y = menu->m_height - 20;
            tab->m_width = 100;
            tab->m_height = 20;
            tab->m_tab = g_menuTable.m_menus[index].m_tab;
            if (id == 14 || id == 15 || id == 16 || id == 17)
                tab->m_set = 1;
            else if (id == 19 || id == 20 || id == 21 || id == 22)
                tab->m_set = 2;
            else
                tab->m_set = 0;
            tab->m_ids[0] = g_menuTable.m_menus[index].m_tabs[0];
            tab->m_ids[1] = g_menuTable.m_menus[index].m_tabs[1];
            tab->m_ids[2] = g_menuTable.m_menus[index].m_tabs[2];
            tab->m_ids[3] = g_menuTable.m_menus[index].m_tabs[3];
            menu->AddChild(tab);
            menu->m_tabBar = tab;
        } else {
            menu->m_tabBar = NULL;
        }
    } else {
        menu->m_tabBar = tabBar;
        tabBar->m_x = 0;
        tabBar->m_y = menu->m_height - 20;
    }

    if ((menu->m_height - 40) / 20 < menu->m_rowCount) {
        BIMenuScrollBar* bar = new BIMenuScrollBar;
        bar->m_x = menu->m_width - 20;
        bar->m_y = 0;
        bar->m_width = 20;
        bar->m_height = menu->m_height - 20;
        menu->AddChild(bar);
    }

    title2 = new BIScroller;
    title2->m_x = 0;
    title2->m_y = 0;
    title2->m_width = menu->m_width - 20;
    title2->m_height = 20;
    menu->AddChild(title2);

    menu->m_menuId = id;
    menu->NotifyAll(NULL, 0, 0, 0, 0);
    if (menu->m_opener && menu->m_opener->m_preview)
        menu->m_opener->m_preview->Notify(NULL, 4, -1, 0, 0);
}

void BICaption::NotifyAll(BICaption* sender, int code, int a, int b, int c)
{
    std::list<BICaption*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        (*it)->Notify(sender, code, a, b, c);
        (*it)->NotifyAll(sender, code, a, b, c);
        it++;
    }
}

void BICaption::SetCapture(BICaption* node)
{
    if (m_parent) {
        BICaption* root = m_parent;
        if (root == NULL)
            root = this;
        while (root->m_parent)
            root = root->m_parent;
        root->m_capture = node;
    } else {
        m_capture = node;
    }
}

void BICaption::DeactivateChildren(BICaption* except)
{
    std::list<BICaption*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        if (*it != except)
            (*it)->Deactivate();
        it++;
    }
}

// ---------------------------------------------------------------------
// BICaptionDeskTop
// ---------------------------------------------------------------------

BICaptionDeskTop::BICaptionDeskTop()
{
    m_itemTab = 0;
    m_equipTab = 0;
    m_magicTab = 0;
}

BICaptionDeskTop::~BICaptionDeskTop()
{
    m_queue.erase(m_queue.begin(), m_queue.end());
}

void BICaptionDeskTop::Layout()
{
    m_x = 0;
    m_y = 0;
    m_width = 640;
    m_height = 480;
    m_menuX = 220;
    m_menuY = 195;
    m_active = 0;
    m_mouseMode = 0;
    m_statusBox = NULL;
    BIMenu* menu = new BIMenu;
    menu->m_x = 20;
    menu->m_y = 20;
    menu->m_width = 120;
    menu->m_height = 140;
    AddChild(menu);
    menu->Layout();
}

void BICaptionDeskTop::OpenMenu(int menuId)
{
    if (s_menuCentred == 0) {
        s_menuCentred = 1;
        CArcturusFrame* frame0 = g_gameFrame;
        m_menuX = frame0->GetRC()->m_width / 2 - 100;
        m_menuY = frame0->GetRC()->m_height / 2 - 95;
    }
    DeleteAll();
    m_active = 0;
    m_mouseMode = 0;
    BIStatusBox* box = new BIStatusBox;
    AddChild(box);
    m_statusBox = box;
    BIMenu* menu = new BIMenu;
    AddChild(menu);
    BuildMenu(menu, menuId, NULL);
    menu->m_x = m_menuX;
    menu->m_y = m_menuY;
    menu->m_active = 1;
    menu->RefreshRows();
    m_queue.erase(m_queue.begin(), m_queue.end());
}

void BICaptionDeskTop::Draw(CRC* rc)
{
}

// Slot 20, once per frame: routes the input into the tree. A widget
// that holds the capture gets the drag until the button is released;
// then the queued notifications are delivered; then the keypad goes to
// the active top-level child and, in mouse mode, the mouse to the child
// under the pointer.
void BICaptionDeskTop::Pump()
{
    if (m_capture) {
        if (g_mouse.GetLeftButton() == 0) {
            m_capture->Deactivate();
            m_capture = NULL;
        } else {
            m_capture->OnDrag();
        }
        return;
    }

    if (m_queue.size()) {
        std::map<BICaption*, int>::iterator q = m_queue.begin();
        while (q != m_queue.end()) {
            (*q).first->Notify(NULL, (*q).second, 0, 0, 0);
            q++;
        }
        m_queue.erase(m_queue.begin(), m_queue.end());
        return;
    }

    if (g_mouse.GetDX() || g_mouse.GetDY() || g_mouse.GetWheel())
        m_mouseMode = 1;

    if (g_keyPad->GetButton(4) == 1 || g_keyPad->GetButton(4) == 4) {
        m_mouseMode = 0;
        std::list<BICaption*>::iterator itn = m_children.begin();
        while (itn != m_children.end()) {
            if ((*itn)->m_active) {
                (*itn)->OnConfirm();
                break;
            }
            itn++;
        }
    } else if (g_keyPad->GetButton(1) == 1 || g_keyPad->GetButton(1) == 4) {
        m_mouseMode = 0;
        std::list<BICaption*>::iterator itn = m_children.begin();
        while (itn != m_children.end()) {
            if ((*itn)->m_active) {
                (*itn)->OnBack();
                break;
            }
            itn++;
        }
    } else if (g_keyPad->GetButton(2) == 1 || g_keyPad->GetButton(2) == 4) {
        m_mouseMode = 0;
        std::list<BICaption*>::iterator itn = m_children.begin();
        while (itn != m_children.end()) {
            if ((*itn)->m_active) {
                (*itn)->OnNext();
                break;
            }
            itn++;
        }
    } else if (g_keyPad->GetButton(0) == 1 || g_keyPad->GetButton(0) == 4) {
        m_mouseMode = 0;
        std::list<BICaption*>::iterator itn = m_children.begin();
        while (itn != m_children.end()) {
            if ((*itn)->m_active) {
                (*itn)->OnUp();
                break;
            }
            itn++;
        }
    } else if (g_keyPad->GetButton(3) == 1 || g_keyPad->GetButton(3) == 4) {
        m_mouseMode = 0;
        std::list<BICaption*>::iterator itn = m_children.begin();
        while (itn != m_children.end()) {
            if ((*itn)->m_active) {
                (*itn)->OnDown();
                break;
            }
            itn++;
        }
    } else {
        if (!s_keyA && !s_keyD && !s_keyT && !s_keyI && !s_keyE && !s_keyU && !s_keyM && !s_keyF) {
            std::list<BICaption*>::iterator itn = m_children.begin();
            while (itn != m_children.end()) {
                if ((*itn)->m_active) {
                    (*itn)->OnHotkey();
                    break;
                }
                itn++;
            }
        }
        if (IsActionDown(ACTION_BATTLE_ATTACK) && !s_keyA)
            s_keyA = 1;
        if (IsActionDown(ACTION_BATTLE_DEFENSE) && !s_keyD)
            s_keyD = 1;
        if (IsActionDown(ACTION_BATTLE_SKILL) && !s_keyT)
            s_keyT = 1;
        if (IsActionDown(ACTION_BATTLE_ITEM) && !s_keyI)
            s_keyI = 1;
        if (IsActionDown(ACTION_BATTLE_EQUIP) && !s_keyE)
            s_keyE = 1;
        if (IsActionDown(ACTION_BATTLE_AUTO) && !s_keyU)
            s_keyU = 1;
        if (IsActionDown(ACTION_BATTLE_MOVE) && !s_keyM)
            s_keyM = 1;
        if (IsActionDown(ACTION_BATTLE_FLEE) && !s_keyF)
            s_keyF = 1;
        if (!IsActionDown(ACTION_BATTLE_ATTACK) && s_keyA)
            s_keyA = 0;
        if (!IsActionDown(ACTION_BATTLE_DEFENSE) && s_keyD)
            s_keyD = 0;
        if (!IsActionDown(ACTION_BATTLE_SKILL) && s_keyT)
            s_keyT = 0;
        if (!IsActionDown(ACTION_BATTLE_ITEM) && s_keyI)
            s_keyI = 0;
        if (!IsActionDown(ACTION_BATTLE_EQUIP) && s_keyE)
            s_keyE = 0;
        if (!IsActionDown(ACTION_BATTLE_AUTO) && s_keyU)
            s_keyU = 0;
        if (!IsActionDown(ACTION_BATTLE_MOVE) && s_keyM)
            s_keyM = 0;
        if (!IsActionDown(ACTION_BATTLE_FLEE) && s_keyF)
            s_keyF = 0;
    }

    if (m_mouseMode) {
        int mx = g_mouse.GetX();
        int my = g_mouse.GetY();
        if (g_mouse.GetLeftButton() == 1 || g_mouse.GetLeftButton() == 4) {
            std::list<BICaption*>::iterator itn = m_children.begin();
            while (itn != m_children.end()) {
                BICaption* childt = *itn;
                int x, y;
                childt->GetAbsPos(&x, &y);
                if (x <= mx && x + childt->m_width > mx && y <= my && y + childt->m_height > my) {
                    childt->OnClick();
                    break;
                }
                itn++;
            }
        } else if (g_mouse.GetWheel()) {
            std::list<BICaption*>::iterator itn = m_children.begin();
            while (itn != m_children.end()) {
                BICaption* childt = *itn;
                int x, y;
                childt->GetAbsPos(&x, &y);
                if (x <= mx && x + childt->m_width > mx && y <= my && y + childt->m_height > my) {
                    childt->OnWheel();
                    break;
                }
                itn++;
            }
        } else if (g_mouse.GetDX() || g_mouse.GetDY()) {
            std::list<BICaption*>::iterator itn = m_children.begin();
            while (itn != m_children.end()) {
                BICaption* childt = *itn;
                int x, y;
                childt->GetAbsPos(&x, &y);
                if (x <= mx && x + childt->m_width > mx && y <= my && y + childt->m_height > my) {
                    childt->OnMouseMove();
                    break;
                }
                itn++;
            }
        } else if ((g_mouse.GetDX() || g_mouse.GetDY()) && g_mouse.GetLeftButton() == 2) {
            // Never reached: the test above already took every move.
            std::list<BICaption*>::iterator itn = m_children.begin();
            while (itn != m_children.end()) {
                BICaption* childt = *itn;
                int x, y;
                childt->GetAbsPos(&x, &y);
                if (x <= mx && x + childt->m_width > mx && y <= my && y + childt->m_height > my) {
                    childt->OnDrag();
                    break;
                }
                itn++;
            }
        } else if (g_mouse.GetLeftButton() == 0) {
            std::list<BICaption*>::iterator itn = m_children.begin();
            while (itn != m_children.end()) {
                BICaption* childt = *itn;
                int x, y;
                childt->GetAbsPos(&x, &y);
                if (x <= mx && x + childt->m_width > mx && y <= my && y + childt->m_height > my) {
                    childt->OnHover();
                    break;
                }
                itn++;
            }
        }
    }
}

// Code 10, "row selected": fills the help line. `a` is the row kind
// (9 magic, 10 skill, 3 or 8 item) and `b` its index in the list.
// Spells and skills also show their costs against the acting member's
// points; for magic the pools depend on the caster (Sizz or Ai).
void BICaptionDeskTop::Notify(BICaption* sender, int code, intptr_t a, intptr_t b, intptr_t c)
{
    switch (code) {
    case 10:
        if (m_statusBox) {
            int id = g_session.m_party[g_gameFrame->m_game.m_menuActor->m_slot];
            CCharRecord* ch = &g_session.m_chars[id];
            std::string line11;
            std::string line2m;
            if (a == 9) {
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate; the name string is assigned as is.
                line11 = g_magicTable.GetMagicTypeInfo(g_spells.m_ids[b])->name;
#else
                line11 = Translate(g_magicTable.GetMagicTypeInfo(g_spells.m_ids[b])->name.c_str());
#endif
                line11 += ": ";
                line11 += g_magicTable.GetMagicTypeInfo(g_spells.m_ids[b])->desc;
                int fire = g_magicTable.GetMagicTypeInfo(g_spells.m_ids[b])->costFire;
                int water = g_magicTable.GetMagicTypeInfo(g_spells.m_ids[b])->costWater;
                int wind = g_magicTable.GetMagicTypeInfo(g_spells.m_ids[b])->costWind;
                int earth = g_magicTable.GetMagicTypeInfo(g_spells.m_ids[b])->costEarth;
                if (ch->m_engName == "sizz" || ch->m_engName == "sizz2") {
                    int earthHave;
                    int windHave;
                    int waterHave;
                    int fireHave;
                    char buf[200];
                    fireHave = ch->m_sp1;
                    waterHave = 0;
                    windHave = ch->m_sp2;
                    earthHave = ch->m_sp3;
                    if (water) {
#if defined(ARC_FAMILY_2001)
                        // The 2001 family does not translate, and the text ends with a space.
                        sprintf(buf, "\xbc\xf6(%d/%d) ", water, waterHave);
#else
                        sprintf(buf, Translate("\xbc\xf6(%d/%d)"), water, waterHave);
#endif
                        line2m += buf;
                    }
                    if (earth) {
#if defined(ARC_FAMILY_2001)
                        // The 2001 family does not translate, and the text ends with a space.
                        sprintf(buf, "\xc1\xf6(%d/%d) ", earth, earthHave);
#else
                        sprintf(buf, Translate("\xc1\xf6(%d/%d)"), earth, earthHave);
#endif
                        line2m += buf;
                    }
                    if (fire) {
#if defined(ARC_FAMILY_2001)
                        // The 2001 family does not translate, and the text ends with a space.
                        sprintf(buf, "\xc8\xad(%d/%d) ", fire, fireHave);
#else
                        sprintf(buf, Translate("\xc8\xad(%d/%d)"), fire, fireHave);
#endif
                        line2m += buf;
                    }
                    if (wind) {
#if defined(ARC_FAMILY_2001)
                        // The 2001 family does not translate, and the text ends with a space.
                        sprintf(buf, "\xc7\xb3(%d/%d) ", wind, windHave);
#else
                        sprintf(buf, Translate("\xc7\xb3(%d/%d)"), wind, windHave);
#endif
                        line2m += buf;
                    }
                } else if (ch->m_engName == "ai") {
                    int earthHave;
                    int windHave;
                    int waterHave;
                    int fireHave;
                    char buf[200];
                    fireHave = ch->m_sp1;
                    waterHave = ch->m_sp2;
                    windHave = 0;
                    earthHave = ch->m_sp3;
                    if (water) {
#if defined(ARC_FAMILY_2001)
                        // The 2001 family does not translate, and the text ends with a space.
                        sprintf(buf, "\xbc\xf6(%d/%d) ", water, waterHave);
#else
                        sprintf(buf, Translate("\xbc\xf6(%d/%d)"), water, waterHave);
#endif
                        line2m += buf;
                    }
                    if (earth) {
#if defined(ARC_FAMILY_2001)
                        // The 2001 family does not translate, and the text ends with a space.
                        sprintf(buf, "\xc1\xf6(%d/%d) ", earth, earthHave);
#else
                        sprintf(buf, Translate("\xc1\xf6(%d/%d)"), earth, earthHave);
#endif
                        line2m += buf;
                    }
                    if (fire) {
#if defined(ARC_FAMILY_2001)
                        // The 2001 family does not translate, and the text ends with a space.
                        sprintf(buf, "\xc8\xad(%d/%d) ", fire, fireHave);
#else
                        sprintf(buf, Translate("\xc8\xad(%d/%d)"), fire, fireHave);
#endif
                        line2m += buf;
                    }
                    if (wind) {
#if defined(ARC_FAMILY_2001)
                        // The 2001 family does not translate, and the text ends with a space.
                        sprintf(buf, "\xc7\xb3(%d/%d) ", wind, windHave);
#else
                        sprintf(buf, Translate("\xc7\xb3(%d/%d)"), wind, windHave);
#endif
                        line2m += buf;
                    }
                }
            } else if (a == 10) {
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate; the name string is assigned as is,
                // as in the magic branch.
                line11 = g_skillTable.GetSkillTypeInfo(g_skillList.m_ids[b])->name;
#else
                line11 = Translate(g_skillTable.GetSkillTypeInfo(g_skillList.m_ids[b])->name.c_str());
#endif
                line11 += ": ";
                line11 += g_skillTable.GetSkillTypeInfo(g_skillList.m_ids[b])->desc;
                int have3;
                int have1;
                int cost3;
                int have20;
                int cost1;
                int cost22;
                char buf[200];
                cost1 = g_skillTable.GetSkillTypeInfo(g_skillList.m_ids[b])->cost[0];
                cost22 = g_skillTable.GetSkillTypeInfo(g_skillList.m_ids[b])->cost[1];
                cost3 = g_skillTable.GetSkillTypeInfo(g_skillList.m_ids[b])->cost[2];
                have1 = ch->m_sp1;
                have20 = ch->m_sp2;
                have3 = ch->m_sp3;
                if (cost1) {
#if defined(ARC_FAMILY_2001)
                    // The 2001 family does not translate, and the text ends with a space.
                    sprintf(buf, "\xc1\xf6\xbc\xba(%d/%d) ", cost1, have1);
#else
                    sprintf(buf, Translate("\xc1\xf6\xbc\xba(%d/%d)"), cost1, have1);
#endif
                    line2m += buf;
                }
                if (cost22) {
#if defined(ARC_FAMILY_2001)
                    // The 2001 family does not translate, and the text ends with a space.
                    sprintf(buf, "\xb0\xa8\xbc\xba(%d/%d) ", cost22, have20);
#else
                    sprintf(buf, Translate("\xb0\xa8\xbc\xba(%d/%d)"), cost22, have20);
#endif
                    line2m += buf;
                }
                if (cost3) {
#if defined(ARC_FAMILY_2001)
                    // The 2001 family does not translate, and the text ends with a space.
                    sprintf(buf, "\xc3\xbc\xb7\xc2(%d/%d) ", cost3, have3);
#else
                    sprintf(buf, Translate("\xc3\xbc\xb7\xc2(%d/%d)"), cost3, have3);
#endif
                    line2m += buf;
                }
            } else if (a == 3 || a == 8) {
#if defined(ARC_FAMILY_2001)
                // The 2001 family uses the item key (+0x04); its ITM has no m_name.
                line11 = g_itemTable.GetItem(g_items.m_ids[b])->m_key;
#else
                line11 = g_itemTable.GetItem(g_items.m_ids[b])->m_name;
#endif
                line11 += ": ";
                line11 += g_itemTable.GetItem(g_items.m_ids[b])->m_description;
            } else {
                line11 = s_noHelp1;
                line2m = s_noHelp2;
            }
            m_statusBox->Notify(NULL, 10, (intptr_t)line11.c_str(), (intptr_t)line2m.c_str(), 0);
        }
        break;
    }
}

// ---------------------------------------------------------------------
// BIMenu: one menu window; the rows are its children
// ---------------------------------------------------------------------

BIMenu::BIMenu()
{
    m_rowCount = 0;
    m_opener = NULL;
    m_scroll = 0;
    m_cursor = 0;
    m_tabBar = NULL;
    m_pendingId = -1;
    m_hotkeys = 0;
}

BIMenu::~BIMenu()
{
}

void BIMenu::Layout()
{
}

void BIMenu::OnConfirm()
{
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
    PlayWave("\xc0\xfc\xc5\xf5 \xb8\xde\xb4\xba \xbc\xb1\xc5\xc3\xbd\xc3 \xb3\xaa\xb4\xc2 \xbc\xd2\xb8\xae.wav");
#else
    PlayWave("jutu menu lntksi nann cwri.wav");
#endif
    m_parent->DeactivateChildren(this);
    std::list<BICaption*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        (*it)->OnConfirm();
        it++;
    }
}

void BIMenu::OnHotkey()
{
    m_parent->DeactivateChildren(this);
    if (m_hotkeys) {
        std::list<BICaption*>::iterator it = m_children.begin();
        while (it != m_children.end()) {
            (*it)->OnHotkey();
            it++;
        }
    }
}

void BIMenu::OnBack()
{
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
    PlayWave("\xb8\xb6\xbf\xec\xbd\xba\xbf\xc2.wav");
#else
    PlayWave("mauhsson.wav");
#endif
    m_parent->DeactivateChildren(this);
    std::list<BICaption*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        (*it)->OnBack();
        it++;
    }
}

// Next: the rows first, then the tab bar (when there is one and the
// menu is active) moves to the next tab that has a menu, the desktop
// remembers it for this kind of menu and the menu is rebuilt.
void BIMenu::OnNext()
{
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
    PlayWave("\xb8\xb6\xbf\xec\xbd\xba\xbf\xc2.wav");
#else
    PlayWave("mauhsson.wav");
#endif
    m_parent->DeactivateChildren(this);
    std::list<BICaption*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        (*it)->OnNext();
        it++;
    }
    if (m_tabBar && m_active) {
        int old = m_tabBar->m_tab;
        m_tabBar->m_tab++;
        if (m_tabBar->m_tab > 3)
            m_tabBar->m_tab = 0;
        BICaptionDeskTop* desk = (BICaptionDeskTop*)m_parent;
        while (desk->m_parent)
            desk = (BICaptionDeskTop*)desk->m_parent;
        switch (m_menuId) {
        case 14:
        case 15:
        case 16:
        case 17:
            desk->m_equipTab = m_tabBar->m_tab;
            break;
        case 19:
        case 20:
        case 21:
        case 22:
            desk->m_itemTab = m_tabBar->m_tab;
            break;
        case 9:
        case 10:
        case 11:
        case 12:
            desk->m_magicTab = m_tabBar->m_tab;
            break;
        }
        int id = m_tabBar->m_ids[m_tabBar->m_tab];
        while (id == -1) {
            m_tabBar->m_tab++;
            if (m_tabBar->m_tab > 3)
                m_tabBar->m_tab = 0;
            id = m_tabBar->m_ids[m_tabBar->m_tab];
        }
        DeleteAllExcept(m_tabBar);
        BuildMenu(this, m_tabBar->m_ids[m_tabBar->m_tab], m_tabBar);
        RefreshRows();
    }
}

void BIMenu::OnDown()
{
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
    PlayWave("\xb8\xb6\xbf\xec\xbd\xba\xbf\xc2.wav");
#else
    PlayWave("mauhsson.wav");
#endif
    m_parent->DeactivateChildren(this);
    m_cursor++;
    if (m_cursor > m_rowCount - 1)
        m_cursor = 0;
    std::list<BICaption*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        (*it)->OnDown();
        it++;
    }
}

void BIMenu::OnUp()
{
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
    PlayWave("\xb8\xb6\xbf\xec\xbd\xba\xbf\xc2.wav");
#else
    PlayWave("mauhsson.wav");
#endif
    m_parent->DeactivateChildren(this);
    m_cursor--;
    if (m_cursor < 0)
        m_cursor = m_rowCount - 1;
    std::list<BICaption*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        (*it)->OnUp();
        it++;
    }
}

void BIMenu::OnClick()
{
    m_parent->DeactivateChildren(this);
    int mx = g_mouse.GetX();
    int myx = g_mouse.GetY();
    std::list<BICaption*>::iterator itn = m_children.begin();
    while (itn != m_children.end()) {
        BICaption* childt = *itn;
        int x, y;
        childt->GetAbsPos(&x, &y);
        if (x <= mx && x + childt->m_width > mx &&
            y <= myx && y + childt->m_height > myx) {
            childt->OnClick();
            break;
        }
        itn++;
    }
    m_active = 1;
}

// Dragging the window: the desktop keeps the position of the battle
// menus (ids 0-8) for the next time one opens.
void BIMenu::OnMouseMove()
{
    m_parent->DeactivateChildren(this);
    int mx = g_mouse.GetX();
    int myx = g_mouse.GetY();
    std::list<BICaption*>::iterator itn = m_children.begin();
    while (itn != m_children.end()) {
        BICaption* childt = *itn;
        int x, y;
        childt->GetAbsPos(&x, &y);
        if (x <= mx && x + childt->m_width > mx &&
            y <= myx && y + childt->m_height > myx) {
            childt->OnMouseMove();
            break;
        }
        itn++;
    }
    m_active = 1;
    switch (m_menuId) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8: {
        BICaptionDeskTop* desk = (BICaptionDeskTop*)m_parent;
        while (desk->m_parent)
            desk = (BICaptionDeskTop*)desk->m_parent;
        desk->m_menuX = m_x;
        desk->m_menuY = m_y;
        break;
    }
    }
}

void BIMenu::Deactivate()
{
    m_active = 0;
}

void BIMenu::OnHover()
{
    if (m_active == 0) {
        m_active = 1;
        m_parent->DeactivateChildren(this);
    }
    int mx = g_mouse.GetX();
    int myx = g_mouse.GetY();
    std::list<BICaption*>::iterator itn = m_children.begin();
    while (itn != m_children.end()) {
        BICaption* childt = *itn;
        int x, y;
        childt->GetAbsPos(&x, &y);
        if (x <= mx && x + childt->m_width > mx &&
            y <= myx && y + childt->m_height > myx) {
            childt->OnHover();
            break;
        }
        itn++;
    }
}

void BIMenu::OnWheel()
{
    if (m_active == 0) {
        m_active = 1;
        m_parent->DeactivateChildren(this);
    }
    std::list<BICaption*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        (*it)->OnWheel();
        it++;
    }
}

void BIMenu::Draw(CRC* rc)
{
    int hv;
    CActRes* act0;
    CSprRes* sprx;
    int y;
    int x;
    int w;
    DWORD colourn;
    act0 = (CActRes*)GetResMgr()->Get("system/dlgFrame.act");
    sprx = (CSprRes*)GetResMgr()->Get("system/dlgFrame.spr");
    colourn = 0xCCFFFFFF;
    w = (m_width - 29) / 20;
    hv = (m_height - 40) / 20;
    GetAbsPos(&x, &y);
    y += 20;
    if (rc->BeginScene()) {
        DrawDialogFrame(rc, x, y, w, hv, 0, 0xFFFFFFFF, 1);
        rc->EndScene();
    }
}

void BIMenu::RefreshRows()
{
    std::list<BICaption*>::iterator it2 = m_children.begin();
    while (it2 != m_children.end()) {
        BICaption* child = *it2;
        child->Notify(NULL, 1, 0, 0, 0);
        it2++;
    }
}

// Codes: 2 = a child was activated, 3 = refresh, 5 = the tab bar
// (sender) changed tab, 6 = an action was chosen (a = its id; the
// desktop gets code 8 queued for this menu), 8 = rebuild with that id.
void BIMenu::Notify(BICaption* sender, int code, intptr_t a, intptr_t b, intptr_t c)
{
    switch (code) {
    case 2:
        DeactivateChildren(sender);
        break;
    case 3:
        RefreshRows();
        break;
    case 5: {
        BIMenu* menu0;
        BIMenuTab* tab;
        tab = (BIMenuTab*)sender;
        DeleteAllExcept(tab);
        menu0 = this;
        BuildMenu(menu0, tab->m_ids[tab->m_tab], tab);
        if (menu0->m_opener && menu0->m_opener->m_preview)
            menu0->m_opener->m_preview->Notify(NULL, 4, -1, 0, 0);
        menu0->RefreshRows();
        break;
    }
    case 6: {
        BICaptionDeskTop* desk = (BICaptionDeskTop*)m_parent;
        while (desk->m_parent)
            desk = (BICaptionDeskTop*)desk->m_parent;
        desk->m_queue[this] = 8;
        m_pendingId = a;
        break;
    }
    case 8:
        if (m_pendingId != -1) {
            DeleteAll();
            BIMenu* menu = this;
            BuildMenu(menu, m_pendingId, NULL);
            if (menu->m_opener && menu->m_opener->m_preview)
                menu->m_opener->m_preview->Notify(NULL, 4, -1, 0, 0);
            m_pendingId = -1;
            menu->RefreshRows();
        }
        break;
    }
}

// ---------------------------------------------------------------------
// BIMenuList: one row of a menu.
// ---------------------------------------------------------------------

BIMenuList::BIMenuList()
{
    m_highlight = 0;
    m_kind = -1;
    m_open = 0;
    m_preview = 0;
}

BIMenuList::~BIMenuList()
{
}

void BIMenuList::OnHotkey()
{
    int hotkeyAction = BattleHotkeyAction(m_hotkey);
    if (hotkeyAction >= 0 ? IsActionDown(hotkeyAction) : IsKeyDown(m_hotkey))
    {
        m_active = 1;
        if (m_disabled == 0)
            m_highlight = 1;
        else
            m_highlight = 2;

        BIMenu* menu = (BIMenu*)m_parent;
        BICaption* root = m_parent;
        while (root->m_parent)
            root = root->m_parent;
        ((BICaptionDeskTop*)root)->m_mouseMode = 0;

        if (m_kind != 6 && m_kind != -1)
        {
            g_gameFrame->Message(NULL, 6, m_kind, m_index, 0);
            m_parent->Notify(this, 6, menu->m_menuId, 0, 0);
        }
        else if (m_kind == 6 && m_submenu != -1 && m_open == NULL)
        {
            BICaption* desk = m_parent;
            while (desk->m_parent)
                desk = desk->m_parent;
            BIMenu* sub = new BIMenu;
            sub->m_opener = this;
            m_open = sub;
            BuildMenu(sub, m_submenu, NULL);
            desk->AddChild(sub);
            if (m_submenu == 14 || m_submenu == 15 || m_submenu == 16 || m_submenu == 17)
                Notify(NULL, 9, (intptr_t)sub, 0, 0);
            m_open->m_parent->DeactivateChildren(m_open);
            m_open->RefreshRows();
            m_open->m_active = 1;
        }

        m_parent->DeactivateChildren(this);
        menu->m_cursor = m_index;
        if (menu->m_rowCount - 8 > 0)
        {
            int dt = menu->m_cursor - menu->m_scroll;
            if (dt < 0)
                menu->m_scroll += dt;
            else if (dt > 7)
#if defined(ARC_RELEASE_ROTP)
                menu->m_scroll = dt + menu->m_scroll - 7;
#else
                menu->m_scroll = menu->m_scroll + dt - 7;
#endif
            menu->NotifyAll(NULL, 0, 0, 0, 0);
        }
    }
}

void BIMenuList::OnConfirm()
{
    if (m_active && m_kind != 6 && m_kind != -1)
    {
        g_gameFrame->Message(NULL, 6, m_kind, m_index, 0);
        m_parent->Notify(NULL, 6, ((BIMenu*)m_parent)->m_menuId, 0, 0);
    }
}

void BIMenuList::OnBack()
{
    BIMenu* menu = (BIMenu*)m_parent;
    if (menu->m_opener)
    {
        BICaption* back = menu->m_opener->m_parent;
        back->m_parent->DeactivateChildren(back);
        back->m_active = 1;
        menu->DeactivateChildren(NULL);
    }
}

void BIMenuList::OnNext()
{
    BIMenu* menu = (BIMenu*)m_parent;
    if (m_kind == 6 && m_submenu != -1 && m_open)
    {
        m_open->m_parent->DeactivateChildren(m_open);
        m_open->RefreshRows();
        m_open->m_active = 1;
    }
}

// The menu sends this to every row after moving its cursor; the row
// under the cursor lights up and opens its submenu.
void BIMenuList::OnUp()
{
    BIMenu* menu = (BIMenu*)m_parent;
    if (menu->m_cursor == m_index)
    {
        m_active = 1;
        g_battleDesk.Notify(NULL, 10, m_kind, m_index, 0);
        if (m_disabled == 0)
            m_highlight = 1;
        else
            m_highlight = 2;

        if (m_kind == 6 && m_submenu != -1 && m_open == NULL)
        {
            BICaption* desk = m_parent;
            while (desk->m_parent)
                desk = desk->m_parent;
            BIMenu* sub = new BIMenu;
            sub->m_opener = this;
            m_open = sub;
            BuildMenu(sub, m_submenu, NULL);
            desk->AddChild(sub);
            if (m_submenu == 14 || m_submenu == 15 || m_submenu == 16 || m_submenu == 17)
                Notify(NULL, 9, (intptr_t)sub, 0, 0);
        }

        m_parent->DeactivateChildren(this);
        if (menu->m_opener)
        {
            int id = menu->m_opener->m_submenu;
            if ((id == 14 || id == 15 || id == 16 || id == 17) && m_disabled == 0)
                menu->m_opener->m_preview->Notify(NULL, 4, m_index, 0, 0);
        }
    }
    else
    {
        m_active = 0;
        m_highlight = 0;
    }
}

void BIMenuList::OnDown()
{
    BIMenuList::OnUp();
}

void BIMenuList::OnClick()
{
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
    PlayWave("\xc0\xfc\xc5\xf5 \xb8\xde\xb4\xba \xbc\xb1\xc5\xc3\xbd\xc3 \xb3\xaa\xb4\xc2 \xbc\xd2\xb8\xae.wav");
#else
    PlayWave("jutu menu lntksi nann cwri.wav");
#endif
    if (m_kind != 6 && m_kind != -1)
    {
        g_gameFrame->Message(NULL, 6, m_kind, m_index, 0);
        m_parent->Notify(NULL, 6, ((BIMenu*)m_parent)->m_menuId, 0, 0);
        // Empty test (likely a compiled-out debug line): emits no code
        // but moves the /Od register turn two steps, as in the original.
        if (m_kind && m_index)
            ;
    }
    m_active = 1;
}

void BIMenuList::OnHover()
{
    BIMenu* menu = (BIMenu*)m_parent;
    if (m_active == 0)
    {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb8\xb6\xbf\xec\xbd\xba\xbf\xc2.wav");
#else
        PlayWave("mauhsson.wav");
#endif
        menu->m_cursor = m_index;
        if (m_disabled == 0)
            m_highlight = 1;
        else
            m_highlight = 2;
        m_active = 1;
        g_battleDesk.Notify(NULL, 10, m_kind, m_index, 0);
        m_parent->DeactivateChildren(this);
    }
    if (menu->m_opener)
    {
        int idn = menu->m_opener->m_submenu;
        if ((idn == 14 || idn == 15 || idn == 16 || idn == 17) && m_disabled == 0)
            menu->m_opener->m_preview->Notify(NULL, 4, m_index, 0, 0);
    }
    if (m_kind != 6)
        return;
    if (m_kind == 6 && m_submenu != -1 && m_open == NULL)
    {
        BICaption* desk = m_parent;
        while (desk->m_parent)
            desk = desk->m_parent;
        BIMenu* sub = new BIMenu;
        sub->m_opener = this;
        m_open = sub;
        BuildMenu(sub, m_submenu, NULL);
        desk->AddChild(sub);
        if (m_submenu == 14 || m_submenu == 15 || m_submenu == 16 || m_submenu == 17)
            Notify(NULL, 9, (intptr_t)sub, 0, 0);
    }
}

void BIMenuList::OnMouseMove()
{
    if (m_active == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb8\xb6\xbf\xec\xbd\xba\xbf\xc2.wav");
#else
        PlayWave("mauhsson.wav");
#endif
    BIMenu* menu = (BIMenu*)m_parent;
    menu->m_cursor = m_index;
    m_active = 1;
    g_battleDesk.Notify(NULL, 10, m_kind, m_index, 0);
    if (m_disabled == 0)
        m_highlight = 1;
    else
        m_highlight = 2;
    m_parent->DeactivateChildren(this);
}

void BIMenuList::Deactivate()
{
    m_active = 0;
    m_highlight = 0;
    if (m_kind == 6 && m_submenu != -1 && m_open)
    {
        m_open->DeactivateChildren(NULL);
        BICaption* desk = m_parent;
        while (desk->m_parent)
            desk = desk->m_parent;
        desk->RemoveChild(m_open);
        m_open = 0;
        if (m_preview)
        {
            desk->RemoveChild(m_preview);
            m_preview = 0;
        }
    }
}

void BIMenuList::Draw(CRC* rc)
{
    BIMenu* menu = (BIMenu*)m_parent;
    if (m_index - menu->m_scroll < 8 && m_index - menu->m_scroll >= 0)
    {
        int x, y;
        GetAbsPos(&x, &y);
        if (rc->Lock())
        {
            std::string textv;
            if (m_highlight == 1)
            {
                textv = "&r" + std::string(m_text);
                rc->DrawString(x, y, textv.c_str(), 0, 255, 255, 255);
            }
            else if (m_highlight == 0)
            {
                if (m_disabled == 0)
                {
                    textv = m_text;
                    rc->DrawStringInv(x, y, textv.c_str(), 0, 255, 255, 255);
                }
                else
                {
                    textv = "&e" + std::string(m_text);
                    rc->DrawString(x, y, textv.c_str(), 0, 255, 255, 255);
                }
            }
            else
            {
                textv = "&b" + std::string(m_text);
                rc->DrawString(x, y, textv.c_str(), 0, 255, 255, 255);
            }
            rc->Unlock();
        }
    }
}

void BIMenuList::Notify(BICaption* sender, int code, intptr_t a, intptr_t b, intptr_t c)
{
    BIMenu* menu = (BIMenu*)m_parent;
    switch (code)
    {
    case 0:
        m_y = 20 - menu->m_scroll * 20 + m_index * 20;
        if (m_index - menu->m_scroll < 8 && m_index - menu->m_scroll >= 0)
            m_x = 0;
        else
            m_x = menu->m_width;
        break;
    case 1:
        menu->m_cursor = 0;
        if (m_index == 0)
        {
            m_active = 1;
            if (m_disabled == 0)
            {
                if (menu->m_opener)
                {
                    int id0 = menu->m_opener->m_submenu;
                    if (id0 == 14 || id0 == 15 || id0 == 16 || id0 == 17)
                        menu->m_opener->m_preview->Notify(NULL, 4, m_index, 0, 0);
                }
                m_highlight = 1;
            }
            else
                m_highlight = 2;
        }
        else
        {
            m_active = 0;
            m_highlight = 0;
        }
        break;
    case 9:
        {
            BICaption* desk = m_parent;
            while (desk->m_parent)
                desk = desk->m_parent;
            CArcturusFrame* frame = g_gameFrame;
            m_preview = new BIEquipStatusBox;
            m_preview->m_item = -1;
            m_preview->m_x = frame->GetRC()->m_width / 2 - 238;
            m_preview->m_y = 5;
            m_preview->m_width = 487;
            m_preview->m_height = 137;
            desk->AddChildBack(m_preview);
            BIScroller* scroller = new BIScroller;
            scroller->m_x = 0;
            scroller->m_y = 0;
            scroller->m_width = m_preview->m_width - 11;
            scroller->m_height = m_preview->m_height - 11;
            m_preview->AddChild(scroller);
            m_preview->Notify(NULL, 7, a, 0, 0);
        }
        break;
    }
}

void BIMenuList::Layout()
{
}

// ---------------------------------------------------------------------
// BIMenuScrollBar: the arrows and thumb beside a long menu.
// ---------------------------------------------------------------------

BIMenuScrollBar::BIMenuScrollBar()
{
    m_upState = 2;
    m_downState = 2;
    m_thumbState = 2;
}

BIMenuScrollBar::~BIMenuScrollBar()
{
}

void BIMenuScrollBar::Layout()
{
}

void BIMenuScrollBar::OnUp()
{
    BIMenu* menu = (BIMenu*)m_parent;
    int d = menu->m_cursor - menu->m_scroll;
    if (d < 0)
    {
        menu->m_scroll--;
        if (menu->m_scroll < 0)
            menu->m_scroll = menu->m_rowCount - 8;
    }
    else if (d > 7)
        menu->m_scroll = menu->m_rowCount - 8;
    menu->NotifyAll(NULL, 0, 0, 0, 0);
}

void BIMenuScrollBar::OnDown()
{
    BIMenu* menu = (BIMenu*)m_parent;
    int d = menu->m_cursor - menu->m_scroll;
    if (d > 7)
    {
        menu->m_scroll++;
        if (menu->m_scroll > menu->m_rowCount - 8)
            menu->m_scroll = 0;
    }
    else if (d < 0)
        menu->m_scroll = 0;
    menu->NotifyAll(NULL, 0, 0, 0, 0);
}

void BIMenuScrollBar::Deactivate()
{
    m_upState = 2;
    m_downState = 2;
    m_thumbState = 2;
    m_active = 0;
}

void BIMenuScrollBar::OnHover()
{
    int x, y;
    int my0 = g_mouse.GetY();
    GetAbsPos(&x, &y);
    if (my0 < y + 23)
    {
        m_upState = 0;
        m_downState = 2;
        m_thumbState = 2;
    }
    else if (my0 > y - 23 + m_height)
    {
        m_upState = 2;
        m_downState = 0;
        m_thumbState = 2;
    }
    else
    {
        m_upState = 2;
        m_downState = 2;
        m_thumbState = 0;
    }
    if (m_active == 0)
        m_active = 1;
}

void BIMenuScrollBar::OnDrag()
{
    BIMenu* menu2 = (BIMenu*)m_parent;
    int x, y;
    int my0 = g_mouse.GetY();
    GetAbsPos(&x, &y);
    menu2->m_scroll = (my0 - y - 23) * (menu2->m_rowCount - 7) / (m_height - 46);
    if (menu2->m_scroll < 0)
        menu2->m_scroll = 0;
    if (menu2->m_scroll > menu2->m_rowCount - 8)
        menu2->m_scroll = menu2->m_rowCount - 8;
    menu2->NotifyAll(NULL, 0, 0, 0, 0);
    m_active = 1;
}

void BIMenuScrollBar::OnWheel()
{
    BIMenu* menu = (BIMenu*)m_parent;
    int wheel = g_mouse.GetWheel();
    if (wheel < 0)
        menu->m_scroll += 3;
    else
        menu->m_scroll -= 3;
    if (menu->m_scroll < 0)
        menu->m_scroll = 0;
    if (menu->m_scroll > menu->m_rowCount - 8)
        menu->m_scroll = menu->m_rowCount - 8;
    menu->NotifyAll(NULL, 0, 0, 0, 0);
    m_active = 1;
}

void BIMenuScrollBar::OnMouseMove()
{
    m_active = 1;
}

void BIMenuScrollBar::OnClick()
{
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
    PlayWave("\xb8\xb6\xbf\xec\xbd\xba\xc5\xac\xb8\xaf.wav");
#else
    PlayWave("mauhssklrk.wav");
#endif
    BIMenu* menu2 = (BIMenu*)m_parent;
    int x, y;
    int my0 = g_mouse.GetY();
    GetAbsPos(&x, &y);
    if (my0 < y + 23)
    {
        m_upState = 1;
        m_downState = 2;
        m_thumbState = 2;
        menu2->m_scroll--;
        if (menu2->m_scroll < 0)
            menu2->m_scroll = 0;
    }
    else if (my0 > y - 23 + m_height)
    {
        m_upState = 2;
        m_downState = 1;
        m_thumbState = 2;
        menu2->m_scroll++;
        if (menu2->m_scroll > menu2->m_rowCount - 8)
            menu2->m_scroll = menu2->m_rowCount - 8;
    }
    else
    {
        m_upState = 2;
        m_downState = 2;
        m_thumbState = 1;
        SetCapture(this);
        menu2->m_scroll = (my0 - y - 23) * (menu2->m_rowCount - 7) / (m_height - 46);
    }
    menu2->NotifyAll(NULL, 0, 0, 0, 0);
    m_active = 1;
}

void BIMenuScrollBar::Draw(CRC* rc)
{
    if (rc->BeginScene())
    {
        BIMenu* menu = (BIMenu*)m_parent;
        if ((menu->m_height - 40) / 20 < menu->m_rowCount)
        {
            CSprRes* sprm;
            int n;
            CActRes* act2;
            int y;
            int i;
            int x;
            float pos2;
            int range2;
            act2 = (CActRes*)GetResMgr()->Get("system/widget.act");
            sprm = (CSprRes*)GetResMgr()->Get("system/widget.spr");
            GetAbsPos(&x, &y);
            x += 7;
            rc->DrawAct(x, y + 25, act2, sprm, 2, m_upState, 1.0f, 0, 0xFFFFFFFF, 1);
            rc->DrawAct(x, y + m_height - 25, act2, sprm, 0, m_downState, 1.0f, 0, 0xFFFFFFFF, 1);
            n = (menu->m_height - 40) / 20 - 2;
            for (i = 1; i <= n; i++)
                rc->DrawAct(x, y + 5 + i * 20, act2, sprm, 1, 0, 1.0f, 0, 0xFFFFFFFF, 1);
            rc->DrawAct(x, y + 16 + (i - 1) * 20, act2, sprm, 1, 0, 1.0f, 0, 0xFFFFFFFF, 1);
            range2 = menu->m_rowCount - (menu->m_height - 40) / 20;
            if (range2 == 0)
                range2 = 1;
            pos2 = (float)menu->m_scroll / range2;
            rc->DrawAct(x, (int)(y + ((menu->m_height - 40) / 20 - 3) * 20 * pos2 + 26.0f + 11.0f * pos2),
                        act2, sprm, 3, m_thumbState, 1.0f, 0, 0xFFFFFFFF, 1);
        }
        rc->EndScene();
    }
}

void BIMenuScrollBar::Notify(BICaption* sender, int code, intptr_t a, intptr_t b, intptr_t c)
{
}

// ---------------------------------------------------------------------
// BIMenuTab: the four tabs above the magic, equipment and item menus.
// ---------------------------------------------------------------------

BIMenuTab::BIMenuTab()
{
    m_tab = -1;
    m_ids[0] = -1;
    m_ids[1] = -1;
    m_ids[2] = -1;
    m_ids[3] = -1;
}

BIMenuTab::~BIMenuTab()
{
}

void BIMenuTab::Layout()
{
}

void BIMenuTab::Deactivate()
{
    m_active = 0;
}

void BIMenuTab::OnClick()
{
    int old;
    int id;
    BICaption* desk;
    int mxn;
    int y;
    int x;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
    PlayWave("\xb8\xb6\xbf\xec\xbd\xba\xc5\xac\xb8\xaf.wav");
#else
    PlayWave("mauhssklrk.wav");
#endif
    old = m_tab;
    mxn = g_mouse.GetX();
    GetAbsPos(&x, &y);
    desk = m_parent;
    while (desk->m_parent)
        desk = desk->m_parent;
    if (mxn < x + 25)
        m_tab = 0;
    else if (mxn < x + 50)
        m_tab = 1;
    else if (mxn < x + 75)
        m_tab = 2;
    else
        m_tab = 3;
    switch (((BIMenu*)m_parent)->m_menuId)
    {
    case 14:
    case 15:
    case 16:
    case 17:
        ((BICaptionDeskTop*)desk)->m_equipTab = m_tab;
        break;
    case 19:
    case 20:
    case 21:
    case 22:
        ((BICaptionDeskTop*)desk)->m_itemTab = m_tab;
        break;
    case 9:
    case 10:
    case 11:
    case 12:
        ((BICaptionDeskTop*)desk)->m_magicTab = m_tab;
        break;
    }
    id = m_ids[m_tab];
    if (id == -1)
        m_tab = old;
    else
    {
        m_parent->Notify(this, 5, 0, 0, 0);
        m_active = 1;
    }
}

void BIMenuTab::Draw(CRC* rc)
{
    if (m_tab == -1)
        return;
    int x, y;
    CBitmapRes* bmp;
    GetAbsPos(&x, &y);
    if (rc->Lock())
    {
        if (m_set == 0)
        {
            if (m_tab == 0)
                bmp = dynamic_cast<CBitmapRes*>(GetResMgr()->Get("UserInterface\\tab00.bmp"));
            else if (m_tab == 1)
                bmp = dynamic_cast<CBitmapRes*>(GetResMgr()->Get("UserInterface\\tab01.bmp"));
            else if (m_tab == 2)
                bmp = dynamic_cast<CBitmapRes*>(GetResMgr()->Get("UserInterface\\tab02.bmp"));
            else if (m_tab == 3)
                bmp = dynamic_cast<CBitmapRes*>(GetResMgr()->Get("UserInterface\\tab03.bmp"));
        }
        else if (m_set == 1)
        {
            if (m_tab == 0)
                bmp = dynamic_cast<CBitmapRes*>(GetResMgr()->Get("UserInterface\\tab04.bmp"));
            else if (m_tab == 1)
                bmp = dynamic_cast<CBitmapRes*>(GetResMgr()->Get("UserInterface\\tab05.bmp"));
            else if (m_tab == 2)
                bmp = dynamic_cast<CBitmapRes*>(GetResMgr()->Get("UserInterface\\tab06.bmp"));
            else if (m_tab == 3)
                bmp = dynamic_cast<CBitmapRes*>(GetResMgr()->Get("UserInterface\\tab07.bmp"));
        }
        else
        {
            if (m_tab == 0)
                bmp = dynamic_cast<CBitmapRes*>(GetResMgr()->Get("UserInterface\\tab08.bmp"));
            else if (m_tab == 1)
                bmp = dynamic_cast<CBitmapRes*>(GetResMgr()->Get("UserInterface\\tab09.bmp"));
            else if (m_tab == 2)
                bmp = dynamic_cast<CBitmapRes*>(GetResMgr()->Get("UserInterface\\tab10.bmp"));
            else if (m_tab == 3)
                bmp = dynamic_cast<CBitmapRes*>(GetResMgr()->Get("UserInterface\\tab11.bmp"));
        }
        rc->DrawBitmap(x, y, bmp, 1);
        rc->Unlock();
    }
}

void BIMenuTab::Notify(BICaption* sender, int code, intptr_t a, intptr_t b, intptr_t c)
{
}

// ---------------------------------------------------------------------
// BIScroller: the invisible handle that drags its parent window.
// ---------------------------------------------------------------------

BIScroller::BIScroller()
{
    m_dragX = 0;
    m_dragY = 0;
}

BIScroller::~BIScroller()
{
}

void BIScroller::Deactivate()
{
    m_active = 0;
}

void BIScroller::OnClick()
{
    int x, yv;
    int mx = g_mouse.GetX();
    int my = g_mouse.GetY();
    m_parent->GetAbsPos(&x, &yv);
    m_dragX = x - mx;
    m_dragY = yv - my;
    SetCapture(this);
    m_active = 1;
    m_parent->Notify(this, 2, 0, 0, 0);
    m_parent->Notify(this, 3, 0, 0, 0);
}

void BIScroller::OnDrag()
{
    int my0;
    CArcturusFrame* frame;
    int mxn;
    int y;
    int x;
    mxn = g_mouse.GetX();
    my0 = g_mouse.GetY();
    x = mxn + m_dragX;
    y = my0 + m_dragY;
    frame = g_gameFrame;
    if (x < 25)
        x = 25;
    if (y < 5)
        y = 5;
    if (x > frame->GetRC()->m_width - m_parent->m_width - 15)
        x = frame->GetRC()->m_width - m_parent->m_width - 15;
    if (y > frame->GetRC()->m_height - m_parent->m_height)
        y = frame->GetRC()->m_height - m_parent->m_height;
    m_parent->m_x = x;
    m_parent->m_y = y;
}

void BIScroller::Draw(CRC* rc)
{
}

void BIScroller::Notify(BICaption* sender, int code, intptr_t a, intptr_t b, intptr_t c)
{
}

// ---------------------------------------------------------------------
// BIEquipStatusBox: the equipment preview next to an item list. It
// forwards mouse events to the child under the pointer.
// ---------------------------------------------------------------------

BIEquipStatusBox::BIEquipStatusBox()
{
    m_active = 0;
}

BIEquipStatusBox::~BIEquipStatusBox()
{
}

void BIEquipStatusBox::OnClick()
{
    int mx = g_mouse.GetX();
    int myx = g_mouse.GetY();
    std::list<BICaption*>::iterator itn = m_children.begin();
    while (itn != m_children.end()) {
        BICaption* childt = *itn;
        int x, y;
        childt->GetAbsPos(&x, &y);
        if (x <= mx && x + childt->m_width > mx && y <= myx && y + childt->m_height > myx) {
            childt->OnClick();
            return;
        }
        itn++;
    }
}

void BIEquipStatusBox::OnDrag()
{
}

void BIEquipStatusBox::OnMouseMove()
{
    int mx = g_mouse.GetX();
    int myx = g_mouse.GetY();
    std::list<BICaption*>::iterator itn = m_children.begin();
    while (itn != m_children.end()) {
        BICaption* childt = *itn;
        int x, y;
        childt->GetAbsPos(&x, &y);
        if (x <= mx && x + childt->m_width > mx && y <= myx && y + childt->m_height > myx) {
            childt->OnMouseMove();
            return;
        }
        itn++;
    }
}

void BIEquipStatusBox::OnHover()
{
    int mx = g_mouse.GetX();
    int myx = g_mouse.GetY();
    std::list<BICaption*>::iterator itn = m_children.begin();
    while (itn != m_children.end()) {
        BICaption* childt = *itn;
        int x, y;
        childt->GetAbsPos(&x, &y);
        if (x <= mx && x + childt->m_width > mx && y <= myx && y + childt->m_height > myx) {
            childt->OnHover();
            return;
        }
        itn++;
    }
}

// Draws the preview: the frame bitmap, the acting member's field
// sprite, the icons of the eight equipped items (with the "ok" mark on
// those of the same type as the previewed row) and the six stats with
// the values after the change.
void BIEquipStatusBox::Draw(CRC* rc)
{
    int x, y;
    GetAbsPos(&x, &y);
    int id = g_session.m_party[g_gameFrame->m_game.m_menuActor->m_slot];
    CCharRecord* c = &g_session.m_chars[id];
    int items[8];
    items[0] = c->GetEquip7F0();
    items[1] = c->GetWeapon();
    items[2] = c->GetBody();
    items[3] = c->GetEquip7F4();
    items[4] = c->GetNeck();
    items[5] = c->GetShield();
    items[6] = c->GetAccessory1();
    items[7] = c->GetAccessory2();

    if (rc->Lock())
    {
        std::string name("UserInterface\\");
        name += "battleequip.bmp";
        CBitmapRes* bmp = dynamic_cast<CBitmapRes*>(GetResMgr()->Get(name));
        rc->DrawBitmap(x, y, bmp, 1);
        rc->Unlock();
    }

    if (rc->BeginScene())
    {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        std::string spr("\xc1\xd6\xbf\xac\xb1\xde\\\xc7\xca\xb5\xe5\\");
        std::string act("\xc1\xd6\xbf\xac\xb1\xde\\\xc7\xca\xb5\xe5\\");
#else
        std::string spr("juyeon\\fild\\");
        std::string act("juyeon\\fild\\");
#endif
        spr += c->m_engName + ".spr";
        act += c->m_engName + ".act";
        rc->DrawAct(x + 160, y + 102,
                    (CActRes*)GetResMgr()->Get(act.c_str()),
                    (CSprRes*)GetResMgr()->Get(spr.c_str()),
                    0, 0, 1.0f, 0, -1, 1);
        rc->EndScene();
    }

    if (rc->Lock())
    {
        int i1;
        int oy;
        int ox;
        char buf[128];
        ox = 142 - m_x;
        oy = 302 - m_y;
        for (i1 = 0; i1 < 2; i1++) {
            for (int j = 0; j < 4; j++) {
                sprintf(buf, "%s", g_itemTable.m_items[items[i1 * 4 + j]]->m_sprite.c_str());
                DrawBitmap(rc, i1 * 82 + 248 - ox, j * 28 + 314 - oy, buf, 1, 0xFFFFFF);
            }
        }
        rc->Unlock();
    }

    if (rc->BeginScene())
    {
        int j0;
        int is;
        int oyn;
        int after[6];
        const char* label[6];
        int ox;
        int kx;
        int now2[6];
        const char* mark[3];
        label[0] = "BP";
        label[1] = "ATK";
        label[2] = "DEF";
        label[3] = "SPD";
        label[4] = "MAG";
        label[5] = "CRI";
        mark[0] = "!";
        mark[1] = "-";
        mark[2] = ".";
        ox = 153 - m_x;
        oyn = 38 - m_y;

        if (m_item != -1) {
            for (is = 0; is < 2; is++) {
                for (j0 = 0; j0 < 4; j0++) {
                    if (g_itemTable.m_items[items[is * 4 + j0]]->m_type ==
                        g_itemTable.m_items[g_items.m_ids[m_item]]->m_type)
                        rc->DrawSpr(is * 82 + 260 - ox, j0 * 28 + 49 - oyn,
                                    (CSprRes*)GetResMgr()->Get("system\\ok_shop.spr"), 0, -1);
                }
            }
        }

        now2[0] = c->GetMaxBp();
        now2[1] = c->GetAttack();
        now2[2] = c->GetDefense();
        now2[3] = c->GetSpeed();
        now2[4] = c->GetMagicPower();
        now2[5] = c->GetCritical();

        if (m_item != -1) {
            CCharRecord tmp(*c);
            g_session.EquipByType(g_gameFrame->m_game.m_menuActor->m_slot,
                                  g_items.m_ids[m_item], &tmp);
            after[0] = tmp.GetMaxBp();
            after[1] = tmp.GetAttack();
            after[2] = tmp.GetDefense();
            after[3] = tmp.GetSpeed();
            after[4] = tmp.GetMagicPower();
            after[5] = tmp.GetCritical();
        } else {
            for (int k = 0; k < 6; k++)
                after[k] = now2[k];
        }

        for (kx = 0; kx < 6; kx++) {
            DrawFontText(rc, 491 - ox, (kx + 4) * 17 - 2 - oyn, label[kx], 0);
            DrawFontNumberRight(rc, 549 - ox, (kx + 4) * 17 - 2 - oyn, now2[kx], 1);
            if (after[kx] != now2[kx])
                DrawFontNumberRight(rc, 591 - ox, (kx + 4) * 17 - 2 - oyn, after[kx], 0);
            if (after[kx] < now2[kx])
                DrawSystemText(rc, 554 - ox, (kx + 4) * 17 - 2 - oyn, mark[2], 0);
            else if (after[kx] > now2[kx])
                DrawSystemText(rc, 554 - ox, (kx + 4) * 17 - 2 - oyn, mark[0], 0);
        }
        rc->EndScene();
    }
}

void BIEquipStatusBox::Notify(BICaption* sender, int code, intptr_t a, intptr_t b, intptr_t c)
{
    switch (code) {
    case 4:
        m_item = a;
        break;
    case 7:
    {
        BIMenu* menu = (BIMenu*)a;
        BIEquipStatuBoxReleaser* rel;
        rel = new BIEquipStatuBoxReleaser;
        rel->m_x = 16;
        rel->m_y = 12;
        rel->m_slot = 0;
        rel->m_menu = menu;
        AddChild(rel);
        rel = new BIEquipStatuBoxReleaser;
        rel->m_x = 16;
        rel->m_y = 40;
        rel->m_slot = 1;
        rel->m_menu = menu;
        AddChild(rel);
        rel = new BIEquipStatuBoxReleaser;
        rel->m_x = 16;
        rel->m_y = 68;
        rel->m_slot = 2;
        rel->m_menu = menu;
        AddChild(rel);
        rel = new BIEquipStatuBoxReleaser;
        rel->m_x = 16;
        rel->m_y = 96;
        rel->m_slot = 3;
        rel->m_menu = menu;
        AddChild(rel);
        rel = new BIEquipStatuBoxReleaser;
        rel->m_x = 186;
        rel->m_y = 12;
        rel->m_slot = 4;
        rel->m_menu = menu;
        AddChild(rel);
        rel = new BIEquipStatuBoxReleaser;
        rel->m_x = 186;
        rel->m_y = 40;
        rel->m_slot = 5;
        rel->m_menu = menu;
        AddChild(rel);
        rel = new BIEquipStatuBoxReleaser;
        rel->m_x = 186;
        rel->m_y = 68;
        rel->m_slot = 6;
        rel->m_menu = menu;
        AddChild(rel);
        rel = new BIEquipStatuBoxReleaser;
        rel->m_x = 186;
        rel->m_y = 96;
        rel->m_slot = 7;
        rel->m_menu = menu;
        AddChild(rel);
        break;
    }
    }
}

// ---------------------------------------------------------------------
// BIEquipStatuBoxReleaser: one equipment slot of the preview. Clicking
// it unequips the slot (frame message 7) and refreshes the item menu.
// ---------------------------------------------------------------------

BIEquipStatuBoxReleaser::BIEquipStatuBoxReleaser()
{
    m_active = 0;
    m_slot = -1;
    m_menu = NULL;
    m_width = 120;
    m_height = 32;
    m_flash = 0;
}

BIEquipStatuBoxReleaser::~BIEquipStatuBoxReleaser()
{
}

void BIEquipStatuBoxReleaser::OnClick()
{
    g_gameFrame->Message(NULL, 7, m_slot, 0, 0);
    m_menu->Notify(NULL, 6, m_menu->m_menuId, 0, 0);
    m_menu->Notify(NULL, 8, 0, 0, 0);
}

void BIEquipStatuBoxReleaser::OnHover()
{
    m_active = 1;
    m_flash = 1;
}

void BIEquipStatuBoxReleaser::OnMouseMove()
{
    m_active = 1;
    m_flash = 1;
}

void BIEquipStatuBoxReleaser::Draw(CRC* rc)
{
    int x, y;
    GetAbsPos(&x, &y);
    int id2 = g_session.m_party[g_gameFrame->m_game.m_menuActor->m_slot];
    CCharRecord* c = &g_session.m_chars[id2];
    int items[8];
    items[0] = c->GetEquip7F0();
    items[1] = c->GetWeapon();
    items[2] = c->GetBody();
    items[3] = c->GetEquip7F4();
    items[4] = c->GetNeck();
    items[5] = c->GetShield();
    items[6] = c->GetAccessory1();
    items[7] = c->GetAccessory2();
#if defined(ARC_FAMILY_2001)
    // The 2001 family uses the item key (+0x04).
    std::string name(g_itemTable.m_items[items[m_slot]]->m_key.c_str());
#else
    std::string name(g_itemTable.m_items[items[m_slot]]->m_name.c_str());
#endif
    if (m_flash == 0 && name[0] != '(' && name.size() > 10)
        name = CutName(name, 10);
    if (rc->Lock())
    {
        switch (m_slot) {
        case 0:
        case 1:
        case 2:
        case 3:
            if (m_flash != 0)
                rc->DrawString(x + 2, y + 2, (std::string("&r") + name).c_str(), 0, 255, 255, 255);
            else
                rc->DrawStringInv(x + 2, y + 2, name.c_str(), 0, 255, 255, 255);
            break;
        case 4:
        case 5:
        case 6:
        case 7:
            if (m_flash != 0)
                rc->DrawString(x + 29, y + 2, (std::string("&r") + name).c_str(), 0, 255, 255, 255);
            else
                rc->DrawStringInv(x + 29, y + 2, name.c_str(), 0, 255, 255, 255);
            break;
        }
        rc->Unlock();
    }
    if (m_flash != 0)
        m_flash--;
}

// ---------------------------------------------------------------------
// BIStatusBox: the one- or two-line help text at the bottom of the
// battle screen. Message 10 sets the text and shows it for 340 frames.
// ---------------------------------------------------------------------

BIStatusBox::BIStatusBox()
{
    m_active = 0;
    m_timer = 0;
    CArcturusFrame* frame = g_gameFrame;
    m_x = frame->GetRC()->m_width / 2 - 305;
    m_y = frame->GetRC()->m_height - 65;
    m_width = 605;
    m_height = 63;
    BIScroller* scroller = new BIScroller;
    scroller->m_x = 0;
    scroller->m_y = 0;
    scroller->m_width = m_width;
    scroller->m_height = m_height;
    AddChild(scroller);
}

BIStatusBox::~BIStatusBox()
{
}

void BIStatusBox::OnClick()
{
    if (m_timer == 0)
        return;
    int mx = g_mouse.GetX();
    int myx = g_mouse.GetY();
    std::list<BICaption*>::iterator itn = m_children.begin();
    while (itn != m_children.end()) {
        BICaption* childt = *itn;
        int x, y;
        childt->GetAbsPos(&x, &y);
        if (x <= mx && x + childt->m_width > mx && y <= myx && y + childt->m_height > myx) {
            childt->OnClick();
            return;
        }
        itn++;
    }
}

void BIStatusBox::Draw(CRC* rc)
{
    if (m_timer != 0)
        m_timer--;
    else
        return;
    int x, y;
    GetAbsPos(&x, &y);
    if (rc->BeginScene())
    {
        if (m_line2.empty())
            DrawFrameRow(rc, x, y + 49, m_width / 40 - 1, 0, 0xFFFFFFFF);
        else
            DrawMessageFrame(rc, x, y + 27, m_width / 40 - 1, 2, 0, 0xFFFFFFFF);
        rc->EndScene();
    }
    if (rc->Lock())
    {
        if (m_line2.empty())
            rc->DrawStringInv(x, y + 29, m_line1.c_str(), 0, 255, 255, 255);
        else
            rc->DrawStringInv(x, y + 7, m_line1.c_str(), 0, 255, 255, 255);
        if (!m_line2.empty())
            rc->DrawStringInv(x, y + 30, m_line2.c_str(), 0, 255, 255, 255);
        rc->Unlock();
    }
}

void BIStatusBox::Notify(BICaption* sender, int code, intptr_t a, intptr_t b, intptr_t c)
{
    switch (code) {
    case 10:
        m_line1 = a ? (const char*)a : "";
        if (m_line1.size() != 0)
            m_timer = 340;
        else
            m_timer = 0;
        m_line2 = b ? (const char*)b : "";
        break;
    }
}
