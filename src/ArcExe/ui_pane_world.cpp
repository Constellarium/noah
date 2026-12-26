#include "platform/bindings.h"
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
#include "platform/arctools_live.h"
#include "UIPanes.h"

#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
// Declared in GameData.h. Named here so this file does not include
// that header (it pulls Magic/Skill/Monster/MenuTable).
void __fastcall LoadDoubleByteFont(const char* name);
#endif

// Set once the option page has looked for skin bitmaps.
static bool s_skinsScanned = false;             // 0067A1F8

// Frame counters of the two tabs' 3D passes; counted, never read.
static int s_statusFrame = 0;                   // 00E2D1B4
static int s_diaryFrame = 0;                    // 00E2D1B8

std::vector<std::string> g_skinNames;           // 00E2D1BC

const std::string* GetSkinName(int index)
{
    if (index < 0 || index >= static_cast<int>(g_skinNames.size()))
        return nullptr;
    return &g_skinNames[index];
}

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

namespace {
const char* optionStripBitmap();
void drawOptionTabs(CRC* rc);
}

void UIDiaryTab::Draw2d(CRC* rc)
{
    m_page->Draw2d(rc);
    DrawBitmap(rc, g_uiLeft + 9, g_uiTop + 0x25, "UserInterface\\ltab-02.bmp",
               1, 0xffffff);
    UITab::Draw2d(rc);
#if !defined(ARC_FAMILY_2001)
    if (m_sel == 5) {
        DrawBitmap(rc, g_uiLeft + 0x9a, g_uiTop + 4, optionStripBitmap(), 1, 0xffffff);
        drawOptionTabs(rc);
    }
#endif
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
int s_optPage = 0; // 0 General, 1 Display, 2 Controls, 3 Mods, 4 ArcTools
std::vector<UIZoomIcon*> s_optTabs;
int s_optHover = -1;
UIGroupBox* s_autoGroup = nullptr;
UIGroupBox* s_upperGroup = nullptr;
UIGroupBox* s_wrapGroup = nullptr;
noah::settings::PanelState s_diaryOptState;

int s_optTabLeft = 0;
int s_optTabTop = 0;

void ensureOptionTabs() {
    // These icons outlive the Diary rebuild that follows a resolution change.
    if (!s_optTabs.empty() && (s_optTabLeft != g_uiLeft || s_optTabTop != g_uiTop)) {
        for (UIZoomIcon* icon : s_optTabs) delete icon;
        s_optTabs.clear();
    }
    s_optTabLeft = g_uiLeft;
    s_optTabTop = g_uiTop;
    for (UIZoomIcon* icon : s_optTabs)
        icon->RefreshFiles("system\\tabicon.act", "system\\tabicon.spr");
    while ((int)s_optTabs.size() < 5) {
        UIZoomIcon* icon = new UIZoomIcon;
        int i = (int)s_optTabs.size();
        icon->Setup(i * 0x4c + g_uiLeft + 0xbc, g_uiTop + 0x20,
                    "system\\tabIcon.act", "system\\tabIcon.spr",
                    i + 5, 0, "", -1);
        s_optTabs.push_back(icon);
    }
}

int optionTabAt(int x, int y) {
    if (y <= g_uiTop + 0xc || y >= g_uiTop + 0x23) return -1;
    for (int j = 0; j < 5; j++) {
        if (x > j * 0x4c + g_uiLeft + 0x95 && x < j * 0x4c + g_uiLeft + 0xd8)
            return j;
    }
    return -1;
}

void placeGroup(UIGroupBox* group, int x, int y) {
    if (group) group->MoveChildrenTo(x, y);
}

const char* optionStripBitmap() {
    if (s_optPage == 1) return "UserInterface\\tab2-5.bmp";
    if (s_optPage == 2) return "UserInterface\\tab3-5.bmp";
    if (s_optPage == 3) return "UserInterface\\tab4-5.bmp";
    if (s_optPage == 4) return "UserInterface\\tab5-5.bmp";
    return "UserInterface\\tab1-5.bmp";
}

void drawOptionTabs(CRC* rc) {
    const char* labels[5] = { "General", "Display", "Controls", "Mods", "ArcTools" };
    ensureOptionTabs();
    const int modsWidth = GetFontTextWidth("Mods");
    for (int i = 0; i < (int)s_optTabs.size(); i++) {
        if (i == s_optPage) s_optTabs[i]->Select();
        else s_optTabs[i]->Deselect();
        s_optTabs[i]->Draw3d(rc);
        int x = i * 0x4c + g_uiLeft + 0xbc;
        int right = x + 0x14 - modsWidth / 2 + GetFontTextWidth(labels[i]) / 2;
        DrawFontTextRight(rc, right, g_uiTop + 0x20, labels[i], i == s_optPage ? 1 : 0);
    }
}
} // namespace

