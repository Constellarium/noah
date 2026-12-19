// battle_ui_ai.cpp - the battle menu table. g_menuTable holds every
// command menu of the battle UI as a vector of headers, each with a
// vector of rows. Build makes the nine static command menus at start-up
// (WinMain); BuildList remakes one list menu (spells, skills, equipment,
// items, tactics) from the menu list objects (MenuLists.h) each time the
// player opens it. The menu texts are Korean message keys passed through
// Translate.

#include "Common.h"
#include "App.h"
#include "UI.h"
#include "Magic.h"
#include "Skill.h"
#include "Session.h"
#include "MenuLists.h"
#include "MenuTable.h"

CMenuTable g_menuTable;

// The text of a new row, never written. Only the row
// constructor reads it. A global, not a static: a static would be named
// in the checksum of the inline CMenuTable constructor before it, and
// the original's copy folds with the plain c3dactor ones. Written with an
// initializer: VC6 still puts it in .bss, but after g_menuTable, as in
// the original (without one it would come first).
char g_emptyText[4] = "";

// ---------------------------------------------------------------------
// Rows and headers
// ---------------------------------------------------------------------

CMenuRow::CMenuRow()
{
    m_hotkey = 0;
    m_index = -1;
    m_disabled = 0;
    strcpy(m_text, g_emptyText);
}

CMenuRow::CMenuRow(const char* text, char hotkey, int index, int kind,
                   int submenu, int disabled)
{
    m_hotkey = hotkey;
    m_index = index;
    m_kind = kind;
    m_disabled = disabled;
    m_submenu = submenu;
    strcpy(m_text, text);
}

void CMenuRow::Set(const char* text, char hotkey, int index, int kind,
                   int submenu, int disabled)
{
    strcpy(m_text, text);
    m_hotkey = hotkey;
    m_index = index;
    m_kind = kind;
    m_submenu = submenu;
    m_disabled = disabled;
}

CMenuHeader::CMenuHeader()
    : m_flag(0), m_id(-1), m_tab(-1)
{
    m_tabs[0] = -1;
    m_tabs[1] = -1;
    m_tabs[2] = -1;
    m_tabs[3] = -1;
}

CMenuHeader::~CMenuHeader()
{
    m_rows.erase(m_rows.begin(), m_rows.end());
}

// ---------------------------------------------------------------------
// The table
// ---------------------------------------------------------------------

void CMenuTable::Clear()
{
    m_menus.erase(m_menus.begin(), m_menus.end());
}

CMenuTable::~CMenuTable()
{
    Clear();
}

// The nine static command menus. All have the same eight rows; only the
// third differs: magic for menus 0 and 8, skills for the others (a
// character uses magic or skills, never both). Which character uses
// which menu id is not identified (the actor's +0x1D8).
//
//   row 0  attack     A  kind 0
//   row 1  defend     D  kind 1
//   row 2  magic/skill T kind 6, submenu 9 (magic) or 13 (skills)
//   row 3  item       I  kind 6, submenu 19
//   row 4  equipment  E  kind 6, submenu 14
//   row 5  auto battle U kind 6, submenu 18 (tactics)
//   row 6  move       M  kind 2
//   row 7  flee       F  kind 4
// E3 2001 is the English demo: its two menu helpers push English labels,
// and the empty lists say "No Equipment", "No Item", "No Magic",
// "No Skill". Limited Edition and Jewel keep the Korean texts.
#if defined(ARC_RELEASE_E3)
#define E3_TEXT(kor, eng) (eng)
#else
#define E3_TEXT(kor, eng) (kor)
#endif
#if defined(ARC_RELEASE_JEWEL) || defined(ARC_RELEASE_E3)
// E3 2001 has the same three functions.
// The 2001 family has no Translate, and Build is nine calls
// to two helpers that each build one menu: magic menus 0 and 8, and the
// skill menus 1-7, in the same order as below. The helpers come first in
// the object.
// One magic command menu (rows as in Build below), with the Korean
// texts pushed as literals. The function exists only in the 2001 family,
// where Build calls it; the DVD writes the nine menus out.
void CMenuTable::BuildMagicMenu(int id)
{
    CMenuHeader menu;
    menu.m_id = id;
    menu.m_flag = 1;
    menu.m_rows.resize(8, CMenuRow());
    menu.m_rows[0].Set(E3_TEXT("\xb0\xf8\xb0\xdd(A)", "Attack (A)"), 'A', 0, 0, -1, 0);
    menu.m_rows[1].Set(E3_TEXT("\xb9\xe6\xbe\xee(D)", "Defense (D)"), 'D', 1, 1, -1, 0);
    menu.m_rows[2].Set(E3_TEXT("\xb8\xb6\xb9\xfd(T)", "Magic (T)"), 'T', 2, 6, 0x09, 0);
    menu.m_rows[3].Set(E3_TEXT("\xbe\xc6\xc0\xcc\xc5\xdb(I)", "Item (I)"), 'I', 3, 6, 0x13, 0);
    menu.m_rows[4].Set(E3_TEXT("\xc0\xe5\xba\xf1(E)", "Equipment (E)"), 'E', 4, 6, 0x0E, 0);
    menu.m_rows[5].Set(E3_TEXT("\xc0\xda\xb5\xbf\xc0\xfc\xc5\xf5(U)", "Auto Battle (U)"), 'U', 5, 6, 0x12, 0);
    menu.m_rows[6].Set(E3_TEXT("\xc0\xcc\xb5\xbf(M)", "Move (M)"), 'M', 6, 2, -1, 0);
    menu.m_rows[7].Set(E3_TEXT("\xb5\xb5\xc1\xd6(F)", "Run away (F)"), 'F', 7, 4, -1, 0);
    m_menus.push_back(menu);
}

