// ui_pane_world.cpp - the three tabs of the in-game menu
// (UIStatusTab, UIDiaryTab, UITacticsTab) and the option page.
//
// The status tab shows a column of party icons on the left and five tab
// icons on top (Status, Item, Equip, Magic, Skill); a magic user has no
// Skill tab and a skill user no Magic tab. A right click on a party icon
// opens the move up / move down menu. The diary tab holds the item,
// monster and scrap encyclopaedias and the Records / Options / Exit
// icons; the tactics tab one page. The option page sets the volume, the
// frame skip, the UI skin and the control scheme.

#include "Common.h"
#include "App.h"
#include "Input.h"
#include "RC.h"
#include "UiHud.h"
#include "Wave.h"
#include "Session.h"
#include "SceneManager.h"
#include "ArcturusFrame.h"
#include "ArcturusActor.h"
#include "3dContext.h"
#include "UI.h"
#include "UIWidgets.h"
// Mixer.h comes after UIWidgets.h: inline functions are emitted in the order
// they are defined, so CMixer::GetMaximum follows UIGroupBox::Get and takes
// the UISpin vtable names (deviant checksum); UIGroupBox::Get folds with
// UISpin::Get, as in the original.
#include "Mixer.h"
#include "platform/settings.h"
#include "UIPanes.h"

#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
// Declared in GameData.h. Named here so this file does not include
// that header (it pulls Magic/Skill/Monster/MenuTable).
void __fastcall LoadDoubleByteFont(const char* name);
#endif

// The number of skin bitmaps; -1 until the option page has looked.
static int s_skinCount = -1;                    // 0067A1F8

// Frame counters of the two tabs' 3D passes; counted, never read.
static int s_statusFrame = 0;                   // 00E2D1B4
static int s_diaryFrame = 0;                    // 00E2D1B8

char** g_skinNames = 0;                         // 00E2D1BC

// ---------------------------------------------------------------------
// UIStatusTab

UIStatusTab::UIStatusTab()
{
    m_item = new UIItemPane;
    m_equip = new UIEquipPane;
    m_status = new UIStatusPane;
    m_magic = new UIMagicPane;
    m_skill = new UISkillPane;
    m_page = m_item;
}

UIStatusTab::~UIStatusTab()
{
    std::vector<UICheckIcon*>::iterator memberIt;
    std::vector<UIZoomIcon*>::iterator tabsIt;

    memberIt = m_members.begin();
    while (memberIt != m_members.end())
    {
        delete *memberIt;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *memberIt = 0;
#endif
        memberIt++;
    }
    m_members.erase(m_members.begin(), m_members.end());

    tabsIt = m_tabs.begin();
    while (tabsIt != m_tabs.end())
    {
        delete *tabsIt;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *tabsIt = 0;
#endif
        tabsIt++;
    }
    m_tabs.erase(m_tabs.begin(), m_tabs.end());

    delete m_item;
    delete m_equip;
    delete m_status;
    delete m_magic;
    delete m_skill;
#if !defined(ARC_FAMILY_2001)
    // The 2001 family does not store NULL after the deletes.
    m_item = 0;
    m_equip = 0;
    m_status = 0;
    m_magic = 0;
    m_skill = 0;
#endif
}

// Show page n: 0 status, 1 item, 2 equipment, 3 magic, 4 skill. A skill
// user gets the skill page for 3 and a magic user the magic page for 4,
// and the tab highlight moves to the tab that is shown.
void UIStatusTab::Select(int n)
{
    switch (n)
    {
    case 0:
        m_page = m_status;
        break;
    case 1:
        m_page = m_item;
        break;
    case 2:
        m_page = m_equip;
        break;
    case 3:
        if (g_curChar->m_usesMagic == 1)
        {
            m_page = m_magic;
        }
        else
        {
            m_page = m_skill;
            n = 4;
            if (m_curTab)
                m_curTab->Deselect();
            m_curTab = m_tabs[n];
            m_curTab->Select();
            m_curTab->Pulse(1);
        }
        break;
    case 4:
        if (g_curChar->m_usesMagic == 0)
        {
            m_page = m_skill;
        }
        else
        {
            m_page = m_magic;
            n = 3;
            if (m_curTab)
                m_curTab->Deselect();
            m_curTab = m_tabs[n];
            m_curTab->Select();
            m_curTab->Pulse(1);
        }
        break;
    }
    UITab::Select(n);
    m_page->Refresh();
}

// Build the party column again after a reorder and show slot 0.
void UIStatusTab::Rebuild()
{
    std::vector<UICheckIcon*>::iterator memIt;
    int i;
    UICheckIcon* memberIcon;

    memIt = m_members.begin();
    while (memIt != m_members.end())
    {
        delete *memIt;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *memIt = 0;
#endif
        memIt++;
    }
    m_members.erase(m_members.begin(), m_members.end());

    for (i = 0; i < g_session.m_partySize; i++)
    {
        memberIcon = new UICheckIcon;
        std::string name(g_session.m_chars[g_session.m_party[i]].m_engName);
        // "ai2" and the like: the memberIcon is the one of the base name.
        if (name.find("2", 0) != -1)
            name.resize(name.size() - 1);
        memberIcon->Setup(g_uiLeft + 0x40, g_uiTop + 0x4a + i * 0x30,
                    "system\\PlayerIcon.act", "system\\PlayerIcon.spr",
                    g_session.m_party[i], 0, name.c_str(), -1);
        m_members.push_back(memberIcon);
    }

    m_curMember = m_members[0];
    m_curMember->Select();
    m_curIndex = 0;
    g_curChar = &g_session.m_chars[g_session.m_party[m_curIndex]];
    m_hoverMember = 0;
}

// Code 0xC builds the tab icons and the party column; the move menu
// reports 0 (up) or 1 (down) with the party slot in `a`.
void UIStatusTab::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    int actions[5] = { 2, 0, 1, 3, 4 };
    const char* captions[5] = { "Status", "Item", "Equip", "Magic", "Skill" };
    int i;
#if !defined(ARC_FAMILY_2001)
    UICheckIcon* memberIcon;
    UIZoomIcon* tabIcon;