UIOptionPane::UIOptionPane()
{
    HANDLE hFind;
    WIN32_FIND_DATA wfd;

    m_unused14 = 0;
    if (!s_skinsScanned)
    {
        s_skinsScanned = true;
        hFind = FindFirstFile("data\\bmp\\skin\\*.bmp", &wfd);
        if (hFind != INVALID_HANDLE_VALUE)
        {
            do
            {
                g_skinNames.push_back(std::string("skin\\") + wfd.cFileName);
            } while (FindNextFile(hFind, &wfd));
            FindClose(hFind);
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

void UIOptionPane::layoutOptionWidgets()
{
#if !defined(ARC_FAMILY_2001)
    if (s_optPage == 0)
    {
        if (m_volume) m_volume->MoveTo(g_uiLeft + 300, g_uiTop + 0x32);
        if (m_sfxVolume) m_sfxVolume->MoveTo(g_uiLeft + 300, g_uiTop + 0x52);
        placeGroup(m_musicGroup, g_uiLeft + 276, g_uiTop + 0x70);
        placeGroup(m_sfxGroup, g_uiLeft + 276, g_uiTop + 0x90);
        placeGroup(s_autoGroup, g_uiLeft + 276, g_uiTop + 0xb0);
        if (m_skin) m_skin->MoveTo(g_uiLeft + 0x11f, g_uiTop + 0xd2);
        placeGroup(m_frameGroup, g_uiLeft + 300, g_uiTop + 0xf0);
        placeGroup(s_upperGroup, g_uiLeft + 276, g_uiTop + 0x110);
        placeGroup(s_wrapGroup, g_uiLeft + 276, g_uiTop + 0x130);
    }
    else if (m_keys)
    {
        m_keys->MoveTo(g_uiLeft + 484, noah::bindings::controlsSectionRowY());
    }
#endif
}

void UIOptionPane::Draw2d(CRC* rc)
{
    DrawBitmap(rc, g_uiLeft + 0x9a, g_uiTop + 4, "UserInterface\\tab1-5.bmp",
               1, 0xffffff);
    DrawBitmap(rc, g_uiLeft + 0x9a, g_uiTop + 0x26, "UserInterface\\option_desk.bmp",
               1, 0xffffff);

#if !defined(ARC_FAMILY_2001)
    layoutOptionWidgets();
    noah::bindings::showControlsPanel(s_optPage == 2);
    if (s_optPage == 2)
        noah::bindings::updateControlsPanel();

    const int labelX = g_uiLeft + 0xa0;
    const int brownR = 0x95, brownG = 0x6d, brownB = 0x36;
    if (s_optPage == 0)
    {
        rc->DrawString(labelX, g_uiTop + 0x32, noah::strings::get("opt.music_volume", "Volume"), 0, brownR, brownG, brownB);
        rc->DrawString(labelX, g_uiTop + 0x52, noah::strings::get("opt.sfx_volume", "SFX Volume"), 0, brownR, brownG, brownB);
        rc->DrawString(labelX, g_uiTop + 0x72, noah::strings::get("opt.music", "Music"), 0, brownR, brownG, brownB);
        rc->DrawString(labelX, g_uiTop + 0x92, noah::strings::get("opt.sfx", "Sound Effects"), 0, brownR, brownG, brownB);
        rc->DrawString(labelX, g_uiTop + 0xb2, noah::strings::get("opt.auto_run", "Auto-Run"), 0, brownR, brownG, brownB);
        rc->DrawString(labelX, g_uiTop + 0xd2, m_labels[1], 0, brownR, brownG, brownB);
        rc->DrawString(labelX, g_uiTop + 0xf2, m_labels[5], 0, brownR, brownG, brownB);
        rc->DrawString(labelX, g_uiTop + 0x112, noah::strings::get("opt.uppercase", "Uppercase"), 0, brownR, brownG, brownB);
        rc->DrawString(labelX, g_uiTop + 0x132, noah::strings::get("opt.word_wrap", "Word Wrap"), 0, brownR, brownG, brownB);
        if (m_volume) m_volume->Draw2d(rc);
        if (m_sfxVolume) m_sfxVolume->Draw2d(rc);
        if (m_musicGroup) m_musicGroup->Draw2d(rc);
        if (m_sfxGroup) m_sfxGroup->Draw2d(rc);
        if (s_autoGroup) s_autoGroup->Draw2d(rc);
        if (m_skin) m_skin->Draw2d(rc);
        if (m_frameGroup) m_frameGroup->Draw2d(rc);
        if (s_upperGroup) s_upperGroup->Draw2d(rc);
        if (s_wrapGroup) s_wrapGroup->Draw2d(rc);
    }
    else if (s_optPage == 1)
    {
        noah::settings::drawPanel2d(rc, s_diaryOptState,
                                    g_uiLeft + 0x9a, g_uiTop + 0x32 - 26,
                                    430, 240, false,
                                    noah::settings::PanelTheme::DiaryParchment,
                                    false, true);
    }
    else if (s_optPage == 3)
    {
        rc->DrawString(labelX, g_uiTop + 0x32, "To be implemented", 0, brownR, brownG, brownB);
    }
    else if (s_optPage == 4)
    {
        rc->DrawString(labelX, g_uiTop + 0x32, "Live", 0, brownR, brownG, brownB);
        rc->DrawString(labelX + 90, g_uiTop + 0x32, noah::arctools::liveEnabled() ? "< On >" : "< Off >", 0, brownR, brownG, brownB);
        const char* title = noah::arctools::projectTitle();
        rc->DrawString(labelX, g_uiTop + 0x52, title && *title ? title : "No project", 0, brownR, brownG, brownB);
    }
    else if (s_optPage == 2)
    {
        if (noah::bindings::controlsDeviceTab() == 0 && m_keys)
        {
            const char* label = m_labels[6];
            int spinX = g_uiLeft + 484;
            int labelW = GetStringWidth(label);
            int schemeX = spinX - 18 - labelW;
            if (schemeX < noah::bindings::controlsSectionTabsRight() + 16)
            {
                label = "Keyboard";
                labelW = GetStringWidth(label);
                schemeX = spinX - 18 - labelW;
            }
            rc->DrawString(schemeX, noah::bindings::controlsSectionRowY(), label, 0, brownR, brownG, brownB);
            m_keys->Draw2d(rc);
        }
        noah::bindings::drawControlsPanel2d(rc);
    }
#endif
}

void UIOptionPane::Draw3d(CRC* rc)
{
#if !defined(ARC_FAMILY_2001)
    layoutOptionWidgets();

    if (s_optPage == 0)
    {
        if (m_volume) m_volume->Draw3d(rc);
        if (m_sfxVolume) m_sfxVolume->Draw3d(rc);
        if (m_musicGroup) m_musicGroup->Draw3d(rc);
        if (m_sfxGroup) m_sfxGroup->Draw3d(rc);
        if (s_autoGroup) s_autoGroup->Draw3d(rc);
        if (m_skin) m_skin->Draw3d(rc);
        if (m_frameGroup) m_frameGroup->Draw3d(rc);
        if (s_upperGroup) s_upperGroup->Draw3d(rc);
        if (s_wrapGroup) s_wrapGroup->Draw3d(rc);
    }
    else if (s_optPage == 1)
    {
        noah::settings::drawPanel3d(rc, s_diaryOptState,
                                    g_uiLeft + 0x9a, g_uiTop + 0x32 - 26,
                                    430, 240, false,
                                    noah::settings::PanelTheme::DiaryParchment,
                                    false, true);
    }
    else if (s_optPage == 2)
    {
        if (noah::bindings::controlsDeviceTab() == 0 && m_keys)
            m_keys->Draw3d(rc);
        noah::bindings::drawControlsPanel3d(rc);
    }
#endif
}

void UIOptionPane::OnLeftDown()
{
    int tab = optionTabAt(g_mouse.GetX(), g_mouse.GetY());
    if (tab >= 0)
    {
        s_optPage = tab;
        s_optTabs[tab]->Pulse(1);
        noah::bindings::showControlsPanel(s_optPage == 2);
        return;
    }
#if !defined(ARC_FAMILY_2001)
    layoutOptionWidgets();
    if (s_optPage == 2)
    {
        if (noah::bindings::controlsDeviceTab() == 0 && m_keys)
            m_keys->OnLeftDown();
        noah::bindings::clickControlsPanel();
        return;
    }
    if (s_optPage == 4)
    {
        int x = g_mouse.GetX();
        int y = g_mouse.GetY();
        if (y >= g_uiTop + 0x32 && y < g_uiTop + 0x32 + 16 && x >= g_uiLeft + 0xa0 && x < g_uiLeft + 0xa0 + 180)
            noah::arctools::setLiveEnabled(!noah::arctools::liveEnabled());
        return;
    }
    if (s_optPage == 0)
    {
        if (m_volume) m_volume->OnLeftDown();
        if (m_sfxVolume) m_sfxVolume->OnLeftDown();
        if (m_musicGroup) m_musicGroup->OnLeftDown();
        if (m_sfxGroup) m_sfxGroup->OnLeftDown();
        if (s_autoGroup) s_autoGroup->OnLeftDown();
        if (m_skin) m_skin->OnLeftDown();
        if (m_frameGroup) m_frameGroup->OnLeftDown();
        if (s_upperGroup) s_upperGroup->OnLeftDown();
        if (s_wrapGroup) s_wrapGroup->OnLeftDown();
        return;
    }
#endif
}

void UIOptionPane::OnRightDown()
{
#if !defined(ARC_FAMILY_2001)
    if (s_optPage == 0)
    {
        if (m_volume) m_volume->OnRightDown();
        if (m_sfxVolume) m_sfxVolume->OnRightDown();
        if (m_musicGroup) m_musicGroup->OnRightDown();
        if (m_sfxGroup) m_sfxGroup->OnRightDown();
        if (m_skin) m_skin->OnRightDown();
        if (m_frameGroup) m_frameGroup->OnRightDown();
    }
#endif
}

void UIOptionPane::OnHover()
{
#if !defined(ARC_FAMILY_2001)
    ensureOptionTabs();
    int hover = optionTabAt(g_mouse.GetX(), g_mouse.GetY());
    if (hover >= 0 && hover != s_optHover && hover < (int)s_optTabs.size())
        s_optTabs[hover]->Pulse(0);
    s_optHover = hover;
    layoutOptionWidgets();
    if (s_optPage == 1)
    {
        noah::settings::updatePanel(s_diaryOptState,
                                    g_uiLeft + 0x9a, g_uiTop + 0x32 - 26,
                                    430, 240, false, false, false, true);
        return;
    }
    if (s_optPage == 0)
    {
        if (m_volume) m_volume->OnHover();
        if (m_sfxVolume) m_sfxVolume->OnHover();
        if (m_musicGroup) m_musicGroup->OnHover();
        if (m_sfxGroup) m_sfxGroup->OnHover();
        if (s_autoGroup) s_autoGroup->OnHover();
        if (m_skin) m_skin->OnHover();
        if (m_frameGroup) m_frameGroup->OnHover();
        if (s_upperGroup) s_upperGroup->OnHover();
        if (s_wrapGroup) s_wrapGroup->OnHover();
        return;
    }
    if (s_optPage == 2)
    {
        if (noah::bindings::controlsDeviceTab() == 0 && m_keys)
            m_keys->OnHover();
        noah::bindings::hoverControlsPanel();
    }
#endif
}

void UIOptionPane::OnWheel()
{
    if (s_optPage == 2)
    {
        noah::bindings::wheelControlsPanel(g_mouse.GetWheel());
        return;
    }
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
            m_volume->Setup(g_uiLeft + 300, g_uiTop + 0x46, 0x118, 1, 1);
            AddChild(m_volume);
            m_volume->SetRange(mixer.GetMaximum());
        }
        m_font = new UISpin;
        m_font->Setup(g_uiLeft + 0x11f, g_uiTop + 0x82, 100, 0x21);
        AddChild(m_font);
        m_skin = new UISpin;
        m_skin->Setup(g_uiLeft + 0x11f, g_uiTop + 0xa0, 100, static_cast<int>(g_skinNames.size()) + 0x17);
        AddChild(m_skin);
        m_sfxGroup = new UIGroupBox;
        m_sfxGroup->Setup(g_uiLeft + 276, g_uiTop + 0x9e, 150, 0x14);
        AddChild(m_sfxGroup);
        {
            UIRadioBtn* rOn = new UIRadioBtn;
            rOn->Setup(g_uiLeft + 0x118, g_uiTop + 0xa0,
                       const_cast<char*>(noah::strings::get("val.on", "On")), 0, 0);
            m_sfxGroup->AddChild(rOn);
            UIRadioBtn* rOff = new UIRadioBtn;
            rOff->Setup(g_uiLeft + 0x168, g_uiTop + 0xa0,
                        const_cast<char*>(noah::strings::get("val.off", "Off")), 1, 0);
            m_sfxGroup->AddChild(rOff);
        }
        m_musicGroup = new UIGroupBox;
        m_musicGroup->Setup(g_uiLeft + 276, g_uiTop + 0x80, 150, 0x14);
        AddChild(m_musicGroup);
        {
            UIRadioBtn* rOn = new UIRadioBtn;
            rOn->Setup(g_uiLeft + 0x118, g_uiTop + 0x82,
                       const_cast<char*>(noah::strings::get("val.on", "On")), 0, 0);
            m_musicGroup->AddChild(rOn);
            UIRadioBtn* rOff = new UIRadioBtn;
            rOff->Setup(g_uiLeft + 0x168, g_uiTop + 0x82,
                        const_cast<char*>(noah::strings::get("val.off", "Off")), 1, 0);
            m_musicGroup->AddChild(rOff);
        }
        m_frameGroup = new UIGroupBox;
        m_frameGroup->Setup(g_uiLeft + 300, g_uiTop + 0xf0, 0x122, 0x14);
        AddChild(m_frameGroup);
        for (i = 0; i < 5; i++)
        {
            UIRadioBtn* radio = new UIRadioBtn;
            radio->Setup(g_uiLeft + 0x118 + i * 0x3c, g_uiTop + 0xf2,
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
        s_autoGroup = new UIGroupBox;
        s_autoGroup->Setup(g_uiLeft + 276, g_uiTop + 0xe6, 150, 0x14);
        AddChild(s_autoGroup);
        {
            UIRadioBtn* rOn = new UIRadioBtn;
            rOn->Setup(g_uiLeft + 0x118, g_uiTop + 0xe8,
                       const_cast<char*>(noah::strings::get("val.on", "On")), 0, 0);
            s_autoGroup->AddChild(rOn);
            UIRadioBtn* rOff = new UIRadioBtn;
            rOff->Setup(g_uiLeft + 0x168, g_uiTop + 0xe8,
                        const_cast<char*>(noah::strings::get("val.off", "Off")), 1, 0);
            s_autoGroup->AddChild(rOff);
        }
        s_autoGroup->Select(noah::settings::current().autoRun ? 0 : 1);
        s_upperGroup = new UIGroupBox;
        s_upperGroup->Setup(g_uiLeft + 276, g_uiTop + 0x110, 150, 0x14);
        AddChild(s_upperGroup);
        {
            UIRadioBtn* rOn = new UIRadioBtn;
            rOn->Setup(g_uiLeft + 0x118, g_uiTop + 0x112,
                       const_cast<char*>(noah::strings::get("val.on", "On")), 0, 0);
            s_upperGroup->AddChild(rOn);
            UIRadioBtn* rOff = new UIRadioBtn;
            rOff->Setup(g_uiLeft + 0x168, g_uiTop + 0x112,
                        const_cast<char*>(noah::strings::get("val.off", "Off")), 1, 0);
            s_upperGroup->AddChild(rOff);
        }
        s_upperGroup->Select(noah::settings::current().scriptUppercase ? 0 : 1);
        s_wrapGroup = new UIGroupBox;
        s_wrapGroup->Setup(g_uiLeft + 276, g_uiTop + 0x130, 150, 0x14);
        AddChild(s_wrapGroup);
        {
            UIRadioBtn* rOn = new UIRadioBtn;
            rOn->Setup(g_uiLeft + 0x118, g_uiTop + 0x132,
                       const_cast<char*>(noah::strings::get("val.on", "On")), 0, 0);
            s_wrapGroup->AddChild(rOn);
            UIRadioBtn* rOff = new UIRadioBtn;
            rOff->Setup(g_uiLeft + 0x168, g_uiTop + 0x132,
                        const_cast<char*>(noah::strings::get("val.off", "Off")), 1, 0);
            s_wrapGroup->AddChild(rOff);
        }
        s_wrapGroup->Select(noah::settings::current().wordWrapLookahead ? 0 : 1);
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
        if (s_autoGroup && s_autoGroup == sender)
        {
            noah::settings::current().autoRun = (s_autoGroup->Get() == 0);
            noah::settings::save();
        }
        if (s_upperGroup && s_upperGroup == sender)
        {
            noah::settings::current().scriptUppercase = (s_upperGroup->Get() == 0);
            noah::settings::save();
        }
        if (s_wrapGroup && s_wrapGroup == sender)
        {
            noah::settings::current().wordWrapLookahead = (s_wrapGroup->Get() == 0);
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
            noah::bindings::noteSchemeChanged();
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
            m_sfxVolume->Setup(g_uiLeft + 300, g_uiTop + 0x64, 0x118, 1, 1);
            AddChild(m_sfxVolume);
            m_sfxVolume->SetRange(100 + 0x118 / 0x14 + 1);

            m_volume = new UIScrollBar;
            m_volume->Setup(g_uiLeft + 300, g_uiTop + 0x46, 0x118, 1, 1);
            AddChild(m_volume);
            m_volume->SetRange(100 + 0x118 / 0x14 + 1);
        }
#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA)
        // Font spin at the Y of the new font-face label; skin moves down to
        // the background label at Y+0xa0. Max 0x21 is a literal in RotP;
        // skin max is the custom skin count + 0x17.
        m_font = new UISpin;
#if defined(ARC_RELEASE_CHINA)
        // China uses max 1.
        m_font->Setup(g_uiLeft + 0x11f, g_uiTop + 0x82, 100, 1);
#else
        m_font->Setup(g_uiLeft + 0x11f, g_uiTop + 0x82, 100, 0x21);
#endif
        AddChild(m_font);
        m_skin = new UISpin;
        m_skin->Setup(g_uiLeft + 0x11f, g_uiTop + 0xa0, 100, static_cast<int>(g_skinNames.size()) + 0x17);
        AddChild(m_skin);
#else
        m_skin = new UISpin;
        m_skin->Setup(g_uiLeft + 0x11f, g_uiTop + 0xDC, 100, static_cast<int>(g_skinNames.size()) + 0xb);
        AddChild(m_skin);
#endif
        m_sfxGroup = new UIGroupBox;
        m_sfxGroup->Setup(g_uiLeft + 276, g_uiTop + 0x9e, 150, 0x14);
        AddChild(m_sfxGroup);
        {
            UIRadioBtn* rOn = new UIRadioBtn;
            rOn->Setup(g_uiLeft + 0x118, g_uiTop + 0xa0,
                       const_cast<char*>(noah::strings::get("val.on", "On")), 0, 0);
            m_sfxGroup->AddChild(rOn);
            UIRadioBtn* rOff = new UIRadioBtn;
            rOff->Setup(g_uiLeft + 0x168, g_uiTop + 0xa0,
                        const_cast<char*>(noah::strings::get("val.off", "Off")), 1, 0);
            m_sfxGroup->AddChild(rOff);
        }
        m_musicGroup = new UIGroupBox;
        m_musicGroup->Setup(g_uiLeft + 276, g_uiTop + 0x80, 150, 0x14);
        AddChild(m_musicGroup);
        {
            UIRadioBtn* rOn = new UIRadioBtn;
            rOn->Setup(g_uiLeft + 0x118, g_uiTop + 0x82,
                       const_cast<char*>(noah::strings::get("val.on", "On")), 0, 0);
            m_musicGroup->AddChild(rOn);
            UIRadioBtn* rOff = new UIRadioBtn;
            rOff->Setup(g_uiLeft + 0x168, g_uiTop + 0x82,
                        const_cast<char*>(noah::strings::get("val.off", "Off")), 1, 0);
            m_musicGroup->AddChild(rOff);
        }
        m_frameGroup = new UIGroupBox;
        m_frameGroup->Setup(g_uiLeft + 300, g_uiTop + 0xf0, 0x122, 0x14);
        AddChild(m_frameGroup);
        for (i = 0; i < 5; i++)
        {
            UIRadioBtn* radio = new UIRadioBtn;
            radio->Setup(g_uiLeft + 0x118 + i * 0x3c, g_uiTop + 0xf2,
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
        s_autoGroup = new UIGroupBox;
        s_autoGroup->Setup(g_uiLeft + 276, g_uiTop + 0xe6, 150, 0x14);
        AddChild(s_autoGroup);
        {
            UIRadioBtn* rOn = new UIRadioBtn;
            rOn->Setup(g_uiLeft + 0x118, g_uiTop + 0xe8,
                       const_cast<char*>(noah::strings::get("val.on", "On")), 0, 0);
            s_autoGroup->AddChild(rOn);
            UIRadioBtn* rOff = new UIRadioBtn;
            rOff->Setup(g_uiLeft + 0x168, g_uiTop + 0xe8,
                        const_cast<char*>(noah::strings::get("val.off", "Off")), 1, 0);
            s_autoGroup->AddChild(rOff);
        }
        s_autoGroup->Select(noah::settings::current().autoRun ? 0 : 1);
        s_upperGroup = new UIGroupBox;
        s_upperGroup->Setup(g_uiLeft + 276, g_uiTop + 0x110, 150, 0x14);
        AddChild(s_upperGroup);
        {
            UIRadioBtn* rOn = new UIRadioBtn;
            rOn->Setup(g_uiLeft + 0x118, g_uiTop + 0x112,
                       const_cast<char*>(noah::strings::get("val.on", "On")), 0, 0);
            s_upperGroup->AddChild(rOn);
            UIRadioBtn* rOff = new UIRadioBtn;
            rOff->Setup(g_uiLeft + 0x168, g_uiTop + 0x112,
                        const_cast<char*>(noah::strings::get("val.off", "Off")), 1, 0);
            s_upperGroup->AddChild(rOff);
        }
        s_upperGroup->Select(noah::settings::current().scriptUppercase ? 0 : 1);
        s_wrapGroup = new UIGroupBox;
        s_wrapGroup->Setup(g_uiLeft + 276, g_uiTop + 0x130, 150, 0x14);
        AddChild(s_wrapGroup);
        {
            UIRadioBtn* rOn = new UIRadioBtn;
            rOn->Setup(g_uiLeft + 0x118, g_uiTop + 0x132,
                       const_cast<char*>(noah::strings::get("val.on", "On")), 0, 0);
            s_wrapGroup->AddChild(rOn);
            UIRadioBtn* rOff = new UIRadioBtn;
            rOff->Setup(g_uiLeft + 0x168, g_uiTop + 0x132,
                        const_cast<char*>(noah::strings::get("val.off", "Off")), 1, 0);
            s_wrapGroup->AddChild(rOff);
        }
        s_wrapGroup->Select(noah::settings::current().wordWrapLookahead ? 0 : 1);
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
        if (s_autoGroup && s_autoGroup == sender)
        {
            noah::settings::current().autoRun = (s_autoGroup->Get() == 0);
            noah::settings::save();
        }
        if (s_upperGroup && s_upperGroup == sender)
        {
            noah::settings::current().scriptUppercase = (s_upperGroup->Get() == 0);
            noah::settings::save();
        }
        if (s_wrapGroup && s_wrapGroup == sender)
        {
            noah::settings::current().wordWrapLookahead = (s_wrapGroup->Get() == 0);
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
            noah::bindings::noteSchemeChanged();
            g_session.SetDefaultKeys();
        }
        break;
    default:
        UIObject::Notify(sender, code, a, b);
        break;
    }
}
#endif