// One skill command menu (rows as in Build below), with the Korean
// texts pushed as literals. The function exists only in the 2001 family,
// where Build calls it; the DVD writes the nine menus out.
void CMenuTable::BuildSkillMenu(int id)
{
    CMenuHeader menu;
    menu.m_id = id;
    menu.m_flag = 1;
    menu.m_rows.resize(8, CMenuRow());
    menu.m_rows[0].Set(E3_TEXT("\xb0\xf8\xb0\xdd(A)", "Attack (A)"), 'A', 0, 0, -1, 0);
    menu.m_rows[1].Set(E3_TEXT("\xb9\xe6\xbe\xee(D)", "Defense (D)"), 'D', 1, 1, -1, 0);
    menu.m_rows[2].Set(E3_TEXT("\xbd\xba\xc5\xb3(T)", "Skill (T)"), 'T', 2, 6, 0x0D, 0);
    menu.m_rows[3].Set(E3_TEXT("\xbe\xc6\xc0\xcc\xc5\xdb(I)", "Item (I)"), 'I', 3, 6, 0x13, 0);
    menu.m_rows[4].Set(E3_TEXT("\xc0\xe5\xba\xf1(E)", "Equipment (E)"), 'E', 4, 6, 0x0E, 0);
    menu.m_rows[5].Set(E3_TEXT("\xc0\xda\xb5\xbf\xc0\xfc\xc5\xf5(U)", "Auto Battle (U)"), 'U', 5, 6, 0x12, 0);
    menu.m_rows[6].Set(E3_TEXT("\xc0\xcc\xb5\xbf(M)", "Move (M)"), 'M', 6, 2, -1, 0);
    menu.m_rows[7].Set(E3_TEXT("\xb5\xb5\xc1\xd6(F)", "Run away (F)"), 'F', 7, 4, -1, 0);
    m_menus.push_back(menu);
}