#endif

    switch (code)
    {
    case 0xC:
        for (i = 0; i < 5; i++)
        {
#if defined(ARC_FAMILY_2001)
            // The 2001 family declares the icon pointers inside the loop,
            // as in UIDiaryTab::Notify.
            UIZoomIcon* tabIcon = new UIZoomIcon;
#else
            tabIcon = new UIZoomIcon;
#endif
            tabIcon->Setup(g_uiLeft + 0xbc + i * 0x4c, g_uiTop + 0x20,
                       "system\\tabIcon.act", "system\\tabIcon.spr",
                       actions[i], 0, captions[i], -1);
            m_tabs.push_back(tabIcon);
        }
        for (i = 0; i < g_session.m_partySize; i++)
        {
#if defined(ARC_FAMILY_2001)
            UICheckIcon* memberIcon = new UICheckIcon;
#else
            memberIcon = new UICheckIcon;
#endif
            std::string name(g_session.m_chars[g_session.m_party[i]].m_engName);
            if (name.find("2", 0) != -1)
                name.resize(name.size() - 1);
            memberIcon->Setup(g_uiLeft + 0x40, i * 0x30 + 0x4a + g_uiTop,
                        "system\\PlayerIcon.act", "system\\PlayerIcon.spr",
                        g_session.m_party[i], 0, name.c_str(), -1);
            m_members.push_back(memberIcon);
        }
        m_curMember = m_members[0];
        m_curMember->Select();
        m_curIndex = 0;
        g_curChar = &g_session.m_chars[g_session.m_party[m_curIndex]];
        m_hoverMember = 0;
        m_item->Notify(sender, code, 0, 0);
        m_equip->Notify(sender, code, 0, 0);
        m_status->Notify(sender, code, 0, 0);
        m_magic->Notify(sender, code, 0, 0);
        m_skill->Notify(sender, code, 0, 0);
        Select(0);
        m_page->Refresh();
        break;
    case 0:
        if (a > 0)
        {
            g_gameFrame->GetWorld()->RemoveParty();
            g_session.MoveMemberUp(a);
            g_gameFrame->GetWorld()->SpawnParty();
            Rebuild();
            Select(m_sel);
        }
        break;
    case 1:
        if (a < g_session.m_partySize - 1)
        {
            g_gameFrame->GetWorld()->RemoveParty();
            g_session.MoveMemberDown(a);
            g_gameFrame->GetWorld()->SpawnParty();
            Rebuild();
            Select(m_sel);
        }
        break;
    }
}

void UIStatusTab::Draw2d(CRC* rc)
{
    m_page->Draw2d(rc);
    DrawBitmap(rc, g_uiLeft + 9, g_uiTop + 0x25, "UserInterface\\ltab-01.bmp",
               1, 0xffffff);
}

void UIStatusTab::Draw3d(CRC* rc)
{
    int i;
    std::vector<UICheckIcon*>::iterator memberIt;
    std::vector<UIZoomIcon*>::iterator tabsIt;
    UIZoomIcon* tabIcon;
    UICheckIcon* memberIcon;

    UITab::Draw3d(rc);
    s_statusFrame++;

    memberIt = m_members.begin();
    while (memberIt != m_members.end())
    {
        memberIcon = *memberIt;
        memberIcon->Draw3d(rc);
        memberIt++;
    }

    // The Skill tabIcon is hidden for a magic user and the Magic tabIcon for a
    // skill user, except while that page is shown.
    tabsIt = m_tabs.begin();
    i = 0;
    while (tabsIt != m_tabs.end())
    {
        tabIcon = *tabsIt;
        if ((g_curChar->m_usesMagic == 1 && i != 4 && m_page != m_skill) ||
            (g_curChar->m_usesMagic != 1 && i != 3 && m_page != m_magic))
            tabIcon->Draw3d(rc);
        tabsIt++;
        i++;
    }
}

void UIStatusTab::OnLeftDown()
{
    int i;
    int j;
    int x;
    int y;

    x = g_mouse.GetX();
    y = g_mouse.GetY();

    // The party column.
    if (x > g_uiLeft + 0x16 && x < g_uiLeft + 0x77)
    {
        for (i = 0; i < m_members.size(); i++)
        {
            if (y > i * 0x30 + g_uiTop + 0x2b && y < i * 0x30 + g_uiTop + 0x54)
            {
                if (m_curMember)
                    m_curMember->Deselect();
                m_curMember = m_members[i];
                m_curIndex = i;
                m_curMember->Select();
                m_curMember->Pulse(1);
                g_curChar = &g_session.m_chars[g_session.m_party[m_curIndex]];
            }
        }
        Select(m_sel);
    }

    // The tab row.
    if (y > g_uiTop + 0xc && y < g_uiTop + 0x23)
    {
        for (j = 0; j < m_tabs.size(); j++)
        {
            if (x > j * 0x4c + g_uiLeft + 0x95 && x < j * 0x4c + g_uiLeft + 0xd8)
            {
                if ((g_curChar->m_usesMagic != 1 && j == 3) ||
                    (g_curChar->m_usesMagic == 1 && j == 4))
                    continue;
                if (m_curTab != m_tabs[j])
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                    PlayWave("\xb4\xd9\xc0\xcc\xbe\xee\xb8\xae\xb8\xde\xb4\xba\xb9\xd9\xb2\xdc\xb6\xa7\xb3\xaa\xbf\xc0\xb4\xc2\xbc\xd2\xb8\xae.wav");
#else
                    PlayWave("daiieerimenubakudenaohnncwri.wav");
#endif
                if (m_curTab)
                    m_curTab->Deselect();
                m_curTab = m_tabs[j];
                m_curTab->Select();
                m_curTab->Pulse(1);
                Select(j);
            }
        }
    }

    m_page->OnLeftDown();
}

// A right click on a party icon opens the move up / move down menu.
void UIStatusTab::OnRightDown()
{
    int i;
    int x;
    int y;
    int picked;

    x = g_mouse.GetX();
    y = g_mouse.GetY();

    if (x > g_uiLeft + 0x16 && x < g_uiLeft + 0x77)
    {
        picked = -1;
        for (i = 0; i < m_members.size(); i++)
        {
            if (y > i * 0x30 + g_uiTop + 0x2b && y < i * 0x30 + g_uiTop + 0x54)
            {
                if (m_curMember)
                    m_curMember->Deselect();
                m_curMember = m_members[i];
                m_curIndex = i;
                m_curMember->Select();
                g_curChar = &g_session.m_chars[g_session.m_party[m_curIndex]];
                picked = i;
            }
        }
        Select(m_sel);
        if (picked != -1)
        {
            g_desktop->m_menu.Clear();
#if defined(ARC_RELEASE_E3)
            // E3 2001 uses English literals.
            g_desktop->m_menu.AddItem("To upper", 0, picked, 0, 1);
            g_desktop->m_menu.AddItem("To lower", 1, picked, 0, 1);
#elif defined(ARC_FAMILY_2001)
            // The 2001 family does not translate.
            g_desktop->m_menu.AddItem("\xc0\xa7\xb7\xce \xbf\xc3\xb8\xae\xb1\xe2",
                                      0, picked, 0, 1);
            g_desktop->m_menu.AddItem("\xbe\xc6\xb7\xa1\xb7\xce \xb3\xbb\xb8\xae\xb1\xe2",
                                      1, picked, 0, 1);
#else
            g_desktop->m_menu.AddItem(Translate("\xc0\xa7\xb7\xce \xbf\xc3\xb8\xae\xb1\xe2"),
                                      0, picked, 0, 1);
            g_desktop->m_menu.AddItem(Translate("\xbe\xc6\xb7\xa1\xb7\xce \xb3\xbb\xb8\xae\xb1\xe2"),
                                      1, picked, 0, 1);
#endif
            g_desktop->m_menu.Open(x + 0xf, y + 10, this);
        }
    }

    m_page->OnRightDown();
}