void CMenuTable::Build()
{
    BuildMagicMenu(0);
    BuildSkillMenu(1);
    BuildSkillMenu(2);
    BuildSkillMenu(3);
    BuildSkillMenu(4);
    BuildSkillMenu(7);
    BuildSkillMenu(6);
    BuildSkillMenu(5);
    BuildMagicMenu(8);
}
#else
// Limited Edition writes the nine menus out as the DVD
// does, but like the rest of the 2001 family it has no Translate: each
// label is pushed as a literal.
#if defined(ARC_RELEASE_LIMITED)
#define MENU_TEXT(text) (text)
#else
#define MENU_TEXT(text) Translate(text)
#endif
void CMenuTable::Build()
{
    // Menu 0.
    {
        CMenuHeader menu;
        menu.m_id = 0;
        menu.m_flag = 1;
        menu.m_rows.resize(8, CMenuRow());
        menu.m_rows[0].Set(MENU_TEXT("\xb0\xf8\xb0\xdd(A)"), 'A', 0, 0, -1, 0);
        menu.m_rows[1].Set(MENU_TEXT("\xb9\xe6\xbe\xee(D)"), 'D', 1, 1, -1, 0);
        menu.m_rows[2].Set(MENU_TEXT("\xb8\xb6\xb9\xfd(T)"), 'T', 2, 6, 0x09, 0);
        menu.m_rows[3].Set(MENU_TEXT("\xbe\xc6\xc0\xcc\xc5\xdb(I)"), 'I', 3, 6, 0x13, 0);
        menu.m_rows[4].Set(MENU_TEXT("\xc0\xe5\xba\xf1(E)"), 'E', 4, 6, 0x0E, 0);
        menu.m_rows[5].Set(MENU_TEXT("\xc0\xda\xb5\xbf\xc0\xfc\xc5\xf5(U)"), 'U', 5, 6, 0x12, 0);
        menu.m_rows[6].Set(MENU_TEXT("\xc0\xcc\xb5\xbf(M)"), 'M', 6, 2, -1, 0);
        menu.m_rows[7].Set(MENU_TEXT("\xb5\xb5\xc1\xd6(F)"), 'F', 7, 4, -1, 0);
        m_menus.push_back(menu);
    }

    // Menu 1.
    {
        CMenuHeader menu;
        menu.m_id = 1;
        menu.m_flag = 1;
        menu.m_rows.resize(8, CMenuRow());
        menu.m_rows[0].Set(MENU_TEXT("\xb0\xf8\xb0\xdd(A)"), 'A', 0, 0, -1, 0);
        menu.m_rows[1].Set(MENU_TEXT("\xb9\xe6\xbe\xee(D)"), 'D', 1, 1, -1, 0);
        menu.m_rows[2].Set(MENU_TEXT("\xbd\xba\xc5\xb3(T)"), 'T', 2, 6, 0x0D, 0);
        menu.m_rows[3].Set(MENU_TEXT("\xbe\xc6\xc0\xcc\xc5\xdb(I)"), 'I', 3, 6, 0x13, 0);
        menu.m_rows[4].Set(MENU_TEXT("\xc0\xe5\xba\xf1(E)"), 'E', 4, 6, 0x0E, 0);
        menu.m_rows[5].Set(MENU_TEXT("\xc0\xda\xb5\xbf\xc0\xfc\xc5\xf5(U)"), 'U', 5, 6, 0x12, 0);
        menu.m_rows[6].Set(MENU_TEXT("\xc0\xcc\xb5\xbf(M)"), 'M', 6, 2, -1, 0);
        menu.m_rows[7].Set(MENU_TEXT("\xb5\xb5\xc1\xd6(F)"), 'F', 7, 4, -1, 0);
        m_menus.push_back(menu);
    }

    // Menu 2.
    {
        CMenuHeader menu;
        menu.m_id = 2;
        menu.m_flag = 1;
        menu.m_rows.resize(8, CMenuRow());
        menu.m_rows[0].Set(MENU_TEXT("\xb0\xf8\xb0\xdd(A)"), 'A', 0, 0, -1, 0);
        menu.m_rows[1].Set(MENU_TEXT("\xb9\xe6\xbe\xee(D)"), 'D', 1, 1, -1, 0);
        menu.m_rows[2].Set(MENU_TEXT("\xbd\xba\xc5\xb3(T)"), 'T', 2, 6, 0x0D, 0);
        menu.m_rows[3].Set(MENU_TEXT("\xbe\xc6\xc0\xcc\xc5\xdb(I)"), 'I', 3, 6, 0x13, 0);
        menu.m_rows[4].Set(MENU_TEXT("\xc0\xe5\xba\xf1(E)"), 'E', 4, 6, 0x0E, 0);
        menu.m_rows[5].Set(MENU_TEXT("\xc0\xda\xb5\xbf\xc0\xfc\xc5\xf5(U)"), 'U', 5, 6, 0x12, 0);
        menu.m_rows[6].Set(MENU_TEXT("\xc0\xcc\xb5\xbf(M)"), 'M', 6, 2, -1, 0);
        menu.m_rows[7].Set(MENU_TEXT("\xb5\xb5\xc1\xd6(F)"), 'F', 7, 4, -1, 0);
        m_menus.push_back(menu);
    }

    // Menu 3.
    {
        CMenuHeader menu;
        menu.m_id = 3;
        menu.m_flag = 1;
        menu.m_rows.resize(8, CMenuRow());
        menu.m_rows[0].Set(MENU_TEXT("\xb0\xf8\xb0\xdd(A)"), 'A', 0, 0, -1, 0);
        menu.m_rows[1].Set(MENU_TEXT("\xb9\xe6\xbe\xee(D)"), 'D', 1, 1, -1, 0);
        menu.m_rows[2].Set(MENU_TEXT("\xbd\xba\xc5\xb3(T)"), 'T', 2, 6, 0x0D, 0);
        menu.m_rows[3].Set(MENU_TEXT("\xbe\xc6\xc0\xcc\xc5\xdb(I)"), 'I', 3, 6, 0x13, 0);
        menu.m_rows[4].Set(MENU_TEXT("\xc0\xe5\xba\xf1(E)"), 'E', 4, 6, 0x0E, 0);
        menu.m_rows[5].Set(MENU_TEXT("\xc0\xda\xb5\xbf\xc0\xfc\xc5\xf5(U)"), 'U', 5, 6, 0x12, 0);
        menu.m_rows[6].Set(MENU_TEXT("\xc0\xcc\xb5\xbf(M)"), 'M', 6, 2, -1, 0);
        menu.m_rows[7].Set(MENU_TEXT("\xb5\xb5\xc1\xd6(F)"), 'F', 7, 4, -1, 0);
        m_menus.push_back(menu);
    }

    // Menu 4.
    {
        CMenuHeader menu;
        menu.m_id = 4;
        menu.m_flag = 1;
        menu.m_rows.resize(8, CMenuRow());
        menu.m_rows[0].Set(MENU_TEXT("\xb0\xf8\xb0\xdd(A)"), 'A', 0, 0, -1, 0);
        menu.m_rows[1].Set(MENU_TEXT("\xb9\xe6\xbe\xee(D)"), 'D', 1, 1, -1, 0);
        menu.m_rows[2].Set(MENU_TEXT("\xbd\xba\xc5\xb3(T)"), 'T', 2, 6, 0x0D, 0);
        menu.m_rows[3].Set(MENU_TEXT("\xbe\xc6\xc0\xcc\xc5\xdb(I)"), 'I', 3, 6, 0x13, 0);
        menu.m_rows[4].Set(MENU_TEXT("\xc0\xe5\xba\xf1(E)"), 'E', 4, 6, 0x0E, 0);
        menu.m_rows[5].Set(MENU_TEXT("\xc0\xda\xb5\xbf\xc0\xfc\xc5\xf5(U)"), 'U', 5, 6, 0x12, 0);
        menu.m_rows[6].Set(MENU_TEXT("\xc0\xcc\xb5\xbf(M)"), 'M', 6, 2, -1, 0);
        menu.m_rows[7].Set(MENU_TEXT("\xb5\xb5\xc1\xd6(F)"), 'F', 7, 4, -1, 0);
        m_menus.push_back(menu);
    }

    // Menu 7.
    {
        CMenuHeader menu;
        menu.m_id = 7;
        menu.m_flag = 1;
        menu.m_rows.resize(8, CMenuRow());
        menu.m_rows[0].Set(MENU_TEXT("\xb0\xf8\xb0\xdd(A)"), 'A', 0, 0, -1, 0);
        menu.m_rows[1].Set(MENU_TEXT("\xb9\xe6\xbe\xee(D)"), 'D', 1, 1, -1, 0);
        menu.m_rows[2].Set(MENU_TEXT("\xbd\xba\xc5\xb3(T)"), 'T', 2, 6, 0x0D, 0);
        menu.m_rows[3].Set(MENU_TEXT("\xbe\xc6\xc0\xcc\xc5\xdb(I)"), 'I', 3, 6, 0x13, 0);
        menu.m_rows[4].Set(MENU_TEXT("\xc0\xe5\xba\xf1(E)"), 'E', 4, 6, 0x0E, 0);
        menu.m_rows[5].Set(MENU_TEXT("\xc0\xda\xb5\xbf\xc0\xfc\xc5\xf5(U)"), 'U', 5, 6, 0x12, 0);
        menu.m_rows[6].Set(MENU_TEXT("\xc0\xcc\xb5\xbf(M)"), 'M', 6, 2, -1, 0);
        menu.m_rows[7].Set(MENU_TEXT("\xb5\xb5\xc1\xd6(F)"), 'F', 7, 4, -1, 0);
        m_menus.push_back(menu);
    }

    // Menu 6.
    {
        CMenuHeader menu;
        menu.m_id = 6;
        menu.m_flag = 1;
        menu.m_rows.resize(8, CMenuRow());
        menu.m_rows[0].Set(MENU_TEXT("\xb0\xf8\xb0\xdd(A)"), 'A', 0, 0, -1, 0);
        menu.m_rows[1].Set(MENU_TEXT("\xb9\xe6\xbe\xee(D)"), 'D', 1, 1, -1, 0);
        menu.m_rows[2].Set(MENU_TEXT("\xbd\xba\xc5\xb3(T)"), 'T', 2, 6, 0x0D, 0);
        menu.m_rows[3].Set(MENU_TEXT("\xbe\xc6\xc0\xcc\xc5\xdb(I)"), 'I', 3, 6, 0x13, 0);
        menu.m_rows[4].Set(MENU_TEXT("\xc0\xe5\xba\xf1(E)"), 'E', 4, 6, 0x0E, 0);
        menu.m_rows[5].Set(MENU_TEXT("\xc0\xda\xb5\xbf\xc0\xfc\xc5\xf5(U)"), 'U', 5, 6, 0x12, 0);
        menu.m_rows[6].Set(MENU_TEXT("\xc0\xcc\xb5\xbf(M)"), 'M', 6, 2, -1, 0);
        menu.m_rows[7].Set(MENU_TEXT("\xb5\xb5\xc1\xd6(F)"), 'F', 7, 4, -1, 0);
        m_menus.push_back(menu);
    }

    // Menu 5.
    {
        CMenuHeader menu;
        menu.m_id = 5;
        menu.m_flag = 1;
        menu.m_rows.resize(8, CMenuRow());
        menu.m_rows[0].Set(MENU_TEXT("\xb0\xf8\xb0\xdd(A)"), 'A', 0, 0, -1, 0);
        menu.m_rows[1].Set(MENU_TEXT("\xb9\xe6\xbe\xee(D)"), 'D', 1, 1, -1, 0);
        menu.m_rows[2].Set(MENU_TEXT("\xbd\xba\xc5\xb3(T)"), 'T', 2, 6, 0x0D, 0);
        menu.m_rows[3].Set(MENU_TEXT("\xbe\xc6\xc0\xcc\xc5\xdb(I)"), 'I', 3, 6, 0x13, 0);
        menu.m_rows[4].Set(MENU_TEXT("\xc0\xe5\xba\xf1(E)"), 'E', 4, 6, 0x0E, 0);
        menu.m_rows[5].Set(MENU_TEXT("\xc0\xda\xb5\xbf\xc0\xfc\xc5\xf5(U)"), 'U', 5, 6, 0x12, 0);
        menu.m_rows[6].Set(MENU_TEXT("\xc0\xcc\xb5\xbf(M)"), 'M', 6, 2, -1, 0);
        menu.m_rows[7].Set(MENU_TEXT("\xb5\xb5\xc1\xd6(F)"), 'F', 7, 4, -1, 0);
        m_menus.push_back(menu);
    }

    // Menu 8.
    {
        CMenuHeader menu;
        menu.m_id = 8;
        menu.m_flag = 1;
        menu.m_rows.resize(8, CMenuRow());
        menu.m_rows[0].Set(MENU_TEXT("\xb0\xf8\xb0\xdd(A)"), 'A', 0, 0, -1, 0);
        menu.m_rows[1].Set(MENU_TEXT("\xb9\xe6\xbe\xee(D)"), 'D', 1, 1, -1, 0);
        menu.m_rows[2].Set(MENU_TEXT("\xb8\xb6\xb9\xfd(T)"), 'T', 2, 6, 0x09, 0);
        menu.m_rows[3].Set(MENU_TEXT("\xbe\xc6\xc0\xcc\xc5\xdb(I)"), 'I', 3, 6, 0x13, 0);
        menu.m_rows[4].Set(MENU_TEXT("\xc0\xe5\xba\xf1(E)"), 'E', 4, 6, 0x0E, 0);
        menu.m_rows[5].Set(MENU_TEXT("\xc0\xda\xb5\xbf\xc0\xfc\xc5\xf5(U)"), 'U', 5, 6, 0x12, 0);
        menu.m_rows[6].Set(MENU_TEXT("\xc0\xcc\xb5\xbf(M)"), 'M', 6, 2, -1, 0);
        menu.m_rows[7].Set(MENU_TEXT("\xb5\xb5\xc1\xd6(F)"), 'F', 7, 4, -1, 0);
        m_menus.push_back(menu);
    }
}
#undef MENU_TEXT
#endif

// Used for the special attack row. The new row goes to
// the end of the vector with its index; the other rows only get their
// index moved, so the vector is no longer in index order.
void CMenuTable::InsertRow(int menuId, const char* text, char hotkey,
                           int index, int kind, int submenu)
{
    int menuCount = m_menus.size();
    int i;
    for (i = 0; i < menuCount; i++)
    {
        if (m_menus[i].m_id == menuId)
            break;
    }
    // BUG-UI-003: InsertRow did not check that menuId was found.
    if (i == menuCount)
        return;

    int j;
    int numRows = m_menus[i].m_rows.size();
    for (j = 0; j < numRows; j++)
    {
        if (m_menus[i].m_rows[j].m_index >= index)
            m_menus[i].m_rows[j].m_index++;
    }

    CMenuRow newRow(text, hotkey, index, kind, submenu, 0);
    m_menus[i].m_rows.push_back(newRow);
}

void CMenuTable::ReplaceRow(int menuId, const char* text, char hotkey,
                            int index, int kind, int submenu)
{
    int menuCount = m_menus.size();
    int i;
    for (i = 0; i < menuCount; i++)
    {
        if (m_menus[i].m_id == menuId)
            break;
    }
    // BUG-UI-003: ReplaceRow did not check that menuId or row index was found.
    if (i == menuCount)
        return;

    int j;
    int numRows = m_menus[i].m_rows.size();
    for (j = 0; j < numRows; j++)
    {
        if (m_menus[i].m_rows[j].m_index == index)
            break;
    }
    if (j < numRows)
        m_menus[i].m_rows.erase(m_menus[i].m_rows.begin() + j);

#if defined(ARC_RELEASE_CHINA)
    // China builds the row in a temporary and copies it into newRow.
    CMenuRow newRow = CMenuRow(text, hotkey, index, kind, submenu, 0);
#else
    CMenuRow newRow(text, hotkey, index, kind, submenu, 0);
#endif
    m_menus[i].m_rows.push_back(newRow);
}