void UIStatusTab::OnHover()
{
    int i;
    int j;
    int x;
    int y;

    x = g_mouse.GetX();
    y = g_mouse.GetY();

    if (x > g_uiLeft + 0xd && x < g_uiLeft + 0x77)
    {
        for (i = 0; i < m_members.size(); i++)
        {
            if (y > i * 0x30 + g_uiTop + 0x2b && y < i * 0x30 + g_uiTop + 0x54)
            {
                if (m_members[i] != m_hoverMember)
                {
                    m_hoverMember = m_members[i];
                    m_hoverMember->Pulse(0);
                }
            }
        }
    }

    if (y > g_uiTop + 0xc && y < g_uiTop + 0x23)
    {
        for (j = 0; j < m_tabs.size(); j++)
        {
            if (x > j * 0x4c + g_uiLeft + 0x95 && x < j * 0x4c + g_uiLeft + 0xd8)
            {
                if ((g_curChar->m_usesMagic != 1 && j == 3) ||
                    (g_curChar->m_usesMagic == 1 && j == 4))
                    continue;
                if (m_tabs[j] != m_hoverTab)
                {
                    m_hoverTab = m_tabs[j];
                    m_hoverTab->Pulse(0);
                }
            }
        }
    }

    m_page->OnHover();
}

void UIStatusTab::OnWheel()
{
    m_page->OnWheel();
}

// ---------------------------------------------------------------------
// UIDiaryTab

UIDiaryTab::UIDiaryTab()
{
    m_itemDiary = new UIItemDiaryPane;
    m_monster = new UIMonsterPane;
    m_scrap = new UIScrapPane;
    m_option = new UIOptionPane;
    m_page = m_itemDiary;
}

UIDiaryTab::~UIDiaryTab()
{
    std::vector<UICheckIcon*>::iterator memberIt;
    std::vector<UIZoomIcon*>::iterator tabsIt;

    memberIt = m_icons.begin();
    while (memberIt != m_icons.end())
    {
        delete *memberIt;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *memberIt = 0;
#endif
        memberIt++;
    }
    m_icons.erase(m_icons.begin(), m_icons.end());

    tabsIt = m_tabs.begin();
    while (tabsIt != m_tabs.end())
    {
        delete *tabsIt;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *tabsIt = 0;
#endif
        tabsIt++;
    }
    m_tabs.erase(m_tabs.begin(), m_tabs.end());

    delete m_itemDiary;
    delete m_monster;
    delete m_scrap;
    delete m_option;
#if !defined(ARC_FAMILY_2001)
    // The 2001 family does not store NULL after the deletes.
    m_itemDiary = 0;
    m_monster = 0;
    m_scrap = 0;
    m_option = 0;
#endif
}

// 0 to 2 are the three diary tabs, 5 the option page (the Options icon
// of the left column). Records (3) and Exit (4) keep the page.
void UIDiaryTab::Select(int n)
{
    UITab::Select(n);
    switch (n)
    {
    case 0:
        m_page = m_itemDiary;
        break;
    case 1:
        m_page = m_monster;
        break;
    case 2:
        m_page = m_scrap;
        break;
    case 5:
        m_page = m_option;
        break;
    }
    m_page->Refresh();
}

// Code 0xC builds the tab and column icons; 0x20 is the answer of the
// quit question and returns to the title screen.
void UIDiaryTab::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    const char* captions[3] = { "Item", "Monster", "Scrap" };
    const char* iconCaptions[3] = { "Records", "Options", "Exit" };
    int i;
#if !defined(ARC_FAMILY_2001)
    UICheckIcon* memberIcon;
    UIZoomIcon* tabIcon;
#endif

    switch (code)
    {
    case 0xC:
        for (i = 0; i < 3; i++)
        {
#if defined(ARC_FAMILY_2001)
            // The 2001 family declares the icon pointers inside the loop,
            // so their slots are shared with the spilled `this` and a temporary.
            UIZoomIcon* tabIcon = new UIZoomIcon;
#else
            tabIcon = new UIZoomIcon;
#endif
            tabIcon->Setup(i * 0x4c + g_uiLeft + 0xbc, g_uiTop + 0x20,
                           "system\\tabIcon.act", "system\\tabIcon.spr",
                           i + 5, 0, captions[i], -1);
            m_tabs.push_back(tabIcon);
        }
        for (i = 0; i < 3; i++)
        {
#if defined(ARC_FAMILY_2001)
            UICheckIcon* memberIcon = new UICheckIcon;
#else
            memberIcon = new UICheckIcon;
#endif
            memberIcon->Setup(g_uiLeft + 0x40, i * 0x30 + 0x4a + g_uiTop,
                              "system\\diaryIcon.act", "system\\diaryIcon.spr",
                              i, 0, iconCaptions[i], -1);
            m_icons.push_back(memberIcon);
        }
        m_curIcon = m_icons[0];
        m_curIcon->Select();
        m_hoverIcon = 0;
        m_itemDiary->Notify(sender, code, 0, 0);
        m_monster->Notify(sender, code, 0, 0);
        m_scrap->Notify(sender, code, 0, 0);
        m_option->Notify(sender, code, 0, 0);
        Select(0);
        m_page->Refresh();
        break;
    case 0x20:
        g_sceneManager.ChangeScene("title");
        break;
    }
}

void UIDiaryTab::Draw2d(CRC* rc)
{
    m_page->Draw2d(rc);
    DrawBitmap(rc, g_uiLeft + 9, g_uiTop + 0x25, "UserInterface\\ltab-02.bmp",
               1, 0xffffff);
    UITab::Draw2d(rc);
}

// The tab row is hidden while the option page is shown.
void UIDiaryTab::Draw3d(CRC* rc)
{
    std::vector<UICheckIcon*>::iterator memberIt;
    std::vector<UIZoomIcon*>::iterator tabsIt;
    UIZoomIcon* tabIcon;
    UICheckIcon* memberIcon;

    UITab::Draw3d(rc);
    s_diaryFrame++;

    memberIt = m_icons.begin();
    while (memberIt != m_icons.end())
    {
        memberIcon = *memberIt;
        memberIcon->Draw3d(rc);
        memberIt++;
    }

    if (m_sel == 5)
        return;

    tabsIt = m_tabs.begin();
    while (tabsIt != m_tabs.end())
    {
        tabIcon = *tabsIt;
        tabIcon->Draw3d(rc);
        tabsIt++;
    }
}

// The left column: Records shows the item diary, Options the option
// page, Exit asks whether to quit to the title screen.
void UIDiaryTab::OnLeftDown()
{
    int i;
    int j;
    int x;
    int y;

    x = g_mouse.GetX();
    y = g_mouse.GetY();

    if (x > g_uiLeft + 0x16 && x < g_uiLeft + 0x77)
    {
        for (i = 0; i < m_icons.size(); i++)
        {
            if (y > i * 0x30 + g_uiTop + 0x2b && y < i * 0x30 + g_uiTop + 0x54)
            {
                if (i == 1)
                    Select(5);
                else if (i == 0)
                    Select(0);
                else
                {
#if defined(ARC_RELEASE_E3)
                    // E3 2001 uses an English literal.
                    g_desktop->m_message.SetText("Are you really quit ?", this, 0x20, 0, 0);
#elif defined(ARC_FAMILY_2001)
                    // The 2001 family does not translate.
                    g_desktop->m_message.SetText(
                        "\xc1\xa4\xb8\xbb \xb1\xd7\xb8\xb8 \xc7\xcf\xbd\xc3\xb0\xda\xbd\xc0\xb4\xcf\xb1\xee?",
                        this, 0x20, 0, 0);
#else
                    g_desktop->m_message.SetText(
                        Translate("\xc1\xa4\xb8\xbb \xb1\xd7\xb8\xb8 \xc7\xcf\xbd\xc3\xb0\xda\xbd\xc0\xb4\xcf\xb1\xee?"),
                        this, 0x20, 0, 0);
#endif
                    g_desktop->m_message.Show(this, 1, 0xe6, 0x96);
                }
                if (i != 2)
                {
                    if (m_curIcon)
                        m_curIcon->Deselect();
                    m_curIcon = m_icons[i];
                    m_curIcon->Select();
                    m_curIcon->Pulse(1);
                }
                m_page->Refresh();
            }
        }
    }

    if (m_sel != 5 && y > g_uiTop + 0xc && y < g_uiTop + 0x23)
    {
        for (j = 0; j < m_tabs.size(); j++)
        {
            if (x > j * 0x4c + g_uiLeft + 0x95 && x < j * 0x4c + g_uiLeft + 0xd8)
            {
                if (m_curTab)
                    m_curTab->Deselect();
                m_curTab = m_tabs[j];
                m_curTab->Select();
                m_curTab->Pulse(1);
                Select(j);
                m_page->Refresh();
            }
        }
    }

    m_page->OnLeftDown();
}

void UIDiaryTab::OnRightDown()
{
}

void UIDiaryTab::OnHover()
{
    int i;
    int x;
    int y;

    UITab::OnHover();
    x = g_mouse.GetX();
    y = g_mouse.GetY();

    if (x > g_uiLeft + 0xd && x < g_uiLeft + 0x77)
    {
        for (i = 0; i < m_icons.size(); i++)
        {
            if (y > i * 0x30 + g_uiTop + 0x2b && y < i * 0x30 + g_uiTop + 0x54)
            {
                if (m_icons[i] != m_hoverIcon)
                {
                    m_hoverIcon = m_icons[i];
                    m_hoverIcon->Pulse(0);
                }
            }
        }
    }
}

void UIDiaryTab::OnWheel()
{
    m_page->OnWheel();
}

// ---------------------------------------------------------------------
// UITacticsTab: one page, no tab icons.

UITacticsTab::UITacticsTab()
{
    Select(0);
}

void UITacticsTab::Select(int n)
{
    m_page = &m_pane;
}

// Code 0xC goes to the children and to the page.
void UITacticsTab::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    switch (code)
    {
    case 0xC:
        {
            UIObject* child;
            std::list<UIObject*>::iterator itr = m_children.begin();
            while (itr != m_children.end())
            {
                child = *itr;
                child->Notify(sender, code, a, b);
                itr++;
            }
            m_page->Notify(sender, code, a, b);
        }
        break;
    }
}

void UITacticsTab::Draw2d(CRC* rc)
{
    m_page->Draw2d(rc);
    DrawBitmap(rc, g_uiLeft + 9, g_uiTop + 0x25, "UserInterface\\ltab-03.bmp",
               1, 0xffffff);
}

void UITacticsTab::Draw3d(CRC* rc)
{
    m_page->Draw3d(rc);
}

void UITacticsTab::OnLeftDown()
{
    m_page->OnLeftDown();
}

void UITacticsTab::OnRightDown()
{
    m_page->OnRightDown();
}

void UITacticsTab::OnHover()
{
    m_page->OnHover();
}

void UITacticsTab::OnWheel()
{
    m_page->OnWheel();
}

// ---------------------------------------------------------------------
// UIOptionPane

// The first pane counts the skins (bmp/skin/*.bmp) and keeps their
// names in g_skinNames ("skin\name.bmp"); later panes reuse the count.
// Then the texts are filled in once.

namespace {
bool s_optNoahTab = false;
noah::settings::PanelState s_diaryOptState;

constexpr int kOptPanelX = 0xAA;
constexpr int kOptPanelY = 0x3A;
constexpr int kOptPanelW = 430;
constexpr int kOptPanelH = 240;

// Placed in the empty parchment gap between Background and Framerate on the
// Game page, and cleanly below the 9 option rows on the Display / Audio page.
constexpr int kBtnGameX  = 0x1C7;
constexpr int kBtnGameY  = 0xC4;
constexpr int kBtnGameW  = 148;
constexpr int kBtnNoahX  = 0xAE;
constexpr int kBtnNoahY  = 0x148;
constexpr int kBtnNoahW  = 160;
constexpr int kBtnH      = 24;

int currentSubBtnX() {
    return g_uiLeft + (s_optNoahTab ? kBtnNoahX : kBtnGameX);
}
int currentSubBtnY() {
    return g_uiTop + (s_optNoahTab ? kBtnNoahY : kBtnGameY);
}
int currentSubBtnW() {
    return s_optNoahTab ? kBtnNoahW : kBtnGameW;
}

void drawOptionSubTabs(CRC* rc) {
    int x = currentSubBtnX();
    int y = currentSubBtnY();
    int w = currentSubBtnW();
    int mx = g_mouse.GetX();
    int my = g_mouse.GetY();
    bool hover = (mx >= x && mx <= x + w && my >= y && my <= y + kBtnH);

    RECT r{x, y, x + w, y + kBtnH};
    rc->FillRect(&r, hover ? 0x50956D36u : 0x30956D36u, hover ? 0x407A5626u : 0x207A5626u);

    const char* lbl = s_optNoahTab
        ? noah::strings::get("opt.tab_game", "Game Options")
        : noah::strings::get("opt.tab_display", "Display Options");
    int tr = hover ? 0x4A : 0x7A;
    int tg = hover ? 0x22 : 0x52;
    int tb = hover ? 0x0A : 0x22;
    rc->DrawString(x + 12, y + 4, lbl, 0, tr, tg, tb);
}

bool handleOptionSubTabClick() {
    int mx = g_mouse.GetX();
    int my = g_mouse.GetY();
    int x = currentSubBtnX();
    int y = currentSubBtnY();
    int w = currentSubBtnW();
    if (mx >= x && mx <= x + w && my >= y && my <= y + kBtnH) {
        s_optNoahTab = !s_optNoahTab;
        return true;
    }
    return false;
}
} // namespace