int CMenuTable::BuildList(int id, int actor)
{
    switch (id)
    {
    case 14: case 15: case 16: case 17:
        return BuildEquipList(id, actor);
    case 19: case 20: case 21: case 22:
        return BuildItemList(id, actor);
    case 9: case 10: case 11: case 12:
        return BuildMagicList(id, actor);
    case 13:
        return BuildSkillList(id, actor);
    case 18:
        return BuildTacticList(id, actor);
    default:
        ShowError("\xb8\xde\xb4\xba\xb8\xb8\xb5\xe9\xb1\xe2 \xbd\xc7\xc6\xf3");     // "making the menu failed" (sic)
        return -1;
    }
}

// The four equipment tabs list the owned items of item list categories
// 6, 12, 13 and 14. A row is disabled when the character cannot equip
// the item.
int CMenuTable::BuildEquipList(int id, int actor)
{
    if (id == 14)
        g_items.Build(6, 0);
    else if (id == 15)
        g_items.Build(12, 0);
    else if (id == 16)
        g_items.Build(13, 0);
    else if (id == 17)
        g_items.Build(14, 0);
    else
        ShowError("This Menu is not Equip Menu");

    int i;
    std::vector<CMenuHeader>::iterator iter;
    iter = m_menus.begin();
    while (iter != m_menus.end())
    {
        if (iter->m_id == id)
        {
            m_menus.erase(iter);
            break;
        }
        iter++;
    }

    CMenuHeader newMenu;
    newMenu.m_id = id;
    newMenu.m_flag = 0;
    if (g_items.m_count == 0)
    {
        newMenu.m_flag = 0;
        newMenu.m_rows.resize(1, CMenuRow());
#if defined(ARC_FAMILY_2001)
        // The 2001 family uses the text without Translate.
        newMenu.m_rows[0].Set(E3_TEXT("\xc0\xe5\xba\xf1\xb0\xa1 \xbe\xf8\xc0\xbd", "No Equipment"), ' ', 0, 7, -1, 1);  // "no equipment"
#else
        newMenu.m_rows[0].Set(Translate("\xc0\xe5\xba\xf1\xb0\xa1 \xbe\xf8\xc0\xbd"), ' ', 0, 7, -1, 1);  // "no equipment"
#endif
    }
    else
    {
        newMenu.m_rows.resize(g_items.m_count, CMenuRow());
        for (i = 0; i < g_items.m_count; i++)
        {
            std::string name(g_items.m_names[i]);
            char buf[20];
            sprintf(buf, " x %d", g_items.m_counts[i]);
            name += buf;
            if (g_session.CanEquip(g_session.m_party[actor], g_items.m_ids[i]))
                newMenu.m_rows[i].Set(name.c_str(), ' ', i, 8, -1, 0);
            else
                newMenu.m_rows[i].Set(name.c_str(), ' ', i, 8, -1, 1);
        }
    }

    int tab;
    if (id == 14)
        tab = 0;
    else if (id == 15)
        tab = 1;
    else if (id == 16)
        tab = 2;
    else if (id == 17)
        tab = 3;
    else
        tab = -1;
    newMenu.m_tab = tab;
    newMenu.m_tabs[0] = 14;
    newMenu.m_tabs[1] = 15;
    newMenu.m_tabs[2] = 16;
    newMenu.m_tabs[3] = 17;
    m_menus.push_back(newMenu);
    return m_menus.size() - 1;
}