UIOptionPane::UIOptionPane()
{
    char path[260];
    HANDLE hFind;
    int count;
    WIN32_FIND_DATA wfd;

    m_unused14 = 0;
    count = 0;
    if (s_skinCount < 0)
    {
        hFind = FindFirstFile("data\\bmp\\skin\\*.bmp", &wfd);
        if (hFind != INVALID_HANDLE_VALUE)
        {
            do
            {
                count++;
            } while (FindNextFile(hFind, &wfd));
            FindClose(hFind);
        }
        s_skinCount = count;
        if (count > 0)
        {
            g_skinNames = new char*[count];
            hFind = FindFirstFile("data\\bmp\\skin\\*.bmp", &wfd);
            if (hFind != INVALID_HANDLE_VALUE)
            {
                count = 0;
                do
                {
                    sprintf(path, "skin\\%s", wfd.cFileName);
                    g_skinNames[count] = new char[strlen(path) + 1];
                    strcpy(g_skinNames[count++], path);
                } while (FindNextFile(hFind, &wfd));
                FindClose(hFind);
            }
        }
    }

#if !defined(ARC_FAMILY_2001)
    // The 2001 family keeps no texts in the pane: its constructor
    // ends after the skin scan and Draw2d builds the labels on the stack.
    strcpy(m_labels[0], Translate("\xba\xbc        \xb7\xfd"));
#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA)
    // RotP writes all seven labels. [1] is font; [2] is background.
    // The DVD path leaves [2] unwritten and puts background at [1].
    // China does the same: [1] is the font string, [2] is background.
    strcpy(m_labels[1], Translate("\xb1\xdb   \xbe\xbe   \xc3\xbc"));
    strcpy(m_labels[2], Translate("\xb9\xe8        \xb0\xe6"));
#else
    strcpy(m_labels[1], Translate("\xb9\xe8        \xb0\xe6"));
#endif
    strcpy(m_labels[3], Translate("\xc0\xfc \xc5\xf5 \xb0\xe1 \xb0\xfa"));
    strcpy(m_labels[4], Translate("\xba\xfc \xb8\xa5 \xbd\xc3 \xc0\xdb"));
    strcpy(m_labels[5], Translate("\xc7\xc1\xb7\xb9\xc0\xd3 \xbc\xb3\xc1\xa4"));
    strcpy(m_labels[6], Translate("\xc5\xb0   \xbc\xb3   \xc1\xa4"));
    strcpy(m_keyNames[0], Translate("\xc8\xb8  \xc0\xfc"));
    strcpy(m_keyNames[1], Translate("\xc8\xae  \xb4\xeb"));
    strcpy(m_keyNames[2], Translate("\xc7\xe0  \xb5\xbf"));
    strcpy(m_keyNames[3], Translate("\xc1\xa1  \xc7\xc1"));
    strcpy(m_hotkeys[0], Translate("\xb0\xd4\xc0\xd3\xb8\xf0\xb5\xe5"));
    strcpy(m_hotkeys[1], "F1");
    strcpy(m_hotkeys[2], Translate("\xb5\xb5\xb0\xa8\xb8\xf0\xb5\xe5"));
    strcpy(m_hotkeys[3], "F2");
    strcpy(m_hotkeys[4], Translate("\xc3\xdf\xc0\xfb\xb4\xeb\xbb\xf3\xba\xaf\xb0\xe6"));
    strcpy(m_hotkeys[5], "F3 F4");
    strcpy(m_hotkeys[6], Translate("\xc1\xd6\xba\xaf\xc1\xf6\xb5\xb5\xba\xb8\xb1\xe2"));
    strcpy(m_hotkeys[7], "F5");
    strcpy(m_frames[0], Translate("\xc0\xda\xb5\xbf"));
    strcpy(m_frames[1], "60");
    strcpy(m_frames[2], "30");
    strcpy(m_frames[3], "20");
    strcpy(m_frames[4], "15");
#endif
}

// Code 0xF reads the widgets back into the session.
void UIOptionPane::Refresh()
{
    Notify(this, 0xf, 0, 0);
#if !defined(ARC_FAMILY_2001)
    if (m_sfxVolume)
        m_sfxVolume->SetPos(noah::settings::current().sfxVolume);
    if (m_volume)
        m_volume->SetPos(noah::settings::current().musicVolume);
    if (m_sfxGroup)
        m_sfxGroup->Select(noah::settings::current().soundEnabled ? 0 : 1);
    if (m_musicGroup)
        m_musicGroup->Select(noah::settings::current().musicEnabled ? 0 : 1);
#endif
}

// The labels, the keys of the chosen control scheme and the hot keys.
void UIOptionPane::Draw2d(CRC* rc)
{
    int i;
    char keys[4][20];

    DrawBitmap(rc, g_uiLeft + 0x9a, g_uiTop + 4, "UserInterface\\tab1-5.bmp",
               1, 0xffffff);
    DrawBitmap(rc, g_uiLeft + 0x9a, g_uiTop + 0x26, "UserInterface\\option_desk.bmp",
               1, 0xffffff);
    if (s_optNoahTab)
    {
        noah::settings::drawPanel2d(rc, s_diaryOptState,
                                    g_uiLeft + kOptPanelX, g_uiTop + kOptPanelY,
                                    kOptPanelW, kOptPanelH, false,
                                    noah::settings::PanelTheme::DiaryParchment);
        drawOptionSubTabs(rc);
        return;
    }
#if defined(ARC_FAMILY_2001)
    // The 2001 family copies the texts
    // onto the stack on every draw, eight
    // labels: music, sound effects, font, background, battle result,
    // quick start, frames, keys.
#if defined(ARC_RELEASE_E3)
    // E3 2001, the English demo, uses English texts.
    char labels[8][20] = {
        "Music", "Sound", "Font", "Skin",
        "Battle Result", "Quick Start", "Framerate", "Key Setting" };
    char keyNames[4][20] = { "Rotate", "Scale", "Action", "Jump" };
    char hotkeys[8][20] = {
        "Game Mode", "F1", "Book Mode", "F2",
        "Navi. Point", "F3 F4", "View Map", "F5" };
#else
    char labels[8][20] = {
        "\xc0\xbd        \xbe\xc7", "\xc8\xbf   \xb0\xfa   \xc0\xbd",
        "\xb1\xdb   \xbe\xbe   \xc3\xbc", "\xb9\xe8        \xb0\xe6",
        "\xc0\xfc \xc5\xf5 \xb0\xe1 \xb0\xfa", "\xba\xfc \xb8\xa5 \xbd\xc3 \xc0\xdb",
        "\xc7\xc1\xb7\xb9\xc0\xd3 \xbc\xb3\xc1\xa4", "\xc5\xb0   \xbc\xb3   \xc1\xa4" };
    char keyNames[4][20] = {
        "\xc8\xb8  \xc0\xfc", "\xc8\xae  \xb4\xeb", "\xc7\xe0  \xb5\xbf", "\xc1\xa1  \xc7\xc1" };
    char hotkeys[8][20] = {
        "\xb0\xd4\xc0\xd3\xb8\xf0\xb5\xe5", "F1",
        "\xb5\xb5\xb0\xa8\xb8\xf0\xb5\xe5", "F2",
        "\xc3\xdf\xc0\xfb\xb4\xeb\xbb\xf3\xba\xaf\xb0\xe6", "F3 F4",
        "\xc1\xd6\xba\xaf\xc1\xf6\xb5\xb5\xba\xb8\xb1\xe2", "F5" };
#endif
#endif

    switch (g_session.m_keyScheme)
    {
    case 1:
        {
            char scheme[4][20] = { "Q    W", "A    Z", "Alt", "Ctrl" };
            memcpy(keys, scheme, sizeof(keys));
        }
        break;
    case 2:
        {
            char scheme[4][20] = { "Q    W", "A    S", "X", "Z" };
            memcpy(keys, scheme, sizeof(keys));
        }
        break;
    case 3:
        {
            char scheme[4][20] = { "Auto", "Auto", "Alt", "Ctrl" };
            memcpy(keys, scheme, sizeof(keys));
        }
        break;
    case 4:
        {
            char scheme[4][20] = { "Delete  PageDown", "Home  End", "Enter", "Ctrl" };
            memcpy(keys, scheme, sizeof(keys));
        }
        break;
    case 5:
        {
            char scheme[4][20] = { "Insert  Home", "End  Delete", "Alt", "Ctrl" };
            memcpy(keys, scheme, sizeof(keys));
        }
        break;
    case 6:
        {
            char scheme[4][20] = { "Insert  PageUp", "Home  End", "PageDown", "Delete" };
            memcpy(keys, scheme, sizeof(keys));
        }
        break;
    }

#if defined(ARC_FAMILY_2001)
    // Labels 4 and 5 are skipped; the rows start at Y+0x46.
    for (i = 0; i < 8; i++)
    {
        if (i == 4 || i == 5)
            continue;
        rc->DrawString(g_uiLeft + 0xa0, i * 0x1e + g_uiTop + 0x46, labels[i], 0,
                       0x95, 0x6d, 0x36);
    }
    for (i = 0; i < 4; i++)
    {
        rc->DrawString(g_uiLeft + 200, i * 0x19 + g_uiTop + 0x140, keyNames[i], 0,
                       0x95, 0x6d, 0x36);
        rc->DrawString(g_uiLeft + 300, i * 0x19 + g_uiTop + 0x140, keys[i], 0,
                       0x95, 0x6d, 0x36);
    }
    for (i = 0; i < 4; i++)
    {
        rc->DrawString(g_uiLeft + 0x1c7, i * 0x14 + g_uiTop + 0x14c, hotkeys[i * 2], 0,
                       0x95, 0x6d, 0x36);
        rc->DrawString(g_uiLeft + 0x235, i * 0x14 + g_uiTop + 0x14c, hotkeys[i * 2 + 1], 0,
                       0x95, 0x6d, 0x36);
    }
#else
    rc->DrawString(g_uiLeft + 0xa0, g_uiTop + 0x46,
                   noah::strings::get("opt.sfx_volume", "SFX Volume"), 0,
                   0x95, 0x6d, 0x36);
    rc->DrawString(g_uiLeft + 0xa0, g_uiTop + 0xbe,
                   noah::strings::get("opt.sfx", "Sound Effects"), 0,
                   0x95, 0x6d, 0x36);
    rc->DrawString(g_uiLeft + 0xa0, g_uiTop + 0xd8,
                   noah::strings::get("opt.music", "Music"), 0,
                   0x95, 0x6d, 0x36);
    for (i = 0; i < 7; i++)
    {
#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA)
        // China does the same (no i == 2 test).
        // RotP skips only labels 3 and 4.
        if (i == 3 || i == 4)
            continue;
#else
        if (i == 2 || i == 3 || i == 4)
            continue;
#endif
        rc->DrawString(g_uiLeft + 0xa0, i * 0x1e + g_uiTop + 100, m_labels[i], 0,
                       0x95, 0x6d, 0x36);
    }
    for (i = 0; i < 4; i++)
    {
        rc->DrawString(g_uiLeft + 200, i * 0x19 + g_uiTop + 0x140, m_keyNames[i], 0,
                       0x95, 0x6d, 0x36);
        rc->DrawString(g_uiLeft + 300, i * 0x19 + g_uiTop + 0x140, keys[i], 0,
                       0x95, 0x6d, 0x36);
    }
    for (i = 0; i < 4; i++)
    {
        rc->DrawString(g_uiLeft + 0x1c7, i * 0x14 + g_uiTop + 0x14c, m_hotkeys[i * 2], 0,
                       0x95, 0x6d, 0x36);
        rc->DrawString(g_uiLeft + 0x235, i * 0x14 + g_uiTop + 0x14c, m_hotkeys[i * 2 + 1], 0,
                       0x95, 0x6d, 0x36);
    }

#endif

    std::list<UIObject*>::iterator iter = m_children.begin();
    while (iter != m_children.end())
    {
        UIObject* child = *iter;
        child->Draw2d(rc);
        iter++;
    }
    drawOptionSubTabs(rc);
}

void UIOptionPane::Draw3d(CRC* rc)
{
    if (s_optNoahTab)
    {
        noah::settings::drawPanel3d(rc, s_diaryOptState,
                                    g_uiLeft + kOptPanelX, g_uiTop + kOptPanelY,
                                    kOptPanelW, kOptPanelH, false,
                                    noah::settings::PanelTheme::DiaryParchment);
        return;
    }
    std::list<UIObject*>::iterator iter = m_children.begin();
    while (iter != m_children.end())
    {
        UIObject* child = *iter;
        child->Draw3d(rc);
        iter++;
    }
}

void UIOptionPane::OnLeftDown()
{
    if (handleOptionSubTabClick()) {
        if (!s_optNoahTab) Refresh();
        return;
    }
    // Clicks on the Display/Audio panel are already handled once per frame in OnHover().
    if (s_optNoahTab) return;
    std::list<UIObject*>::iterator iter = m_children.begin();
    while (iter != m_children.end())
    {
        UIObject* child = *iter;
        child->OnLeftDown();
        iter++;
    }
}

// The mouse position is read but not used.
void UIOptionPane::OnRightDown()
{
    // Right-clicks on the Display/Audio panel are already handled once per frame in OnHover().
    if (s_optNoahTab) return;
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();
    std::list<UIObject*>::iterator iter = m_children.begin();
    while (iter != m_children.end())
    {
        UIObject* child = *iter;
        child->OnRightDown();
        iter++;
    }
}