// The four item tabs: item list categories 16-19. `actor` is not used.
int CMenuTable::BuildItemList(int id, int actor)
{
    if (id == 19)
        g_items.Build(16, 0);
    else if (id == 20)
        g_items.Build(17, 0);
    else if (id == 21)
        g_items.Build(18, 0);
    else if (id == 22)
        g_items.Build(19, 0);
    else
        ShowError("This Menu is not Item Menu");

    int i;
    std::vector<CMenuHeader>::iterator iter;
    iter = m_menus.begin();
    while (iter != m_menus.end())
    {
        if (iter->m_id == id)
        {
            m_menus.erase(iter);
            break;
        }
        iter++;
    }

    CMenuHeader newMenu;
    newMenu.m_id = id;
    newMenu.m_flag = 0;
    if (g_items.m_count == 0)
    {
        newMenu.m_flag = 0;
        newMenu.m_rows.resize(1, CMenuRow());
#if defined(ARC_FAMILY_2001)
        // The 2001 family uses the text without Translate.
        newMenu.m_rows[0].Set(E3_TEXT("\xbe\xc6\xc0\xcc\xc5\xdb\xc0\xcc \xbe\xf8\xc0\xbd", "No Item"), ' ', 0, 7, -1, 1);  // "no items"
#else
        newMenu.m_rows[0].Set(Translate("\xbe\xc6\xc0\xcc\xc5\xdb\xc0\xcc \xbe\xf8\xc0\xbd"), ' ', 0, 7, -1, 1);  // "no items"
#endif
    }
    else
    {
        newMenu.m_rows.resize(g_items.m_count, CMenuRow());
        for (i = 0; i < g_items.m_count; i++)
        {
            std::string name(g_items.m_names[i]);
            char buf[20];
            sprintf(buf, " x %d", g_items.m_counts[i]);
            name += buf;
            newMenu.m_rows[i].Set(name.c_str(), ' ', i, 3, -1, 0);
        }
    }

    int tab;
    if (id == 19)
        tab = 0;
    else if (id == 20)
        tab = 1;
    else if (id == 21)
        tab = 2;
    else if (id == 22)
        tab = 3;
    else
        tab = -1;
    newMenu.m_tab = tab;
    newMenu.m_tabs[0] = 19;
    newMenu.m_tabs[1] = 20;
    newMenu.m_tabs[2] = 21;
    newMenu.m_tabs[3] = 22;
    m_menus.push_back(newMenu);
    return m_menus.size() - 1;
}