void UIOptionPane::OnHover()
{
    if (s_optNoahTab)
    {
        noah::settings::updatePanel(s_diaryOptState,
                                    g_uiLeft + kOptPanelX, g_uiTop + kOptPanelY,
                                    kOptPanelW, kOptPanelH, false, false);
        return;
    }
    std::list<UIObject*>::iterator iter = m_children.begin();
    while (iter != m_children.end())
    {
        UIObject* child = *iter;
        child->OnHover();
        iter++;
    }
}

void UIOptionPane::OnWheel()
{
    std::list<UIObject*>::iterator iter = m_children.begin();
    while (iter != m_children.end())
    {
        UIObject* child = *iter;
        child->OnWheel();
        iter++;
    }
}

// Code 0xC builds the widgets and loads the session options into them;
// 2 is a move of the volume bar, 0xF stores the other widgets back.
#if defined(ARC_FAMILY_2001)
// The 2001 family has two volume bars, the CD music
// (mixer line 0x1005, g_session.m_cdVolume) above the wave
// volume, then font and skin spins as in RotP. The frame texts are a local
// pointer table.
void UIOptionPane::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    int i;
#if defined(ARC_RELEASE_E3)
    // E3 2001 uses "Auto" in English.
    char* frames[5] = { "Auto", "60", "30", "20", "15" };
#else
    char* frames[5] = { "\xc0\xda\xb5\xbf", "60", "30", "20", "15" };
#endif

    switch (code)
    {
    case 0xC:
        {
            CMixer mixer(0x1005);
            m_cdVolume = new UIScrollBar;
            m_cdVolume->Setup(g_uiLeft + 300, g_uiTop + 0x46, 0x118, 1, 1);
            AddChild(m_cdVolume);
            m_cdVolume->SetRange(mixer.GetMaximum());
        }
        {
            CMixer mixer(0x1008);
            m_volume = new UIScrollBar;
            m_volume->Setup(g_uiLeft + 300, g_uiTop + 100, 0x118, 1, 1);
            AddChild(m_volume);
            m_volume->SetRange(mixer.GetMaximum());
        }
        m_font = new UISpin;
        m_font->Setup(g_uiLeft + 0x11f, g_uiTop + 0x82, 100, 0x21);
        AddChild(m_font);
        m_skin = new UISpin;
        m_skin->Setup(g_uiLeft + 0x11f, g_uiTop + 0xa0, 100, s_skinCount + 0x17);
        AddChild(m_skin);
        m_sfxGroup = new UIGroupBox;
        m_sfxGroup->Setup(g_uiLeft + 276, g_uiTop + 0xbc, 150, 0x14);
        AddChild(m_sfxGroup);
        {
            UIRadioBtn* rOn = new UIRadioBtn;
            rOn->Setup(g_uiLeft + 0x118, g_uiTop + 0xbe,
                       const_cast<char*>(noah::strings::get("val.on", "On")), 0, 0);
            m_sfxGroup->AddChild(rOn);
            UIRadioBtn* rOff = new UIRadioBtn;
            rOff->Setup(g_uiLeft + 0x168, g_uiTop + 0xbe,
                        const_cast<char*>(noah::strings::get("val.off", "Off")), 1, 0);
            m_sfxGroup->AddChild(rOff);
        }
        m_musicGroup = new UIGroupBox;
        m_musicGroup->Setup(g_uiLeft + 276, g_uiTop + 0xd6, 150, 0x14);
        AddChild(m_musicGroup);
        {
            UIRadioBtn* rOn = new UIRadioBtn;
            rOn->Setup(g_uiLeft + 0x118, g_uiTop + 0xd8,
                       const_cast<char*>(noah::strings::get("val.on", "On")), 0, 0);
            m_musicGroup->AddChild(rOn);
            UIRadioBtn* rOff = new UIRadioBtn;
            rOff->Setup(g_uiLeft + 0x168, g_uiTop + 0xd8,
                        const_cast<char*>(noah::strings::get("val.off", "Off")), 1, 0);
            m_musicGroup->AddChild(rOff);
        }
        m_frameGroup = new UIGroupBox;
        m_frameGroup->Setup(g_uiLeft + 300, g_uiTop + 0xfa, 0x122, 0x14);
        AddChild(m_frameGroup);
        for (i = 0; i < 5; i++)
        {
            UIRadioBtn* radio = new UIRadioBtn;
            radio->Setup(g_uiLeft + 0x118 + i * 0x3c, g_uiTop + 0xfc,
                         frames[i], i, 0);
            m_frameGroup->AddChild(radio);
        }
        m_keys = new UISpin;
        m_keys->Setup(g_uiLeft + 0x11f, g_uiTop + 0x118, 100, 6);
        AddChild(m_keys);
        m_cdVolume->SetPos(g_session.m_cdVolume);
        m_volume->SetPos(g_session.m_volume);
        m_sfxGroup->Select(noah::settings::current().soundEnabled ? 0 : 1);
        m_musicGroup->Select(noah::settings::current().musicEnabled ? 0 : 1);
        m_font->Set(g_session.m_font);
        m_skin->Set(g_session.m_skin);
        m_frameGroup->Select(g_session.m_frameSkip);
        m_keys->Set(g_session.m_keyScheme);
        break;
    case 0xE:
        break;
    case 2:
        if (m_cdVolume == sender)
        {
            g_session.m_cdVolume = a;
            CMixer mixer(0x1005);
            mixer.SetValue(a, mixer.GetMaximum() - 1);
        }
        if (m_volume == sender)
        {
            g_session.m_volume = a;
            CMixer mixer(0x1008);
            mixer.SetValue(a, mixer.GetMaximum() - 1);
        }
        break;
    case 0xF:
        if (m_sfxGroup && m_sfxGroup == sender)
        {
            noah::settings::current().soundEnabled = (m_sfxGroup->Get() == 0);
            noah::settings::applyLive();
            noah::settings::save();
        }
        if (m_musicGroup && m_musicGroup == sender)
        {
            noah::settings::current().musicEnabled = (m_musicGroup->Get() == 0);
            noah::settings::applyLive();
            noah::settings::save();
        }
        if (m_skin == sender)
            g_session.m_skin = m_skin->Get();
        if (m_font == sender)
        {
            char path[40];
            g_session.m_font = m_font->Get();
#if defined(ARC_RELEASE_E3)
            // E3 2001 always uses font 1, whatever the spin says.
            sprintf(path, "%sfont\\arcfont1.dat", g_basePath);
#else
            sprintf(path, "%sfont\\arcfont%d.dat", g_basePath, g_session.m_font);
#endif
            LoadDoubleByteFont(path);
        }
        if (m_frameGroup == sender)
        {
            g_session.m_frameSkip = m_frameGroup->Get();
            SetFrameSkip(g_session.m_frameSkip);
        }
        if (m_keys == sender)
        {
            g_session.m_keyScheme = m_keys->Get();
            g_session.SetDefaultKeys();
        }
        break;
    default:
        UIObject::Notify(sender, code, a, b);
        break;
    }
}
#else
void UIOptionPane::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    int i;

    switch (code)
    {
    case 0xC:
        {
            // UIScrollBar::SetRange subtracts (m_len / m_step + 1), so passing
            // 100 + 0x118 + 1 gives an exact 0..100 slider with visible knots
            // and draggable red gem knob.
            m_sfxVolume = new UIScrollBar;
            m_sfxVolume->Setup(g_uiLeft + 300, g_uiTop + 0x46, 0x118, 1, 1);
            AddChild(m_sfxVolume);
            m_sfxVolume->SetRange(100 + 0x118 / 0x14 + 1);

            m_volume = new UIScrollBar;
            m_volume->Setup(g_uiLeft + 300, g_uiTop + 100, 0x118, 1, 1);
            AddChild(m_volume);
            m_volume->SetRange(100 + 0x118 / 0x14 + 1);
        }
#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA)
        // Font spin at the Y of the new font-face label; skin moves down to
        // the background label at Y+0xa0. Max 0x21 is a literal in RotP;
        // skin max is s_skinCount + 0x17.
        m_font = new UISpin;
#if defined(ARC_RELEASE_CHINA)
        // China uses max 1.
        m_font->Setup(g_uiLeft + 0x11f, g_uiTop + 0x82, 100, 1);
#else
        m_font->Setup(g_uiLeft + 0x11f, g_uiTop + 0x82, 100, 0x21);
#endif
        AddChild(m_font);
        m_skin = new UISpin;
        m_skin->Setup(g_uiLeft + 0x11f, g_uiTop + 0xa0, 100, s_skinCount + 0x17);
        AddChild(m_skin);
#else
        m_skin = new UISpin;
        m_skin->Setup(g_uiLeft + 0x11f, g_uiTop + 0x82, 100, s_skinCount + 0xb);
        AddChild(m_skin);
#endif
        m_sfxGroup = new UIGroupBox;
        m_sfxGroup->Setup(g_uiLeft + 276, g_uiTop + 0xbc, 150, 0x14);
        AddChild(m_sfxGroup);
        {
            UIRadioBtn* rOn = new UIRadioBtn;
            rOn->Setup(g_uiLeft + 0x118, g_uiTop + 0xbe,
                       const_cast<char*>(noah::strings::get("val.on", "On")), 0, 0);
            m_sfxGroup->AddChild(rOn);
            UIRadioBtn* rOff = new UIRadioBtn;
            rOff->Setup(g_uiLeft + 0x168, g_uiTop + 0xbe,
                        const_cast<char*>(noah::strings::get("val.off", "Off")), 1, 0);
            m_sfxGroup->AddChild(rOff);
        }
        m_musicGroup = new UIGroupBox;
        m_musicGroup->Setup(g_uiLeft + 276, g_uiTop + 0xd6, 150, 0x14);
        AddChild(m_musicGroup);
        {
            UIRadioBtn* rOn = new UIRadioBtn;
            rOn->Setup(g_uiLeft + 0x118, g_uiTop + 0xd8,
                       const_cast<char*>(noah::strings::get("val.on", "On")), 0, 0);
            m_musicGroup->AddChild(rOn);
            UIRadioBtn* rOff = new UIRadioBtn;
            rOff->Setup(g_uiLeft + 0x168, g_uiTop + 0xd8,
                        const_cast<char*>(noah::strings::get("val.off", "Off")), 1, 0);
            m_musicGroup->AddChild(rOff);
        }
        m_frameGroup = new UIGroupBox;
        m_frameGroup->Setup(g_uiLeft + 300, g_uiTop + 0xfa, 0x122, 0x14);
        AddChild(m_frameGroup);
        for (i = 0; i < 5; i++)
        {
            UIRadioBtn* radio = new UIRadioBtn;
            radio->Setup(g_uiLeft + 0x118 + i * 0x3c, g_uiTop + 0xfc,
                         m_frames[i], i, 0);
            m_frameGroup->AddChild(radio);
        }
        m_keys = new UISpin;
        m_keys->Setup(g_uiLeft + 0x11f, g_uiTop + 0x118, 100, 6);
        AddChild(m_keys);
        m_sfxVolume->SetPos(noah::settings::current().sfxVolume);
        m_volume->SetPos(noah::settings::current().musicVolume);
        m_sfxGroup->Select(noah::settings::current().soundEnabled ? 0 : 1);
        m_musicGroup->Select(noah::settings::current().musicEnabled ? 0 : 1);
#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA)
        m_font->Set(g_session.m_font);
#endif
        m_skin->Set(g_session.m_skin);
        m_frameGroup->Select(g_session.m_frameSkip);
        m_keys->Set(g_session.m_keyScheme);
        break;
    case 0xE:
        break;
    case 2:
        if (m_sfxVolume == sender)
        {
            int v = std::clamp<int>(static_cast<int>(a), 0, 100);
            noah::settings::current().sfxVolume = v;
            noah::settings::applyLive();
            noah::settings::save();
        }
        if (m_volume == sender)
        {
            int v = std::clamp<int>(static_cast<int>(a), 0, 100);
            g_session.m_volume = v;
            noah::settings::current().musicVolume = v;
            noah::settings::applyLive();
            noah::settings::save();
        }
        break;
    case 0xF:
        if (m_sfxGroup && m_sfxGroup == sender)
        {
            noah::settings::current().soundEnabled = (m_sfxGroup->Get() == 0);
            noah::settings::applyLive();
            noah::settings::save();
        }
        if (m_musicGroup && m_musicGroup == sender)
        {
            noah::settings::current().musicEnabled = (m_musicGroup->Get() == 0);
            noah::settings::applyLive();
            noah::settings::save();
        }
        if (m_skin == sender)
            g_session.m_skin = m_skin->Get();
#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA)
        // Skin is stored first, then font. The
        // reload uses the same sprintf as LoadGame and LoadDoubleByteFont
        // (path in ecx).
        if (m_font == sender)
        {
            char path[40];
            g_session.m_font = m_font->Get();
#if defined(ARC_RELEASE_CHINA)
            // China uses its own format string.
            sprintf(path, "%sfont\\arcchinaSM%d.dat", g_basePath, g_session.m_font);
#else
            sprintf(path, "%sfont\\arcfont%d.dat", g_basePath, g_session.m_font);
#endif
            LoadDoubleByteFont(path);
        }
#endif
        if (m_frameGroup == sender)
        {
            g_session.m_frameSkip = m_frameGroup->Get();
            SetFrameSkip(g_session.m_frameSkip);
        }
        if (m_keys == sender)
        {
            g_session.m_keyScheme = m_keys->Get();
            g_session.SetDefaultKeys();
        }
        break;
    default:
        UIObject::Notify(sender, code, a, b);
        break;
    }
}
#endif