// The four magic tabs: magic list categories 0-3 (fire, water, wind,
// earth) of party slot `actor`. The hotkey is the spell's #key letter;
// a spell the character cannot pay for is disabled.
int CMenuTable::BuildMagicList(int id, int actor)
{
    if (id == 9)
        g_spells.Build(0, actor);
    else if (id == 10)
        g_spells.Build(1, actor);
    else if (id == 11)
        g_spells.Build(2, actor);
    else if (id == 12)
        g_spells.Build(3, actor);
    else
        ShowError("This Menu is not Magic Menu");

    int i;
    std::vector<CMenuHeader>::iterator iter;
    iter = m_menus.begin();
    while (iter != m_menus.end())
    {
        if (iter->m_id == id)
        {
            m_menus.erase(iter);
            break;
        }
        iter++;
    }

    CMenuHeader newMenu;
    newMenu.m_id = id;
    newMenu.m_flag = 0;
    if (g_spells.m_count == 0)
    {
        newMenu.m_flag = 0;
        newMenu.m_rows.resize(1, CMenuRow());
#if defined(ARC_FAMILY_2001)
        // The 2001 family uses the text without Translate.
        newMenu.m_rows[0].Set(E3_TEXT("\xb8\xb6\xb9\xfd\xc0\xcc \xbe\xf8\xc0\xbd", "No Magic"), ' ', 0, 7, -1, 1);  // "no magic"
#else
        newMenu.m_rows[0].Set(Translate("\xb8\xb6\xb9\xfd\xc0\xcc \xbe\xf8\xc0\xbd"), ' ', 0, 7, -1, 1);  // "no magic"
#endif
    }
    else
    {
        newMenu.m_rows.resize(g_spells.m_count, CMenuRow());
        for (i = 0; i < g_spells.m_count; i++)
        {
            char text[50];
#if defined(ARC_FAMILY_2001)
            // The 2001 family uses the name without Translate.
            strcpy(text, g_magicTable.GetMagicTypeInfo(g_spells.m_ids[i])->name.c_str());
#else
            strcpy(text, Translate(g_magicTable.GetMagicTypeInfo(g_spells.m_ids[i])->name.c_str()));
#endif
            int why = 0;
            if (g_session.CanCast(actor, g_spells.m_ids[i], &why))
                newMenu.m_rows[i].Set(text, g_magicTable.GetMagicTypeInfo(g_spells.m_ids[i])->key[0], i, 9, -1, 0);
            else
                newMenu.m_rows[i].Set(text, g_magicTable.GetMagicTypeInfo(g_spells.m_ids[i])->key[0], i, 9, -1, 1);
        }
    }

    int tab;
    if (id == 9)
        tab = 0;
    else if (id == 10)
        tab = 1;
    else if (id == 11)
        tab = 2;
    else if (id == 12)
        tab = 3;
    else
        tab = -1;
    newMenu.m_tab = tab;
    newMenu.m_tabs[0] = 9;
    newMenu.m_tabs[1] = 10;
    newMenu.m_tabs[2] = 11;
    newMenu.m_tabs[3] = 12;
    m_menus.push_back(newMenu);
    return m_menus.size() - 1;
}

// One page with every learned skill of party slot `actor` (skill list
// category 3); a skill without enough points is disabled. No tabs.
int CMenuTable::BuildSkillList(int id, int actor)
{
    g_skillList.Build(3, actor);

    int i;
    std::vector<CMenuHeader>::iterator iter;
    iter = m_menus.begin();
    while (iter != m_menus.end())
    {
        if (iter->m_id == id)
        {
            m_menus.erase(iter);
            break;
        }
        iter++;
    }

    CMenuHeader newMenu;
    newMenu.m_id = id;
    newMenu.m_flag = 0;
    if (g_skillList.m_count == 0)
    {
        newMenu.m_flag = 0;
        newMenu.m_rows.resize(1, CMenuRow());
#if defined(ARC_FAMILY_2001)
        // The 2001 family uses the text without Translate.
        newMenu.m_rows[0].Set(E3_TEXT("\xbd\xba\xc5\xb3\xc0\xcc \xbe\xf8\xc0\xbd", "No Skill"), ' ', 0, 7, -1, 1);  // "no skills"
#else
        newMenu.m_rows[0].Set(Translate("\xbd\xba\xc5\xb3\xc0\xcc \xbe\xf8\xc0\xbd"), ' ', 0, 7, -1, 1);  // "no skills"
#endif
    }
    else
    {
        newMenu.m_rows.resize(g_skillList.m_count, CMenuRow());
        for (i = 0; i < g_skillList.m_count; i++)
        {
            char text[50];
#if defined(ARC_FAMILY_2001)
            // The 2001 family uses the name without Translate.
            strcpy(text, g_skillTable.GetSkillTypeInfo(g_skillList.m_ids[i])->name.c_str());
#else
            strcpy(text, Translate(g_skillTable.GetSkillTypeInfo(g_skillList.m_ids[i])->name.c_str()));
#endif
            if (g_session.CanUseSkill(actor, g_skillList.m_ids[i]))
                newMenu.m_rows[i].Set(text, g_skillTable.GetSkillTypeInfo(g_skillList.m_ids[i])->key[0], i, 10, -1, 0);
            else
                newMenu.m_rows[i].Set(text, g_skillTable.GetSkillTypeInfo(g_skillList.m_ids[i])->key[0], i, 10, -1, 1);
        }
    }

    newMenu.m_tab = -1;
    m_menus.push_back(newMenu);
    return m_menus.size() - 1;
}

// The auto-battle tactics: five fixed rows with the hotkeys 1-5.
int CMenuTable::BuildTacticList(int id, int actor)
{
    if (id != 18)
        ShowError("This Menu is not Tactics Menu");

    int i;
    std::vector<CMenuHeader>::iterator iter;
    iter = m_menus.begin();
    while (iter != m_menus.end())
    {
        if (iter->m_id == id)
        {
            m_menus.erase(iter);
            break;
        }
        iter++;
    }

    CMenuHeader newMenu;
    newMenu.m_id = id;
    newMenu.m_flag = 1;
    newMenu.m_rows.resize(5, CMenuRow());

    std::string tacticNames[5];
#if defined(ARC_FAMILY_2001)
    // The 2001 family uses the tactic names without Translate.
    tacticNames[0] = E3_TEXT("\xbf\xad\xc7\xf7\xb0\xf8\xb0\xdd", "Hot Blood");    // all-out attack
    tacticNames[1] = E3_TEXT("\xb0\xf8\xb0\xdd\xbf\xec\xbc\xb1", "Offensive");    // attack first
    tacticNames[2] = E3_TEXT("\xb5\xb5\xb8\xc1\xbf\xec\xbc\xb1", "Defensive");    // flee first
    tacticNames[3] = E3_TEXT("\xb0\xf8\xb0\xdd\xc1\xf6\xbf\xf8", "Supporter");    // support
    tacticNames[4] = E3_TEXT(" \xc4\xbf\xbd\xba\xc5\xd2", "Custom");     // custom, with a leading space
    // E3 2001 uses the English tactic names.
#else
    tacticNames[0] = Translate("\xbf\xad\xc7\xf7\xb0\xf8\xb0\xdd");    // all-out attack
    tacticNames[1] = Translate("\xb0\xf8\xb0\xdd\xbf\xec\xbc\xb1");    // attack first
    tacticNames[2] = Translate("\xb5\xb5\xb8\xc1\xbf\xec\xbc\xb1");    // flee first
    tacticNames[3] = Translate("\xb0\xf8\xb0\xdd\xc1\xf6\xbf\xf8");    // support
    tacticNames[4] = Translate("\xc4\xbf\xbd\xba\xc5\xd2");      // custom
#endif

    for (i = 0; i < 5; i++)
    {
        char text[50];
        char num[12];
        strcpy(text, tacticNames[i].c_str());
        sprintf(num, "(%c)", i + '1');
        strcat(text, num);
        newMenu.m_rows[i].Set(text, i + '1', i, 5, -1, 0);
    }

    newMenu.m_tab = -1;
    m_menus.push_back(newMenu);
    return m_menus.size() - 1;
}
