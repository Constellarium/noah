// ui_pane.cpp - the pages of the in-game menu (item, equip,
// status, magic, skill, the three encyclopaedias and tactics), the spell
// and skill lists, the status bar, the 3D list box and the item mode.

#include "Common.h"
#include <strstream>
#include "App.h"
#include "Input.h"
#include "RC.h"
#include "ResMgr.h"
#include "ActRes.h"
#include "Sprite.h"
#include "UiHud.h"
#include "Session.h"
#include "SceneManager.h"
#include "ArcturusFrame.h"
#include "ArcturusActor.h"
#include "UI.h"
#include "UIWidgets.h"
#include "UIPanes.h"
#include "Wave.h"
#include "Item.h"
#include "Magic.h"
#include "Skill.h"
#include "Monster.h"
#include "MenuLists.h"
#include "DataFile.h"
#include "Scrap.h"
#include "Math3d.h"
#include <math.h>

// E3 2001 is the English demo: labels and messages that the 2001 family
// pushes as Korean literals are English there ("Read", "Use", "Remove 1".."Remove 50", "Volume: %d", tab
// names, "Use Magic", "Need Magic Point", ...). Limited Edition and Jewel keep
// the Korean texts.
#if defined(ARC_RELEASE_E3)
#define E3_TEXT(kor, eng) (eng)
#else
#define E3_TEXT(kor, eng) (kor)
#endif

// ---------------------------------------------------------------------
// BSS statics for the menu pages.
// g_statusBar stays uninitialised so it sorts first (name-order POD).
// The rest are zero-init so they pack in this declaration order.
static int s_itemTop = 0;                       // 00E2D168
static int s_equipTop = 0;                      // 00E2D16C
// 4 bytes in the original's declaration-order run with no
// relocation, instruction or data reference.
// The original's name and use are unknown.
static int s_unrefE2D170 = 0;                   // 00E2D170 (placeholder)
// Per-site empty C strings. A shared
// "" literal would land in .rdata; the original keeps BSS buffers.
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
// The 2001 family: every site pushes the shared "" literal,
// no BSS buffers.
// RotP: fifteen bytes. Each site has a "" literal;
// Processor Pack 9044 packs them one byte apart in .bss, in the order
// the functions are compiled.
#define s_magicIcon ""
#define s_skillIcon ""
#define s_magicHelp2 ""
#define s_skillHelp2 ""
#define s_diaryIcon0 ""
#define s_diaryIcon1 ""
#define s_diaryIcon2 ""
#define s_tacticIcon0 ""
#define s_tacticIcon1 ""
#define s_tacticIcon2 ""
#define s_tacticIcon3 ""
#define s_tacticIcon4 ""
#define s_tacticIcon5 ""
#define s_noLine1 ""
#define s_noLine2 ""
#else
static char s_magicIcon[4] = { 0 };             // 00E2D174 UIMagicBox::Add
static char s_skillIcon[4] = { 0 };             // 00E2D178 UISkillBox::Add
static char s_magicHelp2[4] = { 0 };            // 00E2D17C UIMagicPane hover
static char s_skillHelp2[4] = { 0 };            // 00E2D180 UISkillPane hover
static char s_diaryIcon0[4] = { 0 };            // 00E2D184 diary Add icon
static char s_diaryIcon1[4] = { 0 };            // 00E2D188
static char s_diaryIcon2[4] = { 0 };            // 00E2D18C
static char s_tacticIcon0[4] = { 0 };           // 00E2D190
static char s_tacticIcon1[4] = { 0 };           // 00E2D194
static char s_tacticIcon2[4] = { 0 };           // 00E2D198
static char s_tacticIcon3[4] = { 0 };           // 00E2D19C
static char s_tacticIcon4[4] = { 0 };           // 00E2D1A0
static char s_tacticIcon5[4] = { 0 };           // 00E2D1A4
static char s_noLine1[4] = { 0 };               // 00E2D1A8
static char s_noLine2[4] = { 0 };               // 00E2D1AC
#endif

// ---------------------------------------------------------------------
// UIMagicBox

UIMagicBox::UIMagicBox()
{
}

UIMagicBox::UIMagicBox(RECT rc)
{
    Setup(rc, 1, 0, 0, 0);
}

UIMagicBox::~UIMagicBox()
{
    m_a.erase(m_a.begin(), m_a.end());
    m_b.erase(m_b.begin(), m_b.end());
    m_c.erase(m_c.begin(), m_c.end());
    m_usable.erase(m_usable.begin(), m_usable.end());
}

void UIMagicBox::Add(std::string text, int usable, int num, int a, int b, int c)
{
    UIListBox::Add(text, s_magicIcon, num, 0);
    m_a.push_back(a);
    m_b.push_back(b);
    m_c.push_back(c);
    m_usable.push_back(usable);
}

void UIMagicBox::Remove(int i)
{
    std::vector<int>::iterator ia = m_a.begin();
    std::vector<int>::iterator ib = m_b.begin();
    std::vector<int>::iterator ic = m_c.begin();
    std::vector<int>::iterator two = m_usable.begin();
    int k = 0;
    while (k < i) {
        ia++;
        ib++;
        ic++;
        two++;
        k++;
    }
    m_a.erase(ia);
    m_b.erase(ib);
    m_c.erase(ic);
    m_usable.erase(two);
    UIListBox::Remove(i);
}

void UIMagicBox::Clear()
{
    m_a.erase(m_a.begin(), m_a.end());
    m_b.erase(m_b.begin(), m_b.end());
    m_c.erase(m_c.begin(), m_c.end());
    m_usable.erase(m_usable.begin(), m_usable.end());
    UIListBox::Clear();
}

// A row that cannot be used now cannot stay selected.
void UIMagicBox::OnLeftDown()
{
    UIListBox::OnLeftDown();
    if (m_sel >= 0 && m_sel < (int)m_usable.size())
        m_sel = m_usable[m_sel] == 0 ? -1 : m_sel;
}

void UIMagicBox::OnRightDown()
{
    UIListBox::OnRightDown();
    if (m_sel >= 0 && m_sel < (int)m_usable.size())
        m_sel = m_usable[m_sel] == 0 ? -1 : m_sel;
}

// The rows with their numbers; the numbers are right-aligned 50 pixels
// apart, the last one first. Rows that cannot be used are grey.
void UIMagicBox::Draw2d(CRC* rc)
{
    int line = 0;
    int mx;
    int my;
    for (int aux = 0; aux < m_vis / m_cols; aux++) {
        for (int tmp = 0; tmp < m_cols; tmp++) {
            std::string txt;
            if (m_count <= line + m_first)
                continue;
            mx = m_il + InnerW() / m_cols * tmp + m_xoff;
            my = m_it + m_rowH * aux;
            txt = m_text[aux * m_cols + tmp + m_first].c_str();
            int num = m_nums[aux * m_cols + tmp + m_first];
            int ret = m_a[aux * m_cols + tmp + m_first];
            int foe = m_b[aux * m_cols + tmp + m_first];
            int obj = m_c[aux * m_cols + tmp + m_first];
            int res = m_usable[aux * m_cols + tmp + m_first];
            char lo[40];
            char aText[40];
            char cur[40];
            char who[40];
            itoa(num, lo, 10);
            itoa(ret, aText, 10);
            itoa(foe, cur, 10);
            itoa(obj, who, 10);
            int k = 0;
            int right = m_il + InnerW() / m_cols * (tmp + 1);
            if (m_showNum && res == 1) {
                if (obj)
                    rc->DrawStringRight(right - (k++ * 50 + 10), my, who, 0, 0xff, 0xff, 0xff);
                if (foe)
                    rc->DrawStringRight(right - (k++ * 50 + 10), my, cur, 0, 0xff, 0xff, 0xff);
                if (ret)
                    rc->DrawStringRight(right - (k++ * 50 + 10), my, aText, 0, 0xff, 0xff, 0xff);
                if (num)
                    rc->DrawStringRight(right - (k++ * 50 + 10), my, lo, 0, 0xff, 0xff, 0xff);
                if (aux * m_cols + tmp + m_first == m_hover
                    || aux * m_cols + tmp + m_first == m_sel)
                    rc->DrawString(mx, my, (std::string("&r") + txt).c_str(),
                                   0, 0xff, 0xff, 0xff);
                else
                    rc->DrawStringInv(mx, my, txt.c_str(), 0, 0xff, 0xff, 0xff);
            } else {
                if (obj)
                    rc->DrawStringRight(right - (k++ * 50 + 10), my, who, 0, 0xaa, 0xaa, 0xaa);
                if (foe)
                    rc->DrawStringRight(right - (k++ * 50 + 10), my, cur, 0, 0xaa, 0xaa, 0xaa);
                if (ret)
                    rc->DrawStringRight(right - (k++ * 50 + 10), my, aText, 0, 0xaa, 0xaa, 0xaa);
                if (num)
                    rc->DrawStringRight(right - (k++ * 50 + 10), my, lo, 0, 0xaa, 0xaa, 0xaa);
                rc->DrawStringInv(mx, my, txt.c_str(), 0, 0xaa, 0xaa, 0xaa);
            }
            line++;
        }
    }
}

// One magic.spr icon per non-zero number (actions 3, 2, 1, 0), the
// selection bar and the scroll bar.
void UIMagicBox::Draw3d(CRC* rc)
{
    int res = 0;
    CSprRes* spr = (CSprRes*)GetResMgr()->Get("system/magic.spr");
    CActRes* act = (CActRes*)GetResMgr()->Get("system/magic.act");
    int x;
    int y;
    m_tick++;
    for (int two = 0; two < m_vis / m_cols; two++) {
        for (int num = 0; num < m_cols; num++) {
            int i = two * m_cols + num + m_first;
            if (m_count <= res + m_first)
                continue;
            x = m_il + InnerW() / m_cols * num;
            y = m_it + m_rowH * two + 14;
            int ret = 0;
            int right = m_il + InnerW() / m_cols * (num + 1) - 10;
            if (m_showNum) {
                if (m_c[i])
                    rc->DrawAct(right - (ret++ * 50 + 30), y, act, spr, 3,
                                m_tick / 10 & 3, 1.0f, 0, -1, 1);
                if (m_b[i])
                    rc->DrawAct(right - (ret++ * 50 + 30), y, act, spr, 2,
                                m_tick / 10 & 3, 1.0f, 0, -1, 1);
                if (m_a[i])
                    rc->DrawAct(right - (ret++ * 50 + 30), y, act, spr, 1,
                                m_tick / 10 & 3, 1.0f, 0, -1, 1);
                if (m_nums[i])
                    rc->DrawAct(right - (ret++ * 50 + 30), y, act, spr, 0,
                                m_tick / 10 & 3, 1.0f, 0, -1, 1);
            }
            y += 6;
            if (two * m_cols + num + m_first == m_sel)
                DrawSelectionBar(rc, x, y, InnerW() / m_cols / 20, 0xddffffff);
            res++;
        }
    }
    m_bar->Draw3d(rc);
}

void UIMagicBox::OnWheel()
{
    m_bar->OnWheel();
}

// ---------------------------------------------------------------------
// UISkillBox

UISkillBox::UISkillBox()
{
}

UISkillBox::UISkillBox(RECT rc)
{
    Setup(rc, 1, 0, 0, 0);
}

UISkillBox::~UISkillBox()
{
    m_a.erase(m_a.begin(), m_a.end());
    m_b.erase(m_b.begin(), m_b.end());
    m_usable.erase(m_usable.begin(), m_usable.end());
}

void UISkillBox::Add(std::string text, int usable, int num, int a, int b)
{
    UIListBox::Add(text, s_skillIcon, num, 0);
    m_a.push_back(a);
    m_b.push_back(b);
    m_usable.push_back(usable);
}

void UISkillBox::Remove(int i)
{
    std::vector<int>::iterator ia = m_a.begin();
    std::vector<int>::iterator ib = m_b.begin();
    std::vector<int>::iterator two = m_usable.begin();
    int k = 0;
    while (k < i) {
        ia++;
        ib++;
        two++;
        k++;
    }
    m_a.erase(ia);
    m_b.erase(ib);
    m_usable.erase(two);
    UIListBox::Remove(i);
}

void UISkillBox::Clear()
{
    m_a.erase(m_a.begin(), m_a.end());
    m_b.erase(m_b.begin(), m_b.end());
    m_usable.erase(m_usable.begin(), m_usable.end());
    UIListBox::Clear();
}

void UISkillBox::OnLeftDown()
{
    UIListBox::OnLeftDown();
    if (m_sel >= 0 && m_sel < (int)m_usable.size())
        m_sel = m_usable[m_sel] == 0 ? -1 : m_sel;
}

void UISkillBox::OnRightDown()
{
    UIListBox::OnRightDown();
    if (m_sel >= 0 && m_sel < (int)m_usable.size())
        m_sel = m_usable[m_sel] == 0 ? -1 : m_sel;
}

// As UIMagicBox::Draw2d with two numbers 70 pixels apart.
void UISkillBox::Draw2d(CRC* rc)
{
    int line = 0;
    int mx;
    int my;
    for (int aux = 0; aux < m_vis / m_cols; aux++) {
        for (int tmp = 0; tmp < m_cols; tmp++) {
            std::string txt;
            if (m_count <= line + m_first)
                continue;
            mx = m_il + InnerW() / m_cols * tmp + m_xoff;
            my = m_it + m_rowH * aux;
            txt = m_text[aux * m_cols + tmp + m_first].c_str();
            int num = m_nums[aux * m_cols + tmp + m_first];
            int ret = m_a[aux * m_cols + tmp + m_first];
            int foe = m_b[aux * m_cols + tmp + m_first];
            int res = m_usable[aux * m_cols + tmp + m_first];
            char lo[40];
            char aText[40];
            char cur[40];
            itoa(num, lo, 10);
            itoa(ret, aText, 10);
            itoa(foe, cur, 10);
            int k = 0;
            int right = m_il + InnerW() / m_cols * (tmp + 1);
            if (m_showNum && res == 1) {
                if (foe)
                    rc->DrawStringRight(right - (k++ * 70 + 10), my, cur, 0, 0xff, 0xff, 0xff);
                if (ret)
                    rc->DrawStringRight(right - (k++ * 70 + 10), my, aText, 0, 0xff, 0xff, 0xff);
                if (num)
                    rc->DrawStringRight(right - (k++ * 70 + 10), my, lo, 0, 0xff, 0xff, 0xff);
                if (aux * m_cols + tmp + m_first == m_hover
                    || aux * m_cols + tmp + m_first == m_sel)
                    rc->DrawString(mx, my, (std::string("&r") + txt).c_str(),
                                   0, 0xff, 0xff, 0xff);
                else
                    rc->DrawStringInv(mx, my, txt.c_str(), 0, 0xff, 0xff, 0xff);
            } else {
                if (foe)
                    rc->DrawStringRight(right - (k++ * 70 + 10), my, cur, 0, 0xaa, 0xaa, 0xaa);
                if (ret)
                    rc->DrawStringRight(right - (k++ * 70 + 10), my, aText, 0, 0xaa, 0xaa, 0xaa);
                if (num)
                    rc->DrawStringRight(right - (k++ * 70 + 10), my, lo, 0, 0xaa, 0xaa, 0xaa);
                rc->DrawStringInv(mx, my, txt.c_str(), 0, 0xaa, 0xaa, 0xaa);
            }
            line++;
        }
    }
}

// The "isp" / "esp" / "psp" tags for the non-zero numbers, the
// selection bar and the scroll bar.
void UISkillBox::Draw3d(CRC* rc)
{
    int line = 0;
    int x;
    int y;
    for (int foe = 0; foe < m_vis / m_cols; foe++) {
        for (int num = 0; num < m_cols; num++) {
            int i = foe * m_cols + num + m_first;
            if (m_count <= line + m_first)
                continue;
            x = m_il + InnerW() / m_cols * num;
            y = m_it + m_rowH * foe + 14;
            int res = 0;
            int right = m_il + InnerW() / m_cols * (num + 1) - 10;
            if (m_showNum) {
                if (m_b[i])
                    DrawFontText(rc, right - (res++ * 70 + 60), y, "isp", 0);
                if (m_a[i])
                    DrawFontText(rc, right - (res++ * 70 + 60), y, "esp", 0);
                if (m_nums[i])
                    DrawFontText(rc, right - (res++ * 70 + 60), y, "psp", 0);
            }
            y += 6;
            if (foe * m_cols + num + m_first == m_sel)
                DrawSelectionBar(rc, x, y, InnerW() / m_cols / 20, 0xddffffff);
            line++;
        }
    }
    m_bar->Draw3d(rc);
}

void UISkillBox::OnWheel()
{
    m_bar->OnWheel();
}

// ---------------------------------------------------------------------
// UIItemPane

// The row clicked last on the item page; a second click on it opens the
// popup menu.
static int s_itemLastSel = -1;                  // 00677FB8

UIItemPane::UIItemPane()
{
    m_category = 5;
    m_1C = -1;
}

void UIItemPane::Refresh()
{
    Notify(this, 0xf, 0, 0);
}

void UIItemPane::Draw2d(CRC* rc)
{
    char buf[80];
    char name[80];

    DrawBitmap(rc, g_uiLeft + 0x9a, g_uiTop + 4, "UserInterface\\tab2-5.bmp", 1, 0xffffff);
    DrawBitmap(rc, g_uiLeft + 0x9a, g_uiTop + 0x26, "UserInterface\\item_desk.bmp", 1, 0xffffff);
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->Draw2d(rc);
        it++;
    }
#if defined(ARC_RELEASE_E3)
    // E3 2001 (English demo): the English name (+0x10) and an English
    // literal, "%s's status".
    sprintf(buf, "%s's status", g_curChar->m_engName.c_str());
#elif defined(ARC_FAMILY_2001)
    // The 2001 family does not translate and does not copy into `name`: the name's
    // c_str() goes straight to sprintf.
    sprintf(buf, "%s\xc0\xc7 \xbb\xf3\xc5\xc2", g_curChar->m_name.c_str());  // %s의 상태
#else
    strcpy(name, Translate(g_curChar->m_name.c_str()));
    sprintf(buf, Translate("%s\xc0\xc7 \xbb\xf3\xc5\xc2"), name);  // %s의 상태
#endif
    rc->DrawStringInv(g_uiLeft + 0x15e - strlen(buf) * 9, g_uiTop + 0x35, buf, 0, 0xff, 0xff, 0xff);
}

void UIItemPane::Draw3d(CRC* rc)
{
    float cur;
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->Draw3d(rc);
        it++;
    }

    char bufv[80];
    RECT rx;
    int status0 = g_curChar->m_status;
    int n = 0;
    int i2;
    for (i2 = 0; i2 < 8; i2++) {
        if (status0 & 1) {
            int frame;
            if (i2 >= 3)
                frame = i2 - 2;
            else
                frame = 0;
            if (frame == 0)
                n = 0;
            rc->DrawSpr(g_uiLeft + n * 30 + 0xa8, g_uiTop + 0x49,
                        (CSprRes*)GetResMgr()->Get("system/abnormal.spr"), frame, -1);
            n++;
        }
        status0 >>= 1;
    }

    float maxt = (float)g_curChar->GetMaxBp();
    cur = (float)g_curChar->m_mp;
    float len;
    if (maxt == 0)
        len = 0;
    else
        len = 142 - 142 * cur / maxt;
    DrawFontText(rc, g_uiLeft + 0x168, g_uiTop + 0x41, "Barrier Point", 0);
    sprintf(bufv, "%d/%d", g_curChar->m_mp, g_curChar->GetMaxBp());
    DrawFontTextRight(rc, g_uiLeft + 0x1f4, g_uiTop + 0x41, bufv, 0);
    rc->DrawSpr(g_uiLeft + 0x168, g_uiTop + 0x42,
                (CSprRes*)GetResMgr()->Get("system/status.spr"), 0, -1);
    rx.top = g_uiTop + 0x43;
    rx.bottom = g_uiTop + 0x45;
    rx.left = (int)(g_uiLeft + 0x1f7 - len);
    rx.right = g_uiLeft + 0x1f7;
    rc->FillRect(&rx, 0xff000000, 0xff000000);

    maxt = (float)g_curChar->m_maxHp;
    cur = (float)g_curChar->m_hp;
    if (maxt == 0)
        len = 0;
    else
        len = 142 - 142 * cur / maxt;
    DrawFontText(rc, g_uiLeft + 0x168, g_uiTop + 0x5b, "Hit Point", 0);
    sprintf(bufv, "%d/%d", g_curChar->m_hp, g_curChar->m_maxHp);
    DrawFontTextRight(rc, g_uiLeft + 0x1f4, g_uiTop + 0x5b, bufv, 0);
    rc->DrawSpr(g_uiLeft + 0x168, g_uiTop + 0x5c,
                (CSprRes*)GetResMgr()->Get("system/status.spr"), 1, -1);
    rx.top = g_uiTop + 0x5d;
    rx.bottom = g_uiTop + 0x5f;
    rx.left = (int)(g_uiLeft + 0x1f7 - len);
    rx.right = g_uiLeft + 0x1f7;
    rc->FillRect(&rx, 0xff000000, 0xff000000);

    std::string who0 = g_curChar->m_engName;
    std::string l1n, l20, l3;
    g_session.GetSpLabels(who0, l1n, l20, l3);
    DrawFontText(rc, g_uiLeft + 0x201, g_uiTop + 0x41, l1n.c_str(), 0);
    sprintf(bufv, "%d/%d", g_curChar->m_sp1, g_curChar->m_maxSp1);
    DrawFontTextRight(rc, g_uiLeft + 0x258, g_uiTop + 0x41, bufv, 0);
    DrawFontText(rc, g_uiLeft + 0x1fe, g_uiTop + 0x51, l20.c_str(), 0);
    sprintf(bufv, "%d/%d", g_curChar->m_sp2, g_curChar->m_maxSp2);
    DrawFontTextRight(rc, g_uiLeft + 0x258, g_uiTop + 0x51, bufv, 0);
    DrawFontText(rc, g_uiLeft + 0x1fe, g_uiTop + 0x61, l3.c_str(), 0);
    sprintf(bufv, "%d/%d", g_curChar->m_sp3, g_curChar->m_maxSp3);
    DrawFontTextRight(rc, g_uiLeft + 0x258, g_uiTop + 0x61, bufv, 0);
}

void UIItemPane::OnLeftDown()
{
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();
    std::list<UIObject*>::iterator foe = m_children.begin();
    while (foe != m_children.end()) {
        UIObject* child = *foe;
        child->OnLeftDown();
        foe++;
    }
    if (m_list->HasSel()) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xbe\xc6\xc0\xcc\xc5\xdb,\xbd\xba\xc5\xb3,\xb8\xc5\xc1\xf7 \xc5\xac\xb8\xaf\xbd\xc3\xb3\xaa\xb4\xc2\xbc\xd2\xb8\xae.wav");
#else
        PlayWave("aaiitm_sskl_mejk klrksinanncwri.wav");
#endif
        if (s_itemLastSel == m_list->GetSel() && x > g_uiLeft + 0x9a
            && y > g_uiTop + 0x26 && x < g_uiLeft + 0x21c) {
            g_desktop->m_menu.Clear();
            int type = g_itemTable.GetItem(g_items.m_ids[m_list->GetSel()])->m_type;
            if (type == 0xe) {
                if (g_itemTable.GetItem(g_items.m_ids[m_list->GetSel()])->Get(0x1b)) {
#if defined(ARC_FAMILY_2001)
                    // The 2001 family does not translate.
                    g_desktop->m_menu.AddItem(E3_TEXT("\xc0\xd0\xb1\xe2", "Read"), 6, g_items.m_ids[m_list->GetSel()], 1, 1);  // 읽기
#else
                    g_desktop->m_menu.AddItem(Translate("\xc0\xd0\xb1\xe2"), 6, g_items.m_ids[m_list->GetSel()], 1, 1);  // 읽기
#endif
                    g_desktop->m_menu.Open(x + 0xf, y + 0xa, this);
                }
            } else {
                if (type == 7 || type == 8 || type == 0xb)
#if defined(ARC_FAMILY_2001)
                    // The 2001 family does not translate.
                    g_desktop->m_menu.AddItem(E3_TEXT("\xbb\xe7\xbf\xeb\xc7\xcf\xb1\xe2", "Use"), 6, g_items.m_ids[m_list->GetSel()], 1, 1);  // 사용하기
                g_desktop->m_menu.AddItem(E3_TEXT("1\xb0\xb3 \xb9\xf6\xb8\xae\xb1\xe2", "Remove 1"), 8, g_items.m_ids[m_list->GetSel()], 1, 1);  // 1개 버리기
                g_desktop->m_menu.AddItem(E3_TEXT("5\xb0\xb3 \xb9\xf6\xb8\xae\xb1\xe2", "Remove 5"), 8, g_items.m_ids[m_list->GetSel()], 5, 1);  // 5개 버리기
                g_desktop->m_menu.AddItem(E3_TEXT("10\xb0\xb3 \xb9\xf6\xb8\xae\xb1\xe2", "Remove 10"), 8, g_items.m_ids[m_list->GetSel()], 10, 1);  // 10개 버리기
                g_desktop->m_menu.AddItem(E3_TEXT("20\xb0\xb3 \xb9\xf6\xb8\xae\xb1\xe2", "Remove 20"), 8, g_items.m_ids[m_list->GetSel()], 20, 1);  // 20개 버리기
                g_desktop->m_menu.AddItem(E3_TEXT("50\xb0\xb3 \xb9\xf6\xb8\xae\xb1\xe2", "Remove 50"), 8, g_items.m_ids[m_list->GetSel()], 50, 1);  // 50개 버리기
#else
                    g_desktop->m_menu.AddItem(Translate("\xbb\xe7\xbf\xeb\xc7\xcf\xb1\xe2"), 6, g_items.m_ids[m_list->GetSel()], 1, 1);  // 사용하기
                g_desktop->m_menu.AddItem(Translate("1\xb0\xb3 \xb9\xf6\xb8\xae\xb1\xe2"), 8, g_items.m_ids[m_list->GetSel()], 1, 1);  // 1개 버리기
                g_desktop->m_menu.AddItem(Translate("5\xb0\xb3 \xb9\xf6\xb8\xae\xb1\xe2"), 8, g_items.m_ids[m_list->GetSel()], 5, 1);  // 5개 버리기
                g_desktop->m_menu.AddItem(Translate("10\xb0\xb3 \xb9\xf6\xb8\xae\xb1\xe2"), 8, g_items.m_ids[m_list->GetSel()], 10, 1);  // 10개 버리기
                g_desktop->m_menu.AddItem(Translate("20\xb0\xb3 \xb9\xf6\xb8\xae\xb1\xe2"), 8, g_items.m_ids[m_list->GetSel()], 20, 1);  // 20개 버리기
                g_desktop->m_menu.AddItem(Translate("50\xb0\xb3 \xb9\xf6\xb8\xae\xb1\xe2"), 8, g_items.m_ids[m_list->GetSel()], 50, 1);  // 50개 버리기
#endif
                g_desktop->m_menu.Open(x + 0xf, y + 0xa, this);
            }
        } else
            s_itemLastSel = m_list->GetSel();
    }
}

void UIItemPane::OnRightDown()
{
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();
    std::list<UIObject*>::iterator foe = m_children.begin();
    while (foe != m_children.end()) {
        UIObject* child = *foe;
        child->OnRightDown();
        foe++;
    }
    if (m_list->HasSel()) {
        g_desktop->m_menu.Clear();
        int type = g_itemTable.GetItem(g_items.m_ids[m_list->GetSel()])->m_type;
        if (type == 0xe) {
            if (g_itemTable.GetItem(g_items.m_ids[m_list->GetSel()])->Get(0x1b)) {
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate.
                g_desktop->m_menu.AddItem(E3_TEXT("\xc0\xd0\xb1\xe2", "Read"), 6, g_items.m_ids[m_list->GetSel()], 1, 1);  // 읽기
#else
                g_desktop->m_menu.AddItem(Translate("\xc0\xd0\xb1\xe2"), 6, g_items.m_ids[m_list->GetSel()], 1, 1);  // 읽기
#endif
                g_desktop->m_menu.Open(x + 0xf, y + 0xa, this);
            }
        } else {
            if (type == 7 || type == 8 || type == 0xb)
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate.
                g_desktop->m_menu.AddItem(E3_TEXT("\xbb\xe7\xbf\xeb\xc7\xcf\xb1\xe2", "Use"), 6, g_items.m_ids[m_list->GetSel()], 1, 1);  // 사용하기
            g_desktop->m_menu.AddItem(E3_TEXT("1\xb0\xb3 \xb9\xf6\xb8\xae\xb1\xe2", "Remove 1"), 8, g_items.m_ids[m_list->GetSel()], 1, 1);  // 1개 버리기
            g_desktop->m_menu.AddItem(E3_TEXT("5\xb0\xb3 \xb9\xf6\xb8\xae\xb1\xe2", "Remove 5"), 8, g_items.m_ids[m_list->GetSel()], 5, 1);  // 5개 버리기
            g_desktop->m_menu.AddItem(E3_TEXT("10\xb0\xb3 \xb9\xf6\xb8\xae\xb1\xe2", "Remove 10"), 8, g_items.m_ids[m_list->GetSel()], 10, 1);  // 10개 버리기
            g_desktop->m_menu.AddItem(E3_TEXT("20\xb0\xb3 \xb9\xf6\xb8\xae\xb1\xe2", "Remove 20"), 8, g_items.m_ids[m_list->GetSel()], 20, 1);  // 20개 버리기
            g_desktop->m_menu.AddItem(E3_TEXT("50\xb0\xb3 \xb9\xf6\xb8\xae\xb1\xe2", "Remove 50"), 8, g_items.m_ids[m_list->GetSel()], 50, 1);  // 50개 버리기
#else
                g_desktop->m_menu.AddItem(Translate("\xbb\xe7\xbf\xeb\xc7\xcf\xb1\xe2"), 6, g_items.m_ids[m_list->GetSel()], 1, 1);  // 사용하기
            g_desktop->m_menu.AddItem(Translate("1\xb0\xb3 \xb9\xf6\xb8\xae\xb1\xe2"), 8, g_items.m_ids[m_list->GetSel()], 1, 1);  // 1개 버리기
            g_desktop->m_menu.AddItem(Translate("5\xb0\xb3 \xb9\xf6\xb8\xae\xb1\xe2"), 8, g_items.m_ids[m_list->GetSel()], 5, 1);  // 5개 버리기
            g_desktop->m_menu.AddItem(Translate("10\xb0\xb3 \xb9\xf6\xb8\xae\xb1\xe2"), 8, g_items.m_ids[m_list->GetSel()], 10, 1);  // 10개 버리기
            g_desktop->m_menu.AddItem(Translate("20\xb0\xb3 \xb9\xf6\xb8\xae\xb1\xe2"), 8, g_items.m_ids[m_list->GetSel()], 20, 1);  // 20개 버리기
            g_desktop->m_menu.AddItem(Translate("50\xb0\xb3 \xb9\xf6\xb8\xae\xb1\xe2"), 8, g_items.m_ids[m_list->GetSel()], 50, 1);  // 50개 버리기
#endif
            g_desktop->m_menu.Open(x + 0xf, y + 0xa, this);
        }
    }
}

void UIItemPane::OnHover()
{
    char bufm[256];
    UIObject* child;
    std::list<UIObject*>::iterator it2 = m_children.begin();
    while (it2 != m_children.end()) {
        child = *it2;
        child->OnHover();
        it2++;
    }
    if (m_list->HasRows()) {
        if (m_list->HasHover()) {
            g_statusBar->Reset();
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate.
            sprintf(bufm, E3_TEXT("\xba\xce\xc7\xc7: %d", "Volume: %d"),  // 부피: %d
                    g_itemTable.GetItem(g_items.m_ids[m_list->GetHover()])->m_supplyVolume);
#else
            sprintf(bufm, Translate("\xba\xce\xc7\xc7: %d"),  // 부피: %d
                    g_itemTable.GetItem(g_items.m_ids[m_list->GetHover()])->m_supplyVolume);
#endif
            g_statusBar->Set(g_itemTable.GetItem(g_items.m_ids[m_list->GetHover()])->m_description.c_str(), bufm);
        } else
            g_statusBar->Reset();
    }
}

void UIItemPane::OnWheel()
{
    m_list->OnWheel();
}

// Codes: 3 a tab was picked (a = category, the last tab 4
// shows category 5), 6 "read" / "use" from the popup or its reply,
// 8 "discard" and its YES reply, 0xC build, 0xE nothing, 0xF refill the
// list, 0x12 read or use without the popup.
void UIItemPane::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    const char* num[5] = { E3_TEXT("\xc8\xb8\xba\xb9", "Recovery"), E3_TEXT("\xc0\xfc\xc5\xf5", "Fight"), E3_TEXT("\xb1\xcd\xc1\xdf\xc7\xb0", "Valued"), E3_TEXT("\xb1\xe2\xc5\xb8", "Etc."), E3_TEXT("\xb8\xf0\xb5\xce\xba\xb8\xb1\xe2", "All") };  // 회복 / 전투 / 귀중품 / 기타 / 모두보기
    RECT rc;
    int i;
    int j;

    switch (code) {
    case 3:
        {
            m_category = (a == 4) ? a + 1 : a;
            Notify(this, 0xf, m_category, 0);
            m_list->Notify(this, 2, 0, 0);
            m_list->Notify(this, 0xd, 0, 0);
            std::list<UIObject*>::iterator it = m_children.begin();
            while (it != m_children.end()) {
                UIObject* child = *it;
                child->Notify(this, 4, 0, 0);
                it++;
            }
            s_itemTop = 0;
        }
        break;
    case 0xe:
        break;
    case 0x12:
        {
            int type = g_itemTable.m_items[a]->m_type;
            if (type == 0xe) {
                if (g_itemTable.m_items[a]->Get(0x1b)) {
                    std::string val = g_itemTable.m_items[a]->m_key;
                    g_desktop->m_message.SetText(val, this, code, a, b);
                    g_desktop->m_message.ShowLarge(this, 0, 0xe6, 0x96);
                    char* buf = 0;
                    CDataFile file;
                    char path[256];
                    strcpy(path, g_basePath);
                    strcat(path, "item\\");
                    SetCurrentDir(path);
                    std::string zone = g_itemTable.m_items[a]->m_key + ".txt";
                    // BUG-RES-009: skip reading the book when the file failed to open.
                    if (!file.Open(zone.c_str(), 0)) {
#if defined(ARC_FAMILY_2001)
                        // The 2001 family uses the English " Open Error";
                        // the Korean text is not in the image.
                        ShowError((zone + " Open Error").c_str());
#else
                        ShowError((zone + E3_TEXT(" \xc6\xc4\xc0\xcf\xbf\xad\xb1\xe2\xbf\xa1\xb7\xaf", " Open Error")).c_str());  //  파일열기에러
#endif
                        break;
                    }
                    // BUG-RES-031, BUG-RES-032: guard oversized/failed book allocation and keep buf so delete[] frees it.
                    int tmp = file.Size();
                    if (tmp < 0 || tmp > 1024 * 1024) {
                        file.Close();
                        break;
                    }
                    buf = new char[tmp + 1];
                    if (!buf) {
                        file.Close();
                        break;
                    }
                    file.Read(buf, tmp);
                    file.Close();
                    buf[tmp] = 0;
                    {
                    std::istrstream aux(buf);
                    while (aux) {
                        char line[1024];
                        aux.getline(line, 0x400);
                        std::string hit = line;
                        g_desktop->m_message.AddLine(hit);
                        // Every <%word%> in the book opens its diary scrap.
                        int count = CountTags(line);
                        for (int i = 0; i < count; i++) {
                            std::string tag = GetTag(line, i);
                            int cur = g_scrapDict.Find(tag);
                            // BUG-DIARY-001: an unknown <%keyword%> gives -1.
                            if (cur >= 0 && g_session.m_scrapDiary[cur] < 1)
                                g_session.SetScrap(cur, 1);
                        }
                    }
                    }
                    // BUG-MEM-001, BUG-RES-032: free the book buffer after the istrstream closes.
                    delete[] buf;
                    buf = 0;
                }
            } else if (type == 7 || type == 8 || type == 0xb) {
                g_session.UseItemPartyToParty(g_session.GetPartySlot(g_curChar->m_charId),
                                              g_session.GetPartySlot(g_curChar->m_charId), a);
                g_session.RemoveItem(a, 1);
                g_items.Build(g_items.m_category, 0);
                Notify(this, 0xf, m_category, 0);
            }
        }
        break;
    case 0xc:
        rc.left = g_uiLeft + 0xa5;
        rc.top = g_uiTop + 0x73;
        rc.right = g_uiLeft + 0x258;
        rc.bottom = g_uiTop + 0x181;
        m_list = new UIListBox;
        m_list->Setup(rc, 2, 0x28, 1, 1);
        s_itemTop = 0;
        AddChild(m_list);
        for (i = 0; i < 5; i++) {
            UIRadioBtn* tab = new UIRadioBtn;
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate (the argument is passed as is).
            tab->Setup(g_uiLeft + i * 0x56 + 0xad, g_uiTop + 0x18c,
                       std::string(num[i]), i, 0);
#else
            tab->Setup(g_uiLeft + i * 0x56 + 0xad, g_uiTop + 0x18c,
                       std::string(Translate(num[i])), i, 0);
#endif
            AddChild(tab);
            if (i == 4)
                tab->Check();
        }
        Notify(this, 0xf, m_category, 0);
        break;
    case 0xf:
        g_items.Build(m_category, 0);
        if (m_list->HasRows()) {
            m_list->Notify(this, 0xe, -1, 0);
            m_list->Clear();
        }
        for (j = 0; j < g_items.m_count; j++) {
            // Books that cannot be read are greyed.
            int grey = 0;
            int cnt = g_itemTable.m_items[g_items.m_ids[j]]->m_type;
            if (cnt == 0xe && g_itemTable.m_items[g_items.m_ids[j]]->Get(0x1b) == 0)
                grey = 1;
#if defined(ARC_RELEASE_JEWEL)
            // The 2001 family passes the name through a local string, as in
            // UIEquipPane::Notify.
            std::string name = g_items.m_names[j];
            m_list->Add(name,
                        std::string(g_itemTable.m_items[g_items.m_ids[j]]->m_sprite.c_str()),
                        g_items.m_counts[j], grey);
#else
            m_list->Add(g_items.m_names[j],
                        std::string(g_itemTable.m_items[g_items.m_ids[j]]->m_sprite.c_str()),
                        g_items.m_counts[j], grey);
#endif
        }
        m_list->ScrollTo(s_itemTop);
        break;
    case 8:
        if (g_desktop->m_message.TakeResult()) {
            g_session.DropItem(a, b);
            s_itemTop = m_list->GetFirst();
            Notify(this, 0xf, m_category, 0);
        } else {
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate.
            g_desktop->m_message.SetText(std::string(E3_TEXT("\xc1\xf8\xc2\xa5 \xb9\xf6\xb8\xae\xbd\xc7 \xb0\xc7\xb0\xa1\xbf\xe4?", "Are you really remove it ?")), this, code, a, b);  // 진짜 버리실 건가요?
#else
            g_desktop->m_message.SetText(std::string(Translate("\xc1\xf8\xc2\xa5 \xb9\xf6\xb8\xae\xbd\xc7 \xb0\xc7\xb0\xa1\xbf\xe4?")), this, code, a, b);  // 진짜 버리실 건가요?
#endif
            g_desktop->m_message.Show(this, 1, 0xe6, 0x96);
        }
        break;
    case 6:
        if (g_desktop->m_message.TakeResult()) {
            // The reply of the book box: nothing to do.
        } else {
            int cnt = g_itemTable.m_items[a]->m_type;
            if (cnt == 0xe) {
                if (g_itemTable.m_items[a]->Get(0x1b)) {
                    std::string val = g_itemTable.m_items[a]->m_key;
                    g_desktop->m_message.SetText(val, this, code, a, b);
                    g_desktop->m_message.ShowLarge(this, 0, 0xe6, 0x96);
                    char* buf = 0;
                    CDataFile file;
                    char path[256];
                    strcpy(path, g_basePath);
                    strcat(path, "item\\");
                    SetCurrentDir(path);
                    std::string zone = g_itemTable.m_items[a]->m_key + ".txt";
                    // BUG-RES-009: skip reading the book when the file failed to open.
                    if (!file.Open(zone.c_str(), 0)) {
#if defined(ARC_FAMILY_2001)
                        // The 2001 family uses the English " Open Error";
                        // the Korean text is not in the image.
                        ShowError((zone + " Open Error").c_str());
#else
                        ShowError((zone + E3_TEXT(" \xc6\xc4\xc0\xcf\xbf\xad\xb1\xe2\xbf\xa1\xb7\xaf", " Open Error")).c_str());  //  파일열기에러
#endif
                        break;
                    }
                    // BUG-RES-031, BUG-RES-032: guard oversized/failed book allocation and keep buf so delete[] frees it.
                    int tmp = file.Size();
                    if (tmp < 0 || tmp > 1024 * 1024) {
                        file.Close();
                        break;
                    }
                    buf = new char[tmp + 1];
                    if (!buf) {
                        file.Close();
                        break;
                    }
                    file.Read(buf, tmp);
                    file.Close();
                    buf[tmp] = 0;
                    {
                    std::istrstream aux(buf);
                    while (aux) {
                        char line[1024];
                        aux.getline(line, 0x400);
                        std::string hit = line;
                        g_desktop->m_message.AddLine(hit);
                        // Every <%word%> in the book opens its diary scrap.
                        int count = CountTags(line);
                        for (int i = 0; i < count; i++) {
                            std::string tag = GetTag(line, i);
                            int cur = g_scrapDict.Find(tag);
                            // BUG-DIARY-001: an unknown <%keyword%> gives -1.
                            if (cur >= 0 && g_session.m_scrapDiary[cur] < 1)
                                g_session.SetScrap(cur, 1);
                        }
                    }
                    }
                    // BUG-MEM-001, BUG-RES-032: free the book buffer after the istrstream closes.
                    delete[] buf;
                    buf = 0;
                }
            } else if (a != -1) {
                if (sender == &g_desktop->m_playerMenu) {
                    // b is the party member picked in the menu.
                    if (cnt == 7 || cnt == 8 || cnt == 0xb) {
                        g_session.UseItemPartyToParty(g_session.GetPartySlot(g_curChar->m_charId), b, a);
                        g_session.RemoveItem(a, 1);
                        g_items.Build(g_items.m_category, 0);
                        s_itemTop = m_list->GetFirst();
                        Notify(this, 0xf, m_category, 0);
                    }
                } else {
                    int x = g_mouse.GetX();
                    int y = g_mouse.GetY();
                    g_desktop->m_playerMenu.Open(x + 0xf, y + 0xa, this);
                    g_desktop->m_playerMenu.SetArgs(code, a);
                }
            }
        }
        break;
    default:
        UIObject::Notify(sender, code, a, b);
        break;
    }
}

// ---------------------------------------------------------------------
// UIEquipPane

UIEquipPane::UIEquipPane()
{
    m_category = 10;
}

void UIEquipPane::Refresh()
{
    Notify(this, 0xf, 10, 0);
}

void UIEquipPane::Draw2d(CRC* rc)
{
    char idx[80];

    DrawBitmap(rc, g_uiLeft + 0x9a, g_uiTop + 4, "UserInterface\\tab3-5.bmp", 1, 0xffffff);
    DrawBitmap(rc, g_uiLeft + 0x9a, g_uiTop + 0x26, "UserInterface\\equip_desk.bmp", 1, 0xffffff);
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->Draw2d(rc);
        it++;
    }
    int items[8];
    items[0] = g_curChar->GetEquip7F0();
    items[1] = g_curChar->GetWeapon();
    items[2] = g_curChar->GetBody();
    items[3] = g_curChar->GetEquip7F4();
    items[4] = g_curChar->GetNeck();
    items[5] = g_curChar->GetShield();
    items[6] = g_curChar->GetAccessory1();
    items[7] = g_curChar->GetAccessory2();
    for (int who = 0; who < 2; who++) {
        for (int row = 0; row < 4; row++) {
            if (m_slot != row + who * 4) {
                DrawBitmap(rc, who * 0x52 + g_uiLeft + 0x104, row * 0x1c + g_uiTop + 0x31,
                           g_itemTable.m_items[items[row + who * 4]]->m_sprite.c_str(), 1, 0xffffff);
#if defined(ARC_FAMILY_2001)
                // The 2001 family uses the item key (+0x04).
                std::string name = g_itemTable.m_items[items[row + who * 4]]->m_key;
#if defined(ARC_RELEASE_E3)
                // E3 2001: the key is replaced by the second
                // name of its diary entry (node +0x20), the English name.
                name = g_itemTable.m_names[g_itemTable.FindNameKey(name)].name2;
#endif
#else
                std::string name = g_itemTable.m_items[items[row + who * 4]]->m_name;
#endif
                if (name.size() > 10 && name[0] != '(')
                    name = CutName(name, 10);
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate (the argument is passed as is).
                rc->DrawStringInv(who * 0xc5 + g_uiLeft + 0xac, row * 0x1c + g_uiTop + 0x33,
                                  name.c_str(), 0, 0xff, 0xff, 0xff);
#else
                rc->DrawStringInv(who * 0xc5 + g_uiLeft + 0xac, row * 0x1c + g_uiTop + 0x33,
                                  Translate(name.c_str()), 0, 0xff, 0xff, 0xff);
#endif
            } else {
                DrawBitmap(rc, who * 0x52 + g_uiLeft + 0x104, row * 0x1c + g_uiTop + 0x31,
                           g_itemTable.m_items[items[row + who * 4]]->m_sprite.c_str(), 1, 0xffffff);
#if defined(ARC_RELEASE_LIMITED)
                // Limited Edition: still the sprintf
                // "&r%s" into idx, but of the item key (+0x04) and without
                // Translate; then the string is made from idx.
                sprintf(idx, "&r%s", g_itemTable.m_items[items[row + who * 4]]->m_key.c_str());
                std::string text = idx;
#elif defined(ARC_FAMILY_2001)
                // Jewel: no Translate and no sprintf. It
                // copies the item key (+0x04) into a string, joins
                // "&r" in front of it, and
                // assigns the result back to the same string,
                // which it then draws.
                std::string text = g_itemTable.m_items[items[row + who * 4]]->m_key;
#if defined(ARC_RELEASE_E3)
                // E3 2001: the English name, as above.
                text = g_itemTable.m_names[g_itemTable.FindNameKey(text)].name2;
#endif
                text = "&r" + text;
#else
                sprintf(idx, "&r%s", Translate(g_itemTable.m_items[items[row + who * 4]]->m_name.c_str()));
                std::string text = idx;
#endif
                rc->DrawString(who * 0xc5 + g_uiLeft + 0xac, row * 0x1c + g_uiTop + 0x33,
                               text.c_str(), 0, 0xff, 0xff, 0xff);
            }
        }
    }
}

void UIEquipPane::Draw3d(CRC* rc)
{
    std::list<UIObject*>::iterator one = m_children.begin();
    while (one != m_children.end()) {
        UIObject* child = *one;
        child->Draw3d(rc);
        one++;
    }
    rc->DrawAct(g_uiLeft + 0x13a, g_uiTop + 0x8a,
                (CActRes*)GetResMgr()->Get(g_curChar->m_actName.c_str()),
                (CSprRes*)GetResMgr()->Get(g_curChar->m_sprName.c_str()),
                0, 0, 1.0f, 0, -1, 1);

    const char* label[6];
    label[0] = "BP";
    label[1] = "ATK";
    label[2] = "DEF";
    label[3] = "SPD";
    label[4] = "MAG";
    label[5] = "CRI";
    const char* mark[3];
    mark[0] = "!";
    mark[1] = "-";
    mark[2] = ".";
    int items[8];
    items[0] = g_curChar->GetEquip7F0();
    items[1] = g_curChar->GetWeapon();
    items[2] = g_curChar->GetBody();
    items[3] = g_curChar->GetEquip7F4();
    items[4] = g_curChar->GetNeck();
    items[5] = g_curChar->GetShield();
    items[6] = g_curChar->GetAccessory1();
    items[7] = g_curChar->GetAccessory2();
    // A tick on the equipment slot that the selected item would go to.
    for (int cur = 0; cur < 2; cur++) {
        for (int row = 0; row < 4; row++) {
            if (m_list->HasSel() && m_list->GetSel() < g_items.m_count
                && g_items.m_ids[m_list->GetSel()] != 0
                && g_itemTable.m_items[items[row + cur * 4]]->m_type
                   == g_itemTable.m_items[g_items.m_ids[m_list->GetSel()]]->m_type)
                rc->DrawSpr(cur * 0x52 + g_uiLeft + 0x104, row * 0x1c + g_uiTop + 0x31,
                            (CSprRes*)GetResMgr()->Get("system\\ok_shop.spr"), 0, -1);
        }
    }

    int ret[6];
    int after[6];
    ret[0] = g_curChar->GetMaxBp();
    ret[1] = g_curChar->GetAttack();
    ret[2] = g_curChar->GetDefense();
    ret[3] = g_curChar->GetSpeed();
    ret[4] = g_curChar->GetMagicPower();
    ret[5] = g_curChar->GetCritical();
    for (int idx = 0; idx < 6; idx++)
        after[idx] = ret[idx];
    if (m_list->HasSel() && m_list->GetSel() < g_items.m_count) {
        CCharRecord tmp(*g_curChar);
        g_session.EquipByType(g_session.GetPartySlot(g_curChar->m_charId),
                              g_items.m_ids[m_list->GetSel()], &tmp);
        after[0] = tmp.GetMaxBp();
        after[1] = tmp.GetAttack();
        after[2] = tmp.GetDefense();
        after[3] = tmp.GetSpeed();
        after[4] = tmp.GetMagicPower();
        after[5] = tmp.GetCritical();
    }
    for (int foe = 0; foe < 6; foe++) {
        DrawFontText(rc, g_uiLeft + 0x1eb, (foe + 4) * 17 + g_uiTop - 2, label[foe], 0);
        DrawFontNumberRight(rc, g_uiLeft + 0x225, (foe + 4) * 17 + g_uiTop - 2, ret[foe], 1);
        if (after[foe] != ret[foe])
            DrawFontNumberRight(rc, g_uiLeft + 0x24f, (foe + 4) * 17 + g_uiTop - 2, after[foe], 0);
        if (after[foe] < ret[foe])
            DrawSystemText(rc, g_uiLeft + 0x22a, (foe + 4) * 17 + g_uiTop - 2, mark[2], 0);
        else if (after[foe] > ret[foe])
            DrawSystemText(rc, g_uiLeft + 0x22a, (foe + 4) * 17 + g_uiTop - 2, mark[0], 0);
    }
}

int UIEquipPane::HitSlot()
{
    int row;
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();
    int num;
    if (x > g_uiLeft + 0xa0 && x < g_uiLeft + 0x11d
        && y > g_uiTop + 0x32 && y < g_uiTop + 0x96) {
        row = y - (g_uiTop + 0x32);
        row = row / 0x19;
        num = row;
    } else if (x > g_uiLeft + 0x154 && x < g_uiLeft + 0x1d1
               && y > g_uiTop + 0x32 && y < g_uiTop + 0x96) {
        row = y - (g_uiTop + 0x32);
        row = row / 0x19;
        num = row + 4;
    } else
        num = -1;
    return num;
}

void UIEquipPane::OnWheel()
{
    m_list->OnWheel();
}

// Codes: 3 a tab was picked (category a + 6), 7 equip item b
// on party slot a, 8 discard and its YES reply, 0xB unequip slot b of
// party slot a, 0xC build, 0xE nothing, 0xF refill the list with
// category a, 0x12 equip (b == 0, a = list row) or unequip (a = slot).
void UIEquipPane::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    RECT idx;
    int items[8];
    int i;
    int j;
    const char* k[5];
    int num;

    items[0] = g_curChar->GetEquip7F0();
    items[1] = g_curChar->GetWeapon();
    items[2] = g_curChar->GetBody();
    items[3] = g_curChar->GetEquip7F4();
    items[4] = g_curChar->GetNeck();
    items[5] = g_curChar->GetShield();
    items[6] = g_curChar->GetAccessory1();
    items[7] = g_curChar->GetAccessory2();
#if defined(ARC_RELEASE_E3)
    // E3 2001 (English demo): English tab names.
    k[0] = "Weapon";
    k[1] = "Defense";
    k[2] = "Access.";
    k[3] = "Etc.";
    k[4] = "All";
#else
    k[0] = "\xb9\xab\xb1\xe2";                     // 무기
    k[1] = "\xb9\xe6\xbe\xee\xb1\xb8";             // 방어구
    k[2] = "\xbe\xc7\xbc\xbc\xbc\xad\xb8\xae";     // 악세서리
    k[3] = "\xb1\xe2\xc5\xb8";                     // 기타
    k[4] = "\xb8\xf0\xb5\xce\xba\xb8\xb1\xe2";     // 모두보기
#endif

    switch (code) {
    case 3:
        {
            m_category = a + 6;
            Notify(this, 0xf, m_category, 0);
            m_list->Notify(this, 2, 0, 0);
            m_list->Notify(this, 0xd, 0, 0);
            std::list<UIObject*>::iterator it = m_children.begin();
            while (it != m_children.end()) {
                UIObject* child = *it;
                child->Notify(this, 4, 0, 0);
                it++;
            }
            s_equipTop = 0;
            Notify(this, 0xf, m_category, 0);
        }
        break;
    case 0xe:
        break;
    case 0x12:
        num = g_session.GetPartySlot(g_curChar->m_charId);
        if (b == 0)
            Notify(this, 7, num, g_items.m_ids[a]);
        else
            Notify(this, 0xb, num, a);
        break;
    case 0xc:
        idx.left = g_uiLeft + 0xa5;
        idx.top = g_uiTop + 0xa5;
        idx.right = g_uiLeft + 0x258;
        idx.bottom = g_uiTop + 0x181;
        m_list = new UIListBox;
        m_list->Setup(idx, 2, 0x28, 1, 1);
        s_equipTop = 0;
        AddChild(m_list);
        for (i = 0; i < 5; i++) {
            UIRadioBtn* tab = new UIRadioBtn;
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate (the argument is passed as is).
            tab->Setup(g_uiLeft + (i * 0x56 + 0xad) + (i == 3 ? 10 : 0), g_uiTop + 0x18c,
                       std::string(k[i]), i, 0);
#else
            tab->Setup(g_uiLeft + (i * 0x56 + 0xad) + (i == 3 ? 10 : 0), g_uiTop + 0x18c,
                       std::string(Translate(k[i])), i, 0);
#endif
            AddChild(tab);
            if (i == 4)
                tab->Check();
        }
        Notify(this, 0xf, m_category, 0);
        break;
    case 0xf:
        g_items.Build(a, 0);
        m_list->Notify(this, 0xe, -1, 0);
        m_list->Clear();
        for (j = 0; j < g_items.m_count; j++) {
            // Items the character cannot wear are greyed.
            int grey = !g_session.CanEquip(g_curChar->m_charId, g_items.m_ids[j]);
#if defined(ARC_RELEASE_JEWEL) || defined(ARC_RELEASE_E3)
            // Jewel: the name is first copied into a local string,
            // passed by copy and freed after the Add.
            // Limited Edition still copies g_items.m_names[j]
            // straight into the argument, as the DVD does.
            std::string name = g_items.m_names[j];
#if defined(ARC_RELEASE_E3)
            // E3 2001: then the English name of its diary entry.
            name = g_itemTable.m_names[g_itemTable.FindNameKey(name)].name2;
#endif
            m_list->Add(name,
                        std::string(g_itemTable.m_items[g_items.m_ids[j]]->m_sprite.c_str()),
                        g_items.m_counts[j], grey);
#else
            m_list->Add(g_items.m_names[j],
                        std::string(g_itemTable.m_items[g_items.m_ids[j]]->m_sprite.c_str()),
                        g_items.m_counts[j], grey);
#endif
        }
        m_list->ScrollTo(s_equipTop);
        break;
    case 7:
        if (g_desktop->m_message.TakeResult()) {
        } else {
            if (!g_session.Equip(a, b)) {
#if defined(ARC_FAMILY_2001)
                // The 2001 family uses the item key (+0x04) and a literal
                // which starts with a space, with no Translate.
#if defined(ARC_RELEASE_E3)
                // E3 2001: an English literal.
                std::string msg = g_itemTable.m_items[b]->m_key + " can't be equipped.";
#else
                std::string msg = g_itemTable.m_items[b]->m_key
                                + " \xc0\xe5\xc2\xf8\xc7\xd2 \xbc\xf6 \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9";
#endif
#else
                std::string msg = g_itemTable.m_items[b]->m_name
                                + Translate("\xc0\xe5\xc2\xf8\xc7\xd2 \xbc\xf6 \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9");  // 장착할 수 없습니다
#endif
                g_desktop->m_message.SetText(msg, this, code, 0, 0);
                g_desktop->m_message.Show(this, 0, 0xe6, 0x96);
            }
            s_equipTop = m_list->GetFirst();
            Notify(this, 0xf, m_category, 0);
        }
        break;
    case 0xb:
        g_session.Unequip(a, b);
        s_equipTop = m_list->GetFirst();
        Notify(this, 0xf, m_category, 0);
        break;
    case 8:
        if (g_desktop->m_message.TakeResult()) {
            // Discarding a worn item takes it off first.
            int slot = g_session.GetPartySlot(g_curChar->m_charId);
            if (m_slot != -1)
                Notify(this, 0xb, slot, m_slot);
            g_session.DropItem(a, b);
            s_equipTop = m_list->GetFirst();
            Notify(this, 0xf, m_category, 0);
        } else {
#if defined(ARC_RELEASE_E3)
            // E3 2001: an English literal (sic).
            g_desktop->m_message.SetText(std::string("Are you really remove it ?"), this, code, a, b);
#elif defined(ARC_FAMILY_2001)
            // The 2001 family does not translate.
            g_desktop->m_message.SetText(std::string("\xc1\xf8\xc2\xa5 \xb9\xf6\xb8\xae\xbd\xc7 \xb0\xc7\xb0\xa1\xbf\xe4?"), this, code, a, b);  // 진짜 버리실 건가요?
#else
            g_desktop->m_message.SetText(std::string(Translate("\xc1\xf8\xc2\xa5 \xb9\xf6\xb8\xae\xbd\xc7 \xb0\xc7\xb0\xa1\xbf\xe4?")), this, code, a, b);  // 진짜 버리실 건가요?
#endif
            g_desktop->m_message.Show(this, 1, 0xe6, 0x96);
        }
        break;
    default:
        UIObject::Notify(sender, code, a, b);
        break;
    }
}

// A click on a worn item flips the tabs to its category; a
// second click on the same slot takes it off (code 0x12).
void UIEquipPane::OnLeftDown()
{
    int items[8];
    int idx;

    items[0] = g_curChar->GetEquip7F0();
    items[1] = g_curChar->GetWeapon();
    items[2] = g_curChar->GetBody();
    items[3] = g_curChar->GetEquip7F4();
    items[4] = g_curChar->GetNeck();
    items[5] = g_curChar->GetShield();
    items[6] = g_curChar->GetAccessory1();
    items[7] = g_curChar->GetAccessory2();
    idx = m_slot;
    m_slot = HitSlot();
    if (m_slot != -1) {
        int type = g_itemTable.m_items[items[m_slot]]->m_type;
        int tab;
        if (type == 0)
            tab = 0;
        else if (type == 1 || type == 2 || type == 3)
            tab = 1;
        else if (type == 5)
            tab = 2;
        else if (type == 4 || type == 6)
            tab = 3;
        int val = g_uiLeft + tab * 0x56 + 0xb4;
        int tmp = g_uiTop + 400;
        std::list<UIObject*>::iterator it = m_children.begin();
        while (it != m_children.end()) {
            UIObject* child = *it;
            child->Notify(this, 0xe, val, tmp);
            it++;
        }
        int res = g_mouse.GetX();
        int y = g_mouse.GetY();
        if (idx == m_slot && res > g_uiLeft + 0x9a && y > g_uiTop + 0x26
            && res < g_uiLeft + 0x21c)
            Notify(this, 0x12, m_slot, 1);
    }
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->OnLeftDown();
        it++;
    }
    if (m_list->HasSel() && !m_list->GetFlag(m_list->GetSel()))
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xbe\xc6\xc0\xcc\xc5\xdb,\xbd\xba\xc5\xb3,\xb8\xc5\xc1\xf7 \xc5\xac\xb8\xaf\xbd\xc3\xb3\xaa\xb4\xc2\xbc\xd2\xb8\xae.wav");
#else
        PlayWave("aaiitm_sskl_mejk klrksinanncwri.wav");
#endif
}

void UIEquipPane::OnLeftUp()
{
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->OnLeftUp();
        it++;
    }
}

// the hovered row's description and bulk on the status bar.
void UIEquipPane::OnHover()
{
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->OnHover();
        it++;
    }
    if (m_list->HasRows()) {
        if (m_list->HasHover()) {
            char buf[256];
            g_statusBar->Reset();
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate.
            sprintf(buf, E3_TEXT("\xba\xce\xc7\xc7: %d", "Volume: %d"),  // 부피: %d
                    g_itemTable.GetItem(g_items.m_ids[m_list->GetHover()])->m_supplyVolume);
#else
            sprintf(buf, Translate("\xba\xce\xc7\xc7: %d"),  // 부피: %d
                    g_itemTable.GetItem(g_items.m_ids[m_list->GetHover()])->m_supplyVolume);
#endif
            g_statusBar->Set(g_itemTable.GetItem(g_items.m_ids[m_list->GetHover()])->m_description.c_str(), buf);
        } else
            g_statusBar->Reset();
    }
}

// On a worn slot: take off (0xB) and, unless it is a book or
// the Bazerald, discard (8); entries for the empty slot ids below 7 are
// greyed. On a list row: equip (7) and the discard counts.
void UIEquipPane::OnRightDown()
{
    int items[8];

    items[0] = g_curChar->GetEquip7F0();
    items[1] = g_curChar->GetWeapon();
    items[2] = g_curChar->GetBody();
    items[3] = g_curChar->GetEquip7F4();
    items[4] = g_curChar->GetNeck();
    items[5] = g_curChar->GetShield();
    items[6] = g_curChar->GetAccessory1();
    items[7] = g_curChar->GetAccessory2();
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();
    m_slot = HitSlot();
    if (m_slot != -1) {
        int type = g_itemTable.m_items[items[m_slot]]->m_type;
        int tab;
        if (type == 0)
            tab = 0;
        else if (type == 1 || type == 2 || type == 3)
            tab = 1;
        else if (type == 5)
            tab = 2;
        else if (type == 4 || type == 6)
            tab = 3;
        int idx = g_uiLeft + tab * 0x56 + 0xb4;
        int tmp = g_uiTop + 400;
        std::list<UIObject*>::iterator foe = m_children.begin();
        while (foe != m_children.end()) {
            UIObject* child = *foe;
            child->Notify(this, 0xe, idx, tmp);
            foe++;
        }
    }
    if (m_slot != -1) {
        int slot = g_session.GetPartySlot(g_curChar->m_charId);
        g_desktop->m_menu.Clear();
#if defined(ARC_FAMILY_2001)
        // The 2001 family does not translate.
        g_desktop->m_menu.AddItem(E3_TEXT("\xc0\xe5\xba\xf1\xc7\xd8\xc1\xa6", "Release"), 0xb, slot, m_slot, items[m_slot] >= 7);  // 장비해제
#else
        g_desktop->m_menu.AddItem(Translate("\xc0\xe5\xba\xf1\xc7\xd8\xc1\xa6"), 0xb, slot, m_slot, items[m_slot] >= 7);  // 장비해제
#endif
        if (g_itemTable.m_items[items[m_slot]]->m_type != 0xe
            && g_itemTable.m_items[items[m_slot]]->m_key != "\xb9\xd9\xc1\xa6\xb6\xf6\xb5\xe5")  // 바제랄드
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate.
            g_desktop->m_menu.AddItem(E3_TEXT("\xb9\xf6\xb8\xae\xb1\xe2", "Drop"), 8, items[m_slot], 1, items[m_slot] >= 7);  // 버리기
#else
            g_desktop->m_menu.AddItem(Translate("\xb9\xf6\xb8\xae\xb1\xe2"), 8, items[m_slot], 1, items[m_slot] >= 7);  // 버리기
#endif
        g_desktop->m_menu.Open(x + 0xf, y + 0xa, this);
    }
    std::list<UIObject*>::iterator foe = m_children.begin();
    while (foe != m_children.end()) {
        UIObject* child = *foe;
        child->OnRightDown();
        foe++;
    }
    if (m_list->HasSel()) {
        int slot = g_session.GetPartySlot(g_curChar->m_charId);
        g_desktop->m_menu.Clear();
#if defined(ARC_FAMILY_2001)
        // The 2001 family does not translate.
        g_desktop->m_menu.AddItem(E3_TEXT("\xc0\xe5\xba\xf1\xc7\xcf\xb1\xe2", "Equip"), 7, slot, g_items.m_ids[m_list->GetSel()], 1);  // 장비하기
#else
        g_desktop->m_menu.AddItem(Translate("\xc0\xe5\xba\xf1\xc7\xcf\xb1\xe2"), 7, slot, g_items.m_ids[m_list->GetSel()], 1);  // 장비하기
#endif
        if (g_itemTable.GetItem(g_items.m_ids[m_list->GetSel()])->m_type != 0xe
            && g_itemTable.GetItem(g_items.m_ids[m_list->GetSel()])->m_key != "\xb9\xd9\xc1\xa6\xb6\xf6\xb5\xe5") {  // 바제랄드
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate.
            g_desktop->m_menu.AddItem(E3_TEXT("1\xb0\xb3 \xb9\xf6\xb8\xae\xb1\xe2", "Remove 1"), 8, g_items.m_ids[m_list->GetSel()], 1, 1);  // 1개 버리기
            g_desktop->m_menu.AddItem(E3_TEXT("5\xb0\xb3 \xb9\xf6\xb8\xae\xb1\xe2", "Remove 5"), 8, g_items.m_ids[m_list->GetSel()], 5, 1);  // 5개 버리기
            g_desktop->m_menu.AddItem(E3_TEXT("10\xb0\xb3 \xb9\xf6\xb8\xae\xb1\xe2", "Remove 10"), 8, g_items.m_ids[m_list->GetSel()], 10, 1);  // 10개 버리기
            g_desktop->m_menu.AddItem(E3_TEXT("20\xb0\xb3 \xb9\xf6\xb8\xae\xb1\xe2", "Remove 20"), 8, g_items.m_ids[m_list->GetSel()], 20, 1);  // 20개 버리기
            g_desktop->m_menu.AddItem(E3_TEXT("50\xb0\xb3 \xb9\xf6\xb8\xae\xb1\xe2", "Remove 50"), 8, g_items.m_ids[m_list->GetSel()], 50, 1);  // 50개 버리기
#else
            g_desktop->m_menu.AddItem(Translate("1\xb0\xb3 \xb9\xf6\xb8\xae\xb1\xe2"), 8, g_items.m_ids[m_list->GetSel()], 1, 1);  // 1개 버리기
            g_desktop->m_menu.AddItem(Translate("5\xb0\xb3 \xb9\xf6\xb8\xae\xb1\xe2"), 8, g_items.m_ids[m_list->GetSel()], 5, 1);  // 5개 버리기
            g_desktop->m_menu.AddItem(Translate("10\xb0\xb3 \xb9\xf6\xb8\xae\xb1\xe2"), 8, g_items.m_ids[m_list->GetSel()], 10, 1);  // 10개 버리기
            g_desktop->m_menu.AddItem(Translate("20\xb0\xb3 \xb9\xf6\xb8\xae\xb1\xe2"), 8, g_items.m_ids[m_list->GetSel()], 20, 1);  // 20개 버리기
            g_desktop->m_menu.AddItem(Translate("50\xb0\xb3 \xb9\xf6\xb8\xae\xb1\xe2"), 8, g_items.m_ids[m_list->GetSel()], 50, 1);  // 50개 버리기
#endif
        }
        g_desktop->m_menu.Open(x + 0xf, y + 0xa, this);
    }
}

// The help texts of the status page: a mouse rectangle relative to the
// pane corner and the two status-bar lines (Translate keys) shown while
// the pointer is inside it.
struct StatusHelp
{
    int x, y, w, h;
    char line1[80];
    char line2[80];
};

// The stats and the equipment slots.
// E3 2001 (31 records with the same boxes): the texts are
// English.
static StatusHelp s_statusHelp[22] = {
    {160, 96, 100, 15, E3_TEXT("\xc7\xf6\xc0\xe7\xc0\xc7 \xb7\xb9\xba\xa7", "Level"), ""}, // 현재의 레벨
    {160, 115, 100, 15, E3_TEXT("\xc7\xf6\xc0\xe7\xc0\xc7 \xb0\xe6\xc7\xe8\xc4\xa1\xbf\xcd \xb4\xd9\xc0\xbd \xb7\xb9\xba\xa7\xb7\xce \xbf\xc3\xb6\xf3\xb0\xa1\xb1\xe2 \xc0\xa7\xc7\xd8 \xc7\xca\xbf\xe4\xc7\xd1 \xb0\xe6\xc7\xe8\xc4\xa1", "Current Level and Needed skill to next level"), ""}, // 현재의 경험치와 다음 레벨로 올라가기 위해 필요한 경험치
    {160, 135, 170, 25, E3_TEXT("\xc7\xf6\xc0\xe7\xb9\xe8\xb8\xae\xbe\xee\xb7\xae / \xb9\xe8\xb8\xae\xbe\xee\xb7\xae\xc0\xc7 \xc3\xd6\xb4\xeb\xc4\xa1", "Barrier Point / Max"), ""}, // 현재배리어량 / 배리어량의 최대치
    {160, 170, 170, 25, E3_TEXT("\xc7\xf6\xc0\xe7\xc3\xbc\xb7\xc2\xb7\xae / \xc3\xbc\xb7\xc2\xc0\xc7 \xc3\xd6\xb4\xeb\xc4\xa1", "Physical strength / Max"), ""}, // 현재체력량 / 체력의 최대치
    {160, 211, 65, 15, E3_TEXT("\xbf\xcf\xb7\xc2", "Muscle"), ""}, // 완력
    {160, 228, 65, 15, E3_TEXT("\xb8\xcb\xc1\xfd", "Defense"), ""}, // 맷집
    {160, 245, 65, 15, E3_TEXT("\xc1\xf6\xb7\xc2", "Intelligence"), ""}, // 지력
    {160, 262, 65, 15, E3_TEXT("\xb9\xce\xc3\xb8\xbc\xba", "Agility"), ""}, // 민첩성
    {160, 279, 65, 15, E3_TEXT("\xbf\xee", "Lucky"), ""}, // 운
    {325, 211, 65, 12, E3_TEXT("\xb0\xf8\xb0\xdd\xb7\xc2", "Striking"), E3_TEXT("\xb1\xe2\xba\xbb\xc0\xfb\xc0\xce \xbf\xcf\xb7\xc2\xbf\xa1 \xc0\xe5\xc2\xf8\xc7\xd1 \xbe\xc6\xc0\xcc\xc5\xdb\xbf\xa1 \xc0\xc7\xc7\xd8 \xb0\xa1\xb0\xa8\xb5\xc8 \xbc\xf6\xc4\xa1", "Muscle + Item Point")}, // 공격력 / 기본적인 완력에 장착한 아이템에 의해 가감된 수치
    {325, 228, 65, 15, E3_TEXT("\xb9\xe6\xbe\xee\xb7\xc2", "Defense"), E3_TEXT("\xb1\xe2\xba\xbb\xc0\xfb\xc0\xce \xb8\xcb\xc1\xfd\xbf\xa1 \xc0\xe5\xc2\xf8\xc7\xd1 \xbe\xc6\xc0\xcc\xc5\xdb\xbf\xa1 \xc0\xc7\xc7\xd8 \xb0\xa1\xb0\xa8\xb5\xc8 \xbc\xf6\xc4\xa1", "Defense + Item Point")}, // 방어력 / 기본적인 맷집에 장착한 아이템에 의해 가감된 수치
    {325, 245, 65, 15, E3_TEXT("\xb8\xb6\xb7\xc2", "Magic"), E3_TEXT("\xb1\xe2\xba\xbb\xc0\xfb\xc0\xce \xc1\xf6\xb7\xc2\xbf\xa1 \xc0\xe5\xc2\xf8\xc7\xd1 \xbe\xc6\xc0\xcc\xc5\xdb\xbf\xa1 \xc0\xc7\xc7\xd8 \xb0\xa1\xb0\xa8\xb5\xc8 \xbc\xf6\xc4\xa1", "Intelligence + Item Point")}, // 마력 / 기본적인 지력에 장착한 아이템에 의해 가감된 수치
    {325, 262, 65, 15, E3_TEXT("\xbd\xba\xc7\xc7\xb5\xe5", "Speed"), E3_TEXT("\xb1\xe2\xba\xbb\xc0\xfb\xc0\xce \xb9\xce\xc3\xb8\xbc\xba\xbf\xa1 \xc0\xe5\xc2\xf8\xc7\xd1 \xbe\xc6\xc0\xcc\xc5\xdb\xbf\xa1 \xc0\xc7\xc7\xd8 \xb0\xa1\xb0\xa8\xb5\xc8 \xbc\xf6\xc4\xa1", "Agility + Item Point")}, // 스피드 / 기본적인 민첩성에 장착한 아이템에 의해 가감된 수치
    {325, 279, 65, 15, E3_TEXT("\xc5\xa9\xb8\xae\xc6\xbc\xc4\xc3 \xc8\xae\xb7\xfc", "Critical"), E3_TEXT("\xb1\xe2\xba\xbb\xc0\xfb\xc0\xce \xbf\xee\xbf\xa1 \xc0\xe5\xc2\xf8\xc7\xd1 \xbe\xc6\xc0\xcc\xc5\xdb\xbf\xa1 \xc0\xc7\xc7\xd8 \xb0\xa1\xb0\xa8\xb5\xc8 \xbc\xf6\xc4\xa1", "Lucky + Item Point")}, // 크리티컬 확률 / 기본적인 운에 장착한 아이템에 의해 가감된 수치
    {160, 315, 115, 22, E3_TEXT("\xb8\xd3\xb8\xae\xba\xce\xba\xd0\xbf\xa1 \xc0\xe5\xc2\xf8\xc7\xcf\xb4\xc2 \xc7\xef\xb8\xe4\xb7\xf9\xc0\xc7 \xbe\xc6\xc0\xcc\xc5\xdb", "Helmets"), E3_TEXT("\xc1\xd6\xb7\xce \xb9\xe6\xbe\xee\xb7\xc2\xbf\xa1 \xbf\xb5\xc7\xe2\xc0\xbb \xb3\xa2\xc4\xa3\xb4\xd9", "Affect Defense Level")}, // 머리부분에 장착하는 헬멧류의 아이템 / 주로 방어력에 영향을 끼친다
    {160, 343, 115, 22, E3_TEXT("\xbc\xd5\xbf\xa1 \xc0\xe5\xc2\xf8\xc7\xcf\xb4\xc2 \xb9\xab\xb1\xe2\xb7\xf9\xc0\xc7 \xbe\xc6\xc0\xcc\xc5\xdb", "Arm Weapons"), E3_TEXT("\xc1\xd6\xb7\xce \xb0\xf8\xb0\xdd\xb7\xc2\xbf\xa1 \xbf\xb5\xc7\xe2\xc0\xbb \xb3\xa2\xc4\xa3\xb4\xd9", "Affect Strength")}, // 손에 장착하는 무기류의 아이템 / 주로 공격력에 영향을 끼친다
    {160, 371, 115, 22, E3_TEXT("\xc0\xd4\xb0\xed \xc0\xd6\xb4\xc2 \xb0\xa9\xbf\xca\xb7\xf9\xc0\xc7 \xbe\xc6\xc0\xcc\xc5\xdb", "Armors"), E3_TEXT("\xc1\xd6\xb7\xce \xb9\xe6\xbe\xee\xb7\xc2\xbf\xa1 \xbf\xb5\xc7\xe2\xc0\xbb \xb3\xa2\xc4\xa3\xb4\xd9", "Affect Defense Level")}, // 입고 있는 갑옷류의 아이템 / 주로 방어력에 영향을 끼친다
    {160, 399, 115, 22, E3_TEXT("\xbd\xc5\xb0\xed \xc0\xd6\xb4\xc2 \xbd\xc5\xb9\xdf\xb7\xf9\xc0\xc7 \xbe\xc6\xc0\xcc\xc5\xdb", "Shoes"), E3_TEXT("\xc1\xd6\xb7\xce \xbd\xba\xc7\xc7\xb5\xe5\xbf\xa1 \xbf\xb5\xc7\xe2\xc0\xbb \xb3\xa2\xc4\xa3\xb4\xd9", "Affect Speed")}, // 신고 있는 신발류의 아이템 / 주로 스피드에 영향을 끼친다
    {325, 315, 115, 22, E3_TEXT("\xb8\xf1\xbf\xa1 \xb0\xc5\xb4\xc2 \xbe\xc7\xbc\xbc\xbb\xe7\xb8\xae\xb7\xf9\xc0\xc7 \xbe\xc6\xc0\xcc\xc5\xdb", "Necklaces"), E3_TEXT("\xb4\xd9\xbe\xe7\xc7\xd1 \xc8\xbf\xb0\xfa\xb0\xa1 \xc0\xd6\xb4\xd9", "Have various effects")}, // 목에 거는 악세사리류의 아이템 / 다양한 효과가 있다
    {325, 343, 115, 22, E3_TEXT("\xbc\xd5\xbf\xa1 \xc1\xe3\xb0\xed \xc0\xd6\xb4\xc2 \xb9\xe6\xc6\xd0\xb7\xf9\xc0\xc7 \xbe\xc6\xc0\xcc\xc5\xdb", "Shields"), E3_TEXT("\xc1\xd6\xb7\xce\xb9\xe6\xbe\xee\xb7\xc2\xbf\xa1 \xbf\xb5\xc7\xe2\xc0\xbb \xb3\xa2\xc4\xa3\xb4\xd9", "Affect Defense Level")}, // 손에 쥐고 있는 방패류의 아이템 / 주로방어력에 영향을 끼친다
    {325, 371, 115, 22, E3_TEXT("\xbe\xc7\xbc\xbc\xbb\xe7\xb8\xae\xb7\xf9\xc0\xc7 \xbe\xc6\xc0\xcc\xc5\xdb", "Accessories"), E3_TEXT("\xb4\xd9\xbe\xe7\xc7\xd1 \xc8\xbf\xb0\xfa\xb0\xa1 \xc0\xd6\xb4\xd9", "Have various effects")}, // 악세사리류의 아이템 / 다양한 효과가 있다
    {325, 399, 115, 22, E3_TEXT("\xbe\xc7\xbc\xbc\xbb\xe7\xb8\xae\xb7\xf9\xc0\xc7 \xbe\xc6\xc0\xcc\xc5\xdb", "Accessories"), E3_TEXT("\xb4\xd9\xbe\xe7\xc7\xd1 \xc8\xbf\xb0\xfa\xb0\xa1 \xc0\xd6\xb4\xd9", "Have various effects")}, // 악세사리류의 아이템 / 다양한 효과가 있다
};

// Sizz's magic points.
static StatusHelp s_sizzHelp[3] = {
    {340, 125, 100, 20, E3_TEXT("\xc8\xad \xb8\xc5\xc1\xf7\xc6\xf7\xc0\xce\xc6\xae (Fire) \xc0\xc7 \xc7\xf6\xc0\xe7\xbc\xf6\xc4\xa1/\xc3\xd6\xb4\xeb\xc4\xa1", "Fire Magic Point / Max"), ""}, // 화 매직포인트 (Fire) 의 현재수치/최대치
    {340, 150, 100, 20, E3_TEXT("\xc7\xb3 \xb8\xc5\xc1\xf7\xc6\xf7\xc0\xce\xc6\xae (Wind) \xc0\xc7 \xc7\xf6\xc0\xe7\xbc\xf6\xc4\xa1/\xc3\xd6\xb4\xeb\xc4\xa1", "Wind Magic Point / Max"), ""}, // 풍 매직포인트 (Wind) 의 현재수치/최대치
    {340, 175, 100, 20, E3_TEXT("\xc1\xf6 \xb8\xc5\xc1\xf7\xc6\xf7\xc0\xce\xc6\xae (Earth) \xc0\xc7 \xc7\xf6\xc0\xe7\xbc\xf6\xc4\xa1/\xc3\xd6\xb4\xeb\xc4\xa1", "Earth Magic Point / Max"), ""}, // 지 매직포인트 (Earth) 의 현재수치/최대치
};

// Ai's magic points.
static StatusHelp s_aiHelp[3] = {
    {340, 125, 100, 20, E3_TEXT("\xc8\xad \xb8\xc5\xc1\xf7\xc6\xf7\xc0\xce\xc6\xae (Fire) \xc0\xc7 \xc7\xf6\xc0\xe7\xbc\xf6\xc4\xa1/\xc3\xd6\xb4\xeb\xc4\xa1", "Fire Magic Point / Max"), ""}, // 화 매직포인트 (Fire) 의 현재수치/최대치
    {340, 150, 100, 20, E3_TEXT("\xbc\xf6 \xb8\xc5\xc1\xf7\xc6\xf7\xc0\xce\xc6\xae (Water) \xc0\xc7 \xc7\xf6\xc0\xe7\xbc\xf6\xc4\xa1/\xc3\xd6\xb4\xeb\xc4\xa1", "Water Magic Point / Max"), ""}, // 수 매직포인트 (Water) 의 현재수치/최대치
    {340, 175, 100, 20, E3_TEXT("\xc1\xf6 \xb8\xc5\xc1\xf7\xc6\xf7\xc0\xce\xc6\xae (Earth) \xc0\xc7 \xc7\xf6\xc0\xe7\xbc\xf6\xc4\xa1/\xc3\xd6\xb4\xeb\xc4\xa1", "Earth Magic Point / Max"), ""}, // 지 매직포인트 (Earth) 의 현재수치/최대치
};

// Everyone else's skill points.
static StatusHelp s_spHelp[3] = {
    {340, 125, 100, 20, E3_TEXT("\xc1\xf6\xc0\xfb\xbd\xba\xc5\xb3\xc6\xf7\xc0\xce\xc6\xae (I.S.P) \xc0\xc7 \xc7\xf6\xc0\xe7\xbc\xf6\xc4\xa1/\xc3\xd6\xb4\xeb\xc4\xa1", "Intelligence Skill Point / Max"), ""}, // 지적스킬포인트 (I.S.P) 의 현재수치/최대치
    {340, 150, 100, 20, E3_TEXT("\xb0\xa8\xbc\xba\xc0\xfb\xbd\xba\xc5\xb3\xc6\xf7\xc0\xce\xc6\xae (E.S.P) \xc0\xc7 \xc7\xf6\xc0\xe7\xbc\xf6\xc4\xa1/\xc3\xd6\xb4\xeb\xc4\xa1", "Emotional Skill Point / Max"), ""}, // 감성적스킬포인트 (E.S.P) 의 현재수치/최대치
    {340, 175, 100, 20, E3_TEXT("\xc0\xb0\xc3\xbc\xc0\xfb\xbd\xba\xc5\xb3\xc6\xf7\xc0\xce\xc6\xae (P.S.P) \xc0\xc7 \xc7\xf6\xc0\xe7\xbc\xf6\xc4\xa1/\xc3\xd6\xb4\xeb\xc4\xa1", "Physical Skil Point / Max"), ""}, // 육체적스킬포인트 (P.S.P) 의 현재수치/최대치
};


// ---------------------------------------------------------------------
// UIStatusPane

UIStatusPane::UIStatusPane()
{
}

// nothing to refresh.
void UIStatusPane::Refresh()
{
}

// the character's desk picture, the tab strip, and the eight
// equipped items (icon and name; long names are cut to 10 bytes unless
// they start with '(').
void UIStatusPane::Draw2d(CRC* rc)
{
    char buf[80];

    sprintf(buf, "UserInterface\\%s_desk.bmp", g_curChar->m_engName.c_str());
    DrawBitmap(rc, g_uiLeft + 0x9a, g_uiTop + 0x26, buf, 1, 0xffffff);
    DrawBitmap(rc, g_uiLeft + 0x9a, g_uiTop + 4, "UserInterface\\tab1-5.bmp", 1, 0xffffff);
    sprintf(buf, "%s", g_itemTable.m_items[g_curChar->GetEquip7F0()]->m_sprite.c_str());
    DrawBitmap(rc, g_uiLeft + 0xf8, g_uiTop + 0x13a, buf, 1, 0xffffff);
    sprintf(buf, "%s", g_itemTable.m_items[g_curChar->GetWeapon()]->m_sprite.c_str());
    DrawBitmap(rc, g_uiLeft + 0xf8, g_uiTop + 0x156, buf, 1, 0xffffff);
    sprintf(buf, "%s", g_itemTable.m_items[g_curChar->GetBody()]->m_sprite.c_str());
    DrawBitmap(rc, g_uiLeft + 0xf8, g_uiTop + 0x172, buf, 1, 0xffffff);
    sprintf(buf, "%s", g_itemTable.m_items[g_curChar->GetEquip7F4()]->m_sprite.c_str());
    DrawBitmap(rc, g_uiLeft + 0xf8, g_uiTop + 0x18e, buf, 1, 0xffffff);
    sprintf(buf, "%s", g_itemTable.m_items[g_curChar->GetNeck()]->m_sprite.c_str());
    DrawBitmap(rc, g_uiLeft + 0x14a, g_uiTop + 0x13a, buf, 1, 0xffffff);
    sprintf(buf, "%s", g_itemTable.m_items[g_curChar->GetShield()]->m_sprite.c_str());
    DrawBitmap(rc, g_uiLeft + 0x14a, g_uiTop + 0x156, buf, 1, 0xffffff);
    sprintf(buf, "%s", g_itemTable.m_items[g_curChar->GetAccessory1()]->m_sprite.c_str());
    DrawBitmap(rc, g_uiLeft + 0x14a, g_uiTop + 0x172, buf, 1, 0xffffff);
    sprintf(buf, "%s", g_itemTable.m_items[g_curChar->GetAccessory2()]->m_sprite.c_str());
    DrawBitmap(rc, g_uiLeft + 0x14a, g_uiTop + 0x18e, buf, 1, 0xffffff);
#if defined(ARC_FAMILY_2001)
    // The 2001 family: the eight names are the
    // item keys (+0x04); its ITM has no m_name.
    std::string name = g_itemTable.m_items[g_curChar->GetEquip7F0()]->m_key;
#else
    std::string name = g_itemTable.m_items[g_curChar->GetEquip7F0()]->m_name;
#endif
    if (name.size() > 10 && name[0] != '(')
        name = CutName(name, 10);
    rc->DrawStringInv(g_uiLeft + 0xa0, g_uiTop + 0x13c, name.c_str(), 0, 0xff, 0xff, 0xff);
#if defined(ARC_FAMILY_2001)
    name = g_itemTable.m_items[g_curChar->GetWeapon()]->m_key;
#else
    name = g_itemTable.m_items[g_curChar->GetWeapon()]->m_name;
#endif
    if (name.size() > 10 && name[0] != '(')
        name = CutName(name, 10);
    rc->DrawStringInv(g_uiLeft + 0xa0, g_uiTop + 0x158, name.c_str(), 0, 0xff, 0xff, 0xff);
#if defined(ARC_FAMILY_2001)
    name = g_itemTable.m_items[g_curChar->GetBody()]->m_key;
#else
    name = g_itemTable.m_items[g_curChar->GetBody()]->m_name;
#endif
    if (name.size() > 10 && name[0] != '(')
        name = CutName(name, 10);
    rc->DrawStringInv(g_uiLeft + 0xa0, g_uiTop + 0x174, name.c_str(), 0, 0xff, 0xff, 0xff);
#if defined(ARC_FAMILY_2001)
    name = g_itemTable.m_items[g_curChar->GetEquip7F4()]->m_key;
#else
    name = g_itemTable.m_items[g_curChar->GetEquip7F4()]->m_name;
#endif
    if (name.size() > 10 && name[0] != '(')
        name = CutName(name, 10);
    rc->DrawStringInv(g_uiLeft + 0xa0, g_uiTop + 0x190, name.c_str(), 0, 0xff, 0xff, 0xff);
#if defined(ARC_FAMILY_2001)
    name = g_itemTable.m_items[g_curChar->GetNeck()]->m_key;
#else
    name = g_itemTable.m_items[g_curChar->GetNeck()]->m_name;
#endif
    if (name.size() > 10 && name[0] != '(')
        name = CutName(name, 10);
    rc->DrawStringInv(g_uiLeft + 0x165, g_uiTop + 0x13c, name.c_str(), 0, 0xff, 0xff, 0xff);
#if defined(ARC_FAMILY_2001)
    name = g_itemTable.m_items[g_curChar->GetShield()]->m_key;
#else
    name = g_itemTable.m_items[g_curChar->GetShield()]->m_name;
#endif
    if (name.size() > 10 && name[0] != '(')
        name = CutName(name, 10);
    rc->DrawStringInv(g_uiLeft + 0x165, g_uiTop + 0x158, name.c_str(), 0, 0xff, 0xff, 0xff);
#if defined(ARC_FAMILY_2001)
    name = g_itemTable.m_items[g_curChar->GetAccessory1()]->m_key;
#else
    name = g_itemTable.m_items[g_curChar->GetAccessory1()]->m_name;
#endif
    if (name.size() > 10 && name[0] != '(')
        name = CutName(name, 10);
    rc->DrawStringInv(g_uiLeft + 0x165, g_uiTop + 0x174, name.c_str(), 0, 0xff, 0xff, 0xff);
#if defined(ARC_FAMILY_2001)
    name = g_itemTable.m_items[g_curChar->GetAccessory2()]->m_key;
#else
    name = g_itemTable.m_items[g_curChar->GetAccessory2()]->m_name;
#endif
    if (name.size() > 10 && name[0] != '(')
        name = CutName(name, 10);
#if defined(ARC_FAMILY_2001)
    // The 2001 family does not translate (the argument is passed as is).
    rc->DrawStringInv(g_uiLeft + 0x165, g_uiTop + 0x190, name.c_str(), 0, 0xff, 0xff, 0xff);
#else
    rc->DrawStringInv(g_uiLeft + 0x165, g_uiTop + 0x190, Translate(name.c_str()), 0, 0xff, 0xff, 0xff);
#endif
}

// the largest of the five base stats, the scale of the first chart
float MaxBaseStat()
{
    int best = 0;
    if (g_curChar->GetBase1() > best)
        best = g_curChar->GetBase1();
    if (g_curChar->GetBase2() > best)
        best = g_curChar->GetBase2();
    if (g_curChar->GetBase3() > best)
        best = g_curChar->GetBase3();
    if (g_curChar->GetBase4() > best)
        best = g_curChar->GetBase4();
    if (g_curChar->GetBase5() > best)
        best = g_curChar->GetBase5();
    return (float)best;
}

// the largest of the five final stats, the scale of the second chart
float MaxStat()
{
    int best = 0;
    if (g_curChar->GetAttack() > best)
        best = g_curChar->GetAttack();
    if (g_curChar->GetDefense() > best)
        best = g_curChar->GetDefense();
    if (g_curChar->GetMagicPower() > best)
        best = g_curChar->GetMagicPower();
    if (g_curChar->GetSpeed() > best)
        best = g_curChar->GetSpeed();
    if (g_curChar->GetCritical() > best)
        best = g_curChar->GetCritical();
    return (float)best;
}

// the status page: level, experience, the barrier, hit and
// skill-point bars, the ten stats, and a pentagon chart of the final
// stats with the base stats drawn over it.
// Status-pane pentagon centre and radius. Non-COMDAT on the DVD: they sit
// in ui_pane's own const section right after its plane triple
// (297, 253, 44), before the first vtable, and only Draw3d reads them.
static const float kStatusCx = 297.0f;
static const float kStatusCy = 253.0f;
static const float kStatusRadius = 44.0f;

void UIStatusPane::Draw3d(CRC* rc)
{
    char zone[256];
    DrawFontText(rc, g_uiLeft + 0xa0, g_uiTop + 0x6c, "Level", 0);
    DrawFontNumber(rc, g_uiLeft + 0xd0, g_uiTop + 0x6c, g_curChar->m_level, 0);
    DrawFontText(rc, g_uiLeft + 0xa0, g_uiTop + 0x7e, "Exp", 0);
    int pow = 0;
    int two;
    for (two = 0; two < g_curChar->m_level; two++)
        pow += g_session.m_expTable[two];
    sprintf(zone, "%d    Next  %d", g_curChar->GetExp(), pow);
    DrawFontText(rc, g_uiLeft + 0xd0, g_uiTop + 0x7e, zone, 0);

    float max = (float)g_curChar->GetMaxBp();
    float cur = (float)g_curChar->m_mp;
    float foe;
    if (max == 0)
        foe = 0;
    else
        foe = 142 - 142 * cur / max;
    DrawFontText(rc, g_uiLeft + 0xa0, g_uiTop + 0x90, "Barrier Point", 0);
    sprintf(zone, "%d/%d", g_curChar->m_mp, g_curChar->GetMaxBp());
    DrawFontTextRight(rc, g_uiLeft + 0x140, g_uiTop + 0x90, zone, 0);
    rc->DrawSpr(g_uiLeft + 0xc6, g_uiTop + 0x96,
                (CSprRes*)GetResMgr()->Get("system/status.spr"), 0, -1);
    RECT r;
    r.top = g_uiTop + 0x97;
    r.bottom = g_uiTop + 0x99;
    r.left = (int)(g_uiLeft + 0x155 - foe);
    r.right = g_uiLeft + 0x155;
    rc->FillRect(&r, 0xff000000, 0xff000000);

    max = (float)g_curChar->m_maxHp;
    cur = (float)g_curChar->m_hp;
    if (max == 0)
        foe = 0;
    else
        foe = 142 - 142 * cur / max;
    DrawFontText(rc, g_uiLeft + 0xa0, g_uiTop + 0xb4, "Hit Point", 0);
    sprintf(zone, "%d/%d", g_curChar->m_hp, g_curChar->m_maxHp);
    DrawFontTextRight(rc, g_uiLeft + 0x140, g_uiTop + 0xb4, zone, 0);
    rc->DrawSpr(g_uiLeft + 0xc6, g_uiTop + 0xba,
                (CSprRes*)GetResMgr()->Get("system/status.spr"), 1, -1);
    r.top = g_uiTop + 0xbb;
    r.bottom = g_uiTop + 0xbd;
    r.left = (int)(g_uiLeft + 0x155 - foe);
    r.right = g_uiLeft + 0x155;
    rc->FillRect(&r, 0xff000000, 0xff000000);

    std::string idx = g_curChar->m_engName;
    std::string tmp, num, l3;
    g_session.GetSpLabels(idx, tmp, num, l3);
    DrawFontText(rc, g_uiLeft + 0x15b, g_uiTop + 0x90, tmp.c_str(), 0);
    rc->DrawSpr(g_uiLeft + 0x184, g_uiTop + 0x7a,
                (CSprRes*)GetResMgr()->Get("system/status.spr"), 2, -1);
    sprintf(zone, "%d/%d", g_curChar->m_sp1, g_curChar->m_maxSp1);
    DrawFontTextRight(rc, g_uiLeft + 0x1d1, g_uiTop + 0x90, zone, 0);
    if (g_curChar->m_maxSp1 != g_curChar->m_sp1)
        rc->DrawAct(g_uiLeft + 0x191, g_uiTop + 0x8b,
                    (CActRes*)GetResMgr()->Get("system/battle.act"),
                    (CSprRes*)GetResMgr()->Get("system/battle.spr"), 5,
                    (int)((float)(g_curChar->m_maxSp1 - g_curChar->m_sp1) / g_curChar->m_maxSp1 * 22),
                    1.0f, 0, -1, 1);
    DrawFontText(rc, g_uiLeft + 0x15b, g_uiTop + 0xa8, num.c_str(), 0);
    rc->DrawSpr(g_uiLeft + 0x184, g_uiTop + 0x92,
                (CSprRes*)GetResMgr()->Get("system/status.spr"), 3, -1);
    sprintf(zone, "%d/%d", g_curChar->m_sp2, g_curChar->m_maxSp2);
    DrawFontTextRight(rc, g_uiLeft + 0x1d1, g_uiTop + 0xa8, zone, 0);
    if (g_curChar->m_maxSp2 != g_curChar->m_sp2)
        rc->DrawAct(g_uiLeft + 0x191, g_uiTop + 0xa3,
                    (CActRes*)GetResMgr()->Get("system/battle.act"),
                    (CSprRes*)GetResMgr()->Get("system/battle.spr"), 5,
                    (int)((float)(g_curChar->m_maxSp2 - g_curChar->m_sp2) / g_curChar->m_maxSp2 * 22),
                    1.0f, 0, -1, 1);
    DrawFontText(rc, g_uiLeft + 0x15b, g_uiTop + 0xc0, l3.c_str(), 0);
    rc->DrawSpr(g_uiLeft + 0x184, g_uiTop + 0xaa,
                (CSprRes*)GetResMgr()->Get("system/status.spr"), 4, -1);
    sprintf(zone, "%d/%d", g_curChar->m_sp3, g_curChar->m_maxSp3);
    DrawFontTextRight(rc, g_uiLeft + 0x1d1, g_uiTop + 0xc0, zone, 0);
    if (g_curChar->m_maxSp3 != g_curChar->m_sp3)
        rc->DrawAct(g_uiLeft + 0x191, g_uiTop + 0xbb,
                    (CActRes*)GetResMgr()->Get("system/battle.act"),
                    (CSprRes*)GetResMgr()->Get("system/battle.spr"), 5,
                    (int)((float)(g_curChar->m_maxSp3 - g_curChar->m_sp3) / g_curChar->m_maxSp3 * 22),
                    1.0f, 0, -1, 1);

    DrawFontText(rc, g_uiLeft + 0xa0, g_uiTop + 0xdd, "STR", 0);
    DrawFontNumberRight(rc, g_uiLeft + 0xe0, g_uiTop + 0xdd, g_curChar->GetBase1(), 0);
    DrawFontText(rc, g_uiLeft + 0xa0, g_uiTop + 0xef, "VIT", 0);
    DrawFontNumberRight(rc, g_uiLeft + 0xe0, g_uiTop + 0xef, g_curChar->GetBase2(), 0);
    DrawFontText(rc, g_uiLeft + 0xa0, g_uiTop + 0x101, "INT", 0);
    DrawFontNumberRight(rc, g_uiLeft + 0xe0, g_uiTop + 0x101, g_curChar->GetBase3(), 0);
    DrawFontText(rc, g_uiLeft + 0xa0, g_uiTop + 0x113, "AGI", 0);
    DrawFontNumberRight(rc, g_uiLeft + 0xe0, g_uiTop + 0x113, g_curChar->GetBase4(), 0);
    DrawFontText(rc, g_uiLeft + 0xa0, g_uiTop + 0x125, "LUK", 0);
    DrawFontNumberRight(rc, g_uiLeft + 0xe0, g_uiTop + 0x125, g_curChar->GetBase5(), 0);
    DrawFontText(rc, g_uiLeft + 0x170, g_uiTop + 0xdd, "ATK", 0);
    DrawFontNumberRight(rc, g_uiLeft + 0x1b0, g_uiTop + 0xdd, g_curChar->GetAttack(), 0);
    DrawFontText(rc, g_uiLeft + 0x170, g_uiTop + 0xef, "DEF", 0);
    DrawFontNumberRight(rc, g_uiLeft + 0x1b0, g_uiTop + 0xef, g_curChar->GetDefense(), 0);
    DrawFontText(rc, g_uiLeft + 0x170, g_uiTop + 0x101, "MAG", 0);
    DrawFontNumberRight(rc, g_uiLeft + 0x1b0, g_uiTop + 0x101, g_curChar->GetMagicPower(), 0);
    DrawFontText(rc, g_uiLeft + 0x170, g_uiTop + 0x113, "SPD", 0);
    DrawFontNumberRight(rc, g_uiLeft + 0x1b0, g_uiTop + 0x113, g_curChar->GetSpeed(), 0);
    DrawFontText(rc, g_uiLeft + 0x170, g_uiTop + 0x125, "CRI", 0);
    DrawFontNumberRight(rc, g_uiLeft + 0x1b0, g_uiTop + 0x125, g_curChar->GetCritical(), 0);

    CScreenVertex lo[3];
    lo[0].sz = 0;
    lo[0].rhw = 1.0f;
    lo[0].tu = 0;
    lo[0].tv = 0;
    lo[1].sz = 0;
    lo[1].rhw = 1.0f;
    lo[1].tu = 0;
    lo[1].tv = 0;
    lo[2].sz = 0;
    lo[2].rhw = 1.0f;
    lo[2].tu = 0;
    lo[2].tv = 0;
    lo[0].sx = g_uiLeft + kStatusCx;
    lo[0].sy = g_uiTop + kStatusCy;
    float heal = std::max(MaxBaseStat(), MaxStat());
    float aux[5];
    aux[0] = g_curChar->GetAttack() / heal;
    aux[1] = g_curChar->GetDefense() / heal;
    aux[2] = g_curChar->GetMagicPower() / heal;
    aux[3] = g_curChar->GetSpeed() / heal;
    aux[4] = g_curChar->GetCritical() / heal;
    lo[0].color = 0xffd8e0e8;
    lo[1].color = 0xffd8e0e8;
    lo[2].color = 0xffd8e0e8;
    int k;
    for (k = 0; k < 5; k++) {
        float r1 = kStatusRadius * aux[k];
        float r2;
        if (k < 4)
            r2 = kStatusRadius * aux[k + 1];
        else
            r2 = kStatusRadius * aux[0];
        lo[1].sx = (float)(g_uiLeft + kStatusCx + r1 * cos(DegToRad(k * 72.0f - 90.0f)));
        lo[1].sy = (float)(g_uiTop + kStatusCy + r1 * sin(DegToRad(k * 72.0f - 90.0f)));
        lo[2].sx = (float)(g_uiLeft + kStatusCx + r2 * cos(DegToRad((k + 1) * 72.0f - 90.0f)));
        lo[2].sy = (float)(g_uiTop + kStatusCy + r2 * sin(DegToRad((k + 1) * 72.0f - 90.0f)));
        rc->FillTriangle(lo);
    }

    aux[0] = g_curChar->GetBase1() / heal;
    aux[1] = g_curChar->GetBase2() / heal;
    aux[2] = g_curChar->GetBase3() / heal;
    aux[3] = g_curChar->GetBase4() / heal;
    aux[4] = g_curChar->GetBase5() / heal;
    lo[0].color = 0xffb0b8d8;
    lo[1].color = 0xffb0b8d8;
    lo[2].color = 0xffb0b8d8;
    for (k = 0; k < 5; k++) {
        float s1 = kStatusRadius * aux[k];
        float s2;
        if (k < 4)
            s2 = kStatusRadius * aux[k + 1];
        else
            s2 = kStatusRadius * aux[0];
        lo[1].sx = (float)(g_uiLeft + kStatusCx + s1 * cos(DegToRad(k * 72.0f - 90.0f)));
        lo[1].sy = (float)(g_uiTop + kStatusCy + s1 * sin(DegToRad(k * 72.0f - 90.0f)));
        lo[2].sx = (float)(g_uiLeft + kStatusCx + s2 * cos(DegToRad((k + 1) * 72.0f - 90.0f)));
        lo[2].sy = (float)(g_uiTop + kStatusCy + s2 * sin(DegToRad((k + 1) * 72.0f - 90.0f)));
        rc->FillTriangle(lo);
    }
}

// clicks do nothing on the status page.
void UIStatusPane::OnLeftDown()
{
}

// show the help text of the rectangle under the pointer in the
// status bar; the three pool rows depend on who is shown.
void UIStatusPane::OnHover()
{
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();
    g_statusBar->Reset();
    int i;
    for (i = 0; i < sizeof(s_statusHelp) / sizeof(s_statusHelp[0]); i++) {
        StatusHelp* h = &s_statusHelp[i];
        if (x > h->x + g_uiLeft && x < h->x + g_uiLeft + h->w &&
            y > h->y + g_uiTop && y < h->y + g_uiTop + h->h) {
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate (the argument is passed as is).
            g_statusBar->Set(h->line1, h->line2);
#else
            g_statusBar->Set(Translate(h->line1), Translate(h->line2));
#endif
            break;
        }
    }
    if (g_curChar->m_engName == "sizz" || g_curChar->m_engName == "sizz2") {
        int j;
        for (j = 0; j < sizeof(s_sizzHelp) / sizeof(s_sizzHelp[0]); j++) {
            StatusHelp* a = &s_sizzHelp[j];
            if (x > a->x + g_uiLeft && x < a->x + g_uiLeft + a->w &&
                y > a->y + g_uiTop && y < a->y + g_uiTop + a->h) {
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate (the argument is passed as is).
                g_statusBar->Set(a->line1, a->line2);
#else
                g_statusBar->Set(Translate(a->line1), Translate(a->line2));
#endif
                break;
            }
        }
    } else if (g_curChar->m_engName == "ai") {
        int j;
        for (j = 0; j < sizeof(s_aiHelp) / sizeof(s_aiHelp[0]); j++) {
            StatusHelp* a = &s_aiHelp[j];
            if (x > a->x + g_uiLeft && x < a->x + g_uiLeft + a->w &&
                y > a->y + g_uiTop && y < a->y + g_uiTop + a->h) {
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate (the argument is passed as is).
                g_statusBar->Set(a->line1, a->line2);
#else
                g_statusBar->Set(Translate(a->line1), Translate(a->line2));
#endif
                break;
            }
        }
    } else {
        int j;
        for (j = 0; j < sizeof(s_spHelp) / sizeof(s_spHelp[0]); j++) {
            StatusHelp* a = &s_spHelp[j];
            if (x > a->x + g_uiLeft && x < a->x + g_uiLeft + a->w &&
                y > a->y + g_uiTop && y < a->y + g_uiTop + a->h) {
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate (the argument is passed as is).
                g_statusBar->Set(a->line1, a->line2);
#else
                g_statusBar->Set(Translate(a->line1), Translate(a->line2));
#endif
                break;
            }
        }
    }
}

// ---------------------------------------------------------------------
// UIMagicPane

// The row clicked last on the magic page; a second click on it opens the
// popup menu.
static int s_magicLastSel = -1;                 // 00679510

UIMagicPane::UIMagicPane()
{
    m_category = 0;
}

void UIMagicPane::Refresh()
{
    Notify(this, 0xf, 0, 0);
}

// Draw2d and Draw3d are the item page's code with the magic bitmaps.
void UIMagicPane::Draw2d(CRC* rc)
{
    char buf[80];
    char name[80];

    DrawBitmap(rc, g_uiLeft + 0x9a, g_uiTop + 4, "UserInterface\\tab4-5.bmp", 1, 0xffffff);
    DrawBitmap(rc, g_uiLeft + 0x9a, g_uiTop + 0x26, "UserInterface\\magic_desk.bmp", 1, 0xffffff);
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->Draw2d(rc);
        it++;
    }
#if defined(ARC_RELEASE_E3)
    // E3 2001 (English demo): the English name (+0x10) and an English
    // literal, "%s's status".
    sprintf(buf, "%s's status", g_curChar->m_engName.c_str());
#elif defined(ARC_FAMILY_2001)
    // The 2001 family does not translate and does not copy into `name`: the name's
    // c_str() goes straight to sprintf.
    sprintf(buf, "%s\xc0\xc7 \xbb\xf3\xc5\xc2", g_curChar->m_name.c_str());  // %s의 상태
#else
    strcpy(name, Translate(g_curChar->m_name.c_str()));
    sprintf(buf, Translate("%s\xc0\xc7 \xbb\xf3\xc5\xc2"), name);  // %s의 상태
#endif
    rc->DrawStringInv(g_uiLeft + 0x15e - strlen(buf) * 9, g_uiTop + 0x35, buf, 0, 0xff, 0xff, 0xff);
}

void UIMagicPane::Draw3d(CRC* rc)
{
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->Draw3d(rc);
        it++;
    }

    int zone = g_curChar->m_status;
    int n = 0;
    int i;
    for (i = 0; i < 8; i++) {
        if (zone & 1) {
            int frame;
            if (i >= 3)
                frame = i - 2;
            else
                frame = 0;
            if (frame == 0)
                n = 0;
            rc->DrawSpr(g_uiLeft + n * 30 + 0xa8, g_uiTop + 0x49,
                        (CSprRes*)GetResMgr()->Get("system/abnormal.spr"), frame, -1);
            n++;
        }
        zone >>= 1;
    }

    float max = (float)g_curChar->GetMaxBp();
    float tgt = (float)g_curChar->m_mp;
    float foe;
    if (max == 0)
        foe = 0;
    else
        foe = 142 - 142 * tgt / max;
    char buf[80];
    DrawFontText(rc, g_uiLeft + 0x168, g_uiTop + 0x41, "Barrier Point", 0);
    sprintf(buf, "%d/%d", g_curChar->m_mp, g_curChar->GetMaxBp());
    DrawFontTextRight(rc, g_uiLeft + 0x1f4, g_uiTop + 0x41, buf, 0);
    rc->DrawSpr(g_uiLeft + 0x168, g_uiTop + 0x42,
                (CSprRes*)GetResMgr()->Get("system/status.spr"), 0, -1);
    RECT r;
    r.top = g_uiTop + 0x43;
    r.bottom = g_uiTop + 0x45;
    r.left = (int)(g_uiLeft + 0x1f7 - foe);
    r.right = g_uiLeft + 0x1f7;
    rc->FillRect(&r, 0xff000000, 0xff000000);

    max = (float)g_curChar->m_maxHp;
    tgt = (float)g_curChar->m_hp;
    if (max == 0)
        foe = 0;
    else
        foe = 142 - 142 * tgt / max;
    DrawFontText(rc, g_uiLeft + 0x168, g_uiTop + 0x5b, "Hit Point", 0);
    sprintf(buf, "%d/%d", g_curChar->m_hp, g_curChar->m_maxHp);
    DrawFontTextRight(rc, g_uiLeft + 0x1f4, g_uiTop + 0x5b, buf, 0);
    rc->DrawSpr(g_uiLeft + 0x168, g_uiTop + 0x5c,
                (CSprRes*)GetResMgr()->Get("system/status.spr"), 1, -1);
    r.top = g_uiTop + 0x5d;
    r.bottom = g_uiTop + 0x5f;
    r.left = (int)(g_uiLeft + 0x1f7 - foe);
    r.right = g_uiLeft + 0x1f7;
    rc->FillRect(&r, 0xff000000, 0xff000000);

    std::string idx = g_curChar->m_engName;
    std::string tmp, num, l3;
    g_session.GetSpLabels(idx, tmp, num, l3);
    DrawFontText(rc, g_uiLeft + 0x201, g_uiTop + 0x41, tmp.c_str(), 0);
    sprintf(buf, "%d/%d", g_curChar->m_sp1, g_curChar->m_maxSp1);
    DrawFontTextRight(rc, g_uiLeft + 0x258, g_uiTop + 0x41, buf, 0);
    DrawFontText(rc, g_uiLeft + 0x1fe, g_uiTop + 0x51, num.c_str(), 0);
    sprintf(buf, "%d/%d", g_curChar->m_sp2, g_curChar->m_maxSp2);
    DrawFontTextRight(rc, g_uiLeft + 0x258, g_uiTop + 0x51, buf, 0);
    DrawFontText(rc, g_uiLeft + 0x1fe, g_uiTop + 0x61, l3.c_str(), 0);
    sprintf(buf, "%d/%d", g_curChar->m_sp3, g_curChar->m_maxSp3);
    DrawFontTextRight(rc, g_uiLeft + 0x258, g_uiTop + 0x61, buf, 0);
}

void UIMagicPane::OnLeftDown()
{
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->OnLeftDown();
        it++;
    }
    if (m_list->HasSel()) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xbe\xc6\xc0\xcc\xc5\xdb,\xbd\xba\xc5\xb3,\xb8\xc5\xc1\xf7 \xc5\xac\xb8\xaf\xbd\xc3\xb3\xaa\xb4\xc2\xbc\xd2\xb8\xae.wav");
#else
        PlayWave("aaiitm_sskl_mejk klrksinanncwri.wav");
#endif
        int x = g_mouse.GetX();
        int y = g_mouse.GetY();
        if (s_magicLastSel == m_list->GetSel() && x > g_uiLeft + 0x9a
            && y > g_uiTop + 0x26 && x < g_uiLeft + 0x21c) {
            int mx = g_mouse.GetX();
            int my = g_mouse.GetY();
            g_desktop->m_menu.Clear();
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate.
            g_desktop->m_menu.AddItem(E3_TEXT("\xb8\xb6\xb9\xfd \xbb\xe7\xbf\xeb", "Use Magic"), 0x22, g_spells.m_ids[m_list->GetSel()], 1, 1);  // 마법 사용
#else
            g_desktop->m_menu.AddItem(Translate("\xb8\xb6\xb9\xfd \xbb\xe7\xbf\xeb"), 0x22, g_spells.m_ids[m_list->GetSel()], 1, 1);  // 마법 사용
#endif
            g_desktop->m_menu.Open(mx + 0xf, my + 0xa, this);
        } else
            s_magicLastSel = m_list->GetSel();
    }
}

void UIMagicPane::OnRightDown()
{
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();
    std::list<UIObject*>::iterator foe = m_children.begin();
    while (foe != m_children.end()) {
        UIObject* child = *foe;
        child->OnRightDown();
        foe++;
    }
    if (m_list->HasSel()) {
        g_desktop->m_menu.Clear();
#if defined(ARC_FAMILY_2001)
        // The 2001 family does not translate.
        g_desktop->m_menu.AddItem(E3_TEXT("\xb8\xb6\xb9\xfd \xbb\xe7\xbf\xeb", "Use Magic"), 0x22, g_spells.m_ids[m_list->GetSel()], 1, 1);  // 마법 사용
#else
        g_desktop->m_menu.AddItem(Translate("\xb8\xb6\xb9\xfd \xbb\xe7\xbf\xeb"), 0x22, g_spells.m_ids[m_list->GetSel()], 1, 1);  // 마법 사용
#endif
        g_desktop->m_menu.Open(x + 0xf, y + 0xa, this);
    }
}

void UIMagicPane::OnHover()
{
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->OnHover();
        it++;
    }
    if (m_list->HasRows()) {
        if (m_list->HasHover()) {
            g_statusBar->Reset();
            g_statusBar->Set(g_magicTable.GetMagicTypeInfo(g_spells.m_ids[m_list->GetHover()])->desc.c_str(), s_magicHelp2);
        } else
            g_statusBar->Reset();
    }
}

void UIMagicPane::OnWheel()
{
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->OnWheel();
        it++;
    }
}

// Codes: 3 a tab was picked (a = element), 0xC build, 0xE
// nothing, 0xF refill the list (only for a magic user), 0x22 "use magic"
// from the popup (a = spell) and the player menu's reply (b = target).
void UIMagicPane::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    RECT rc;
    int i;
    int k;
    const char* num[5] = { E3_TEXT("\xfb\xfd\xb0\xe8\xbf\xad", "\xfb\xfd:Fire"), E3_TEXT("\xe2\xa9\xb0\xe8\xbf\xad", "\xe2\xa9:Water"), E3_TEXT("\xf9\xa6\xb0\xe8\xbf\xad", "\xf9\xa6:Wind"), E3_TEXT("\xf2\xa2\xb0\xe8\xbf\xad", "\xf2\xa2:Earth"), E3_TEXT("\xb8\xf0\xb5\xce\xba\xb8\xb1\xe2", "All") };  // 火계열 / 水계열 / 風계열 / 地계열 / 모두보기

    switch (code) {
    case 3:
        {
            m_category = a;
            Notify(this, 0xf, m_category, 0);
            m_list->Notify(this, 2, 0, 0);
            m_list->Notify(this, 0xd, 0, 0);
            std::list<UIObject*>::iterator it = m_children.begin();
            while (it != m_children.end()) {
                UIObject* child = *it;
                child->Notify(this, 4, 0, 0);
                it++;
            }
            Notify(this, 0xf, m_category, 0);
        }
        break;
    case 0xe:
        break;
    case 0xc:
        m_category = 4;
        rc.left = g_uiLeft + 0xa5;
        rc.top = g_uiTop + 0x73;
        rc.right = g_uiLeft + 0x258;
        rc.bottom = g_uiTop + 0x181;
        m_list = new UIMagicBox;
        m_list->Setup(rc, 1, 0, 1, 0);
        AddChild(m_list);
        for (i = 0; i < 5; i++) {
            UIRadioBtn* tab = new UIRadioBtn;
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate (the argument is passed as is).
            tab->Setup(g_uiLeft + i * 0x56 + 0xad, g_uiTop + 0x18c,
                       std::string(num[i]), i, 0);
#else
            tab->Setup(g_uiLeft + i * 0x56 + 0xad, g_uiTop + 0x18c,
                       std::string(Translate(num[i])), i, 0);
#endif
            AddChild(tab);
            if (i == m_category)
                tab->Check();
        }
        Notify(this, 0xf, m_category, 0);
        break;
    case 0xf:
        if (g_curChar->m_usesMagic != 1)
            break;
        g_spells.Build(m_category, g_session.GetPartySlot(g_curChar->m_charId));
        if (m_list->HasRows()) {
            m_list->Notify(this, 0xe, -1, 0);
            m_list->Clear();
        }
        for (k = 0; k < g_spells.m_count; k++) {
            // Spells that only work in battle are greyed.
            int cur;
            if (g_magicTable.GetMagicTypeInfo(g_spells.m_ids[k])->useType == 0)
                cur = 0;
            else
                cur = 1;
            char name[80];
            sprintf(name, "%s", g_magicTable.GetMagicTypeInfo(g_spells.m_ids[k])->name.c_str());
            m_list->Add(std::string(name), cur,
                        g_magicTable.GetMagicTypeInfo(g_spells.m_ids[k])->costWater,
                        g_magicTable.GetMagicTypeInfo(g_spells.m_ids[k])->costEarth,
                        g_magicTable.GetMagicTypeInfo(g_spells.m_ids[k])->costFire,
                        g_magicTable.GetMagicTypeInfo(g_spells.m_ids[k])->costWind);
        }
        break;
    case 0x22:
        if (a != -1) {
            if (sender == &g_desktop->m_playerMenu) {
                int why = 0;
                // BUG-UI-010: a is the chosen spell, b is the target's row.
                if (g_session.CanCast(g_session.GetPartySlot(g_curChar->m_charId), a, &why)) {
                    g_session.PayMagicCost(g_session.GetPartySlot(g_curChar->m_charId), a);
                    g_session.SupportMagic(g_session.GetPartySlot(g_curChar->m_charId), 1, b, 1, a);
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                    PlayWave("\xb8\xb6\xb9\xfd\xbb\xe7\xbf\xeb(\xb4\xd9\xc0\xcc\xbe\xee\xb8\xae).wav");
#else
                    PlayWave("mabpsayo(daiieeri).wav");
#endif
                } else {
                    if (why == 0)
#if defined(ARC_FAMILY_2001)
                        // The 2001 family does not translate.
                        g_desktop->m_message.SetText(std::string(E3_TEXT("\xb8\xc5\xc1\xf7\xc6\xf7\xc0\xce\xc6\xae\xb0\xa1 \xba\xce\xc1\xb7\xc7\xd5\xb4\xcf\xb4\xd9", "Need Magic Point")), this, code, 0, 0);  // 매직포인트가 부족합니다
#else
                        g_desktop->m_message.SetText(std::string(Translate("\xb8\xc5\xc1\xf7\xc6\xf7\xc0\xce\xc6\xae\xb0\xa1 \xba\xce\xc1\xb7\xc7\xd5\xb4\xcf\xb4\xd9")), this, code, 0, 0);  // 매직포인트가 부족합니다
#endif
                    else if (why == 1)
#if defined(ARC_FAMILY_2001)
                        // The 2001 family does not translate.
                        g_desktop->m_message.SetText(std::string(E3_TEXT("\xb5\xf0\xbd\xba\xb8\xbb\xc0\xcc \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9", "Need Dismal")), this, code, 0, 0);  // 디스말이 없습니다
#else
                        g_desktop->m_message.SetText(std::string(Translate("\xb5\xf0\xbd\xba\xb8\xbb\xc0\xcc \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9")), this, code, 0, 0);  // 디스말이 없습니다
#endif
                    else if (why == 2)
#if defined(ARC_FAMILY_2001)
                        // The 2001 family does not translate.
                        g_desktop->m_message.SetText(std::string(E3_TEXT("\xc5\xa9\xb7\xce\xb3\xaa\xc0\xd3\xc0\xcc \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9", "Need Cronaim")), this, code, 0, 0);  // 크로나임이 없습니다
#else
                        g_desktop->m_message.SetText(std::string(Translate("\xc5\xa9\xb7\xce\xb3\xaa\xc0\xd3\xc0\xcc \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9")), this, code, 0, 0);  // 크로나임이 없습니다
#endif
                    else if (why == 3)
#if defined(ARC_FAMILY_2001)
                        // The 2001 family does not translate.
                        g_desktop->m_message.SetText(std::string(E3_TEXT("\xc8\xd6\xbf\xbb\xc0\xcc \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9", "Need Whiele")), this, code, 0, 0);  // 휘옐이 없습니다
#else
                        g_desktop->m_message.SetText(std::string(Translate("\xc8\xd6\xbf\xbb\xc0\xcc \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9")), this, code, 0, 0);  // 휘옐이 없습니다
#endif
                    else
#if defined(ARC_FAMILY_2001)
                        // The 2001 family does not translate.
                        g_desktop->m_message.SetText(std::string(E3_TEXT("\xc7\xf9\xb7\xc2 \xb8\xb6\xb9\xfd\xc0\xd4\xb4\xcf\xb4\xd9", "It's a Cooperation Magic")), this, code, 0, 0);  // 협력 마법입니다
#else
                        g_desktop->m_message.SetText(std::string(Translate("\xc7\xf9\xb7\xc2 \xb8\xb6\xb9\xfd\xc0\xd4\xb4\xcf\xb4\xd9")), this, code, 0, 0);  // 협력 마법입니다
#endif
                    g_desktop->m_message.Show(this, 0, 0xe6, 0x96);
                }
            } else {
                int x = g_mouse.GetX();
                int y = g_mouse.GetY();
                g_desktop->m_playerMenu.Open(x + 0xf, y + 0xa, this);
                g_desktop->m_playerMenu.SetArgs(code, a);
            }
        }
        break;
    default:
        UIObject::Notify(sender, code, a, b);
        break;
    }
}

// ---------------------------------------------------------------------
// UISkillPane

// The row clicked last on the skill page; a second click on it opens the
// popup menu.
static int s_skillLastSel = -1;                 // 00679514

UISkillPane::UISkillPane()
{
    m_category = 0;
}

void UISkillPane::Refresh()
{
    Notify(this, 0xf, 0, 0);
}

// Draw2d and Draw3d are the item page's code with the skill bitmaps.
void UISkillPane::Draw2d(CRC* rc)
{
    char buf[80];
    char name[80];

    DrawBitmap(rc, g_uiLeft + 0x9a, g_uiTop + 4, "UserInterface\\tab5-5.bmp", 1, 0xffffff);
    DrawBitmap(rc, g_uiLeft + 0x9a, g_uiTop + 0x26, "UserInterface\\skill_desk.bmp", 1, 0xffffff);
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->Draw2d(rc);
        it++;
    }
#if defined(ARC_RELEASE_E3)
    // E3 2001 (English demo): the English name (+0x10) and an English
    // literal, "%s's status".
    sprintf(buf, "%s's status", g_curChar->m_engName.c_str());
#elif defined(ARC_FAMILY_2001)
    // The 2001 family does not translate and does not copy into `name`: the name's
    // c_str() goes straight to sprintf.
    sprintf(buf, "%s\xc0\xc7 \xbb\xf3\xc5\xc2", g_curChar->m_name.c_str());  // %s의 상태
#else
    strcpy(name, Translate(g_curChar->m_name.c_str()));
    sprintf(buf, Translate("%s\xc0\xc7 \xbb\xf3\xc5\xc2"), name);  // %s의 상태
#endif
    rc->DrawStringInv(g_uiLeft + 0x15e - strlen(buf) * 9, g_uiTop + 0x35, buf, 0, 0xff, 0xff, 0xff);
}

void UISkillPane::Draw3d(CRC* rc)
{
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->Draw3d(rc);
        it++;
    }

    int zone = g_curChar->m_status;
    int n = 0;
    int i;
    for (i = 0; i < 8; i++) {
        if (zone & 1) {
            int frame;
            if (i >= 3)
                frame = i - 2;
            else
                frame = 0;
            if (frame == 0)
                n = 0;
            rc->DrawSpr(g_uiLeft + n * 30 + 0xa8, g_uiTop + 0x49,
                        (CSprRes*)GetResMgr()->Get("system/abnormal.spr"), frame, -1);
            n++;
        }
        zone >>= 1;
    }

    float max = (float)g_curChar->GetMaxBp();
    float tgt = (float)g_curChar->m_mp;
    float foe;
    if (max == 0)
        foe = 0;
    else
        foe = 142 - 142 * tgt / max;
    char buf[80];
    DrawFontText(rc, g_uiLeft + 0x168, g_uiTop + 0x41, "Barrier Point", 0);
    sprintf(buf, "%d/%d", g_curChar->m_mp, g_curChar->GetMaxBp());
    DrawFontTextRight(rc, g_uiLeft + 0x1f4, g_uiTop + 0x41, buf, 0);
    rc->DrawSpr(g_uiLeft + 0x168, g_uiTop + 0x42,
                (CSprRes*)GetResMgr()->Get("system/status.spr"), 0, -1);
    RECT r;
    r.top = g_uiTop + 0x43;
    r.bottom = g_uiTop + 0x45;
    r.left = (int)(g_uiLeft + 0x1f7 - foe);
    r.right = g_uiLeft + 0x1f7;
    rc->FillRect(&r, 0xff000000, 0xff000000);

    max = (float)g_curChar->m_maxHp;
    tgt = (float)g_curChar->m_hp;
    if (max == 0)
        foe = 0;
    else
        foe = 142 - 142 * tgt / max;
    DrawFontText(rc, g_uiLeft + 0x168, g_uiTop + 0x5b, "Hit Point", 0);
    sprintf(buf, "%d/%d", g_curChar->m_hp, g_curChar->m_maxHp);
    DrawFontTextRight(rc, g_uiLeft + 0x1f4, g_uiTop + 0x5b, buf, 0);
    rc->DrawSpr(g_uiLeft + 0x168, g_uiTop + 0x5c,
                (CSprRes*)GetResMgr()->Get("system/status.spr"), 1, -1);
    r.top = g_uiTop + 0x5d;
    r.bottom = g_uiTop + 0x5f;
    r.left = (int)(g_uiLeft + 0x1f7 - foe);
    r.right = g_uiLeft + 0x1f7;
    rc->FillRect(&r, 0xff000000, 0xff000000);

    std::string idx = g_curChar->m_engName;
    std::string tmp, num, l3;
    g_session.GetSpLabels(idx, tmp, num, l3);
    DrawFontText(rc, g_uiLeft + 0x201, g_uiTop + 0x41, tmp.c_str(), 0);
    sprintf(buf, "%d/%d", g_curChar->m_sp1, g_curChar->m_maxSp1);
    DrawFontTextRight(rc, g_uiLeft + 0x258, g_uiTop + 0x41, buf, 0);
    DrawFontText(rc, g_uiLeft + 0x1fe, g_uiTop + 0x51, num.c_str(), 0);
    sprintf(buf, "%d/%d", g_curChar->m_sp2, g_curChar->m_maxSp2);
    DrawFontTextRight(rc, g_uiLeft + 0x258, g_uiTop + 0x51, buf, 0);
    DrawFontText(rc, g_uiLeft + 0x1fe, g_uiTop + 0x61, l3.c_str(), 0);
    sprintf(buf, "%d/%d", g_curChar->m_sp3, g_curChar->m_maxSp3);
    DrawFontTextRight(rc, g_uiLeft + 0x258, g_uiTop + 0x61, buf, 0);
}

void UISkillPane::OnLeftDown()
{
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->OnLeftDown();
        it++;
    }
    if (m_list->HasSel()) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xbe\xc6\xc0\xcc\xc5\xdb,\xbd\xba\xc5\xb3,\xb8\xc5\xc1\xf7 \xc5\xac\xb8\xaf\xbd\xc3\xb3\xaa\xb4\xc2\xbc\xd2\xb8\xae.wav");
#else
        PlayWave("aaiitm_sskl_mejk klrksinanncwri.wav");
#endif
        int x = g_mouse.GetX();
        int y = g_mouse.GetY();
        if (s_skillLastSel == m_list->GetSel() && x > g_uiLeft + 0x9a
            && y > g_uiTop + 0x26 && x < g_uiLeft + 0x21c) {
            int mx = g_mouse.GetX();
            int my = g_mouse.GetY();
            g_desktop->m_menu.Clear();
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate.
            g_desktop->m_menu.AddItem(E3_TEXT("\xb1\xe2\xbc\xfa \xbb\xe7\xbf\xeb", "Use Skill"), 0x23, g_skillList.m_ids[m_list->GetSel()], 1, 1);  // 기술 사용
#else
            g_desktop->m_menu.AddItem(Translate("\xb1\xe2\xbc\xfa \xbb\xe7\xbf\xeb"), 0x23, g_skillList.m_ids[m_list->GetSel()], 1, 1);  // 기술 사용
#endif
            g_desktop->m_menu.Open(mx + 0xf, my + 0xa, this);
        } else
            s_skillLastSel = m_list->GetSel();
    }
}

void UISkillPane::OnRightDown()
{
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();
    std::list<UIObject*>::iterator foe = m_children.begin();
    while (foe != m_children.end()) {
        UIObject* child = *foe;
        child->OnRightDown();
        foe++;
    }
    if (m_list->HasSel()) {
        g_desktop->m_menu.Clear();
#if defined(ARC_FAMILY_2001)
        // The 2001 family does not translate.
        g_desktop->m_menu.AddItem(E3_TEXT("\xb1\xe2\xbc\xfa \xbb\xe7\xbf\xeb", "Use Skill"), 0x23, g_skillList.m_ids[m_list->GetSel()], 1, 1);  // 기술 사용
#else
        g_desktop->m_menu.AddItem(Translate("\xb1\xe2\xbc\xfa \xbb\xe7\xbf\xeb"), 0x23, g_skillList.m_ids[m_list->GetSel()], 1, 1);  // 기술 사용
#endif
        g_desktop->m_menu.Open(x + 0xf, y + 0xa, this);
    }
}

void UISkillPane::OnHover()
{
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->OnHover();
        it++;
    }
    if (m_list->HasRows()) {
        if (m_list->HasHover()) {
            g_statusBar->Reset();
            g_statusBar->Set(g_skillTable.GetSkillTypeInfo(g_skillList.m_ids[m_list->GetHover()])->desc.c_str(), s_skillHelp2);
        } else
            g_statusBar->Reset();
    }
}

void UISkillPane::OnWheel()
{
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->OnWheel();
        it++;
    }
}

// Codes: 3 a tab was picked (a = pool), 0xC build, 0xE
// nothing, 0xF refill the list (only for a skill user), 0x23 "use skill"
// from the popup (a = skill) and the player menu's reply (b = target).
void UISkillPane::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    const char* num[4] = { E3_TEXT("I.S.P.\xb0\xe8\xbf\xad", "I.S.P."), E3_TEXT("E.S.P.\xb0\xe8\xbf\xad", "E.S.P."), E3_TEXT("P.S.P.\xb0\xe8\xbf\xad", "P.S.P."), E3_TEXT("\xb8\xf0\xb5\xce\xba\xb8\xb1\xe2", "All") };  // I.S.P.계열 / E.S.P.계열 / P.S.P.계열 / 모두보기
    RECT rc;
    int i;
    int k;

    switch (code) {
    case 3:
        {
            m_category = a;
            Notify(this, 0xf, m_category, 0);
            m_list->Notify(this, 2, 0, 0);
            m_list->Notify(this, 0xd, 0, 0);
            std::list<UIObject*>::iterator it = m_children.begin();
            while (it != m_children.end()) {
                UIObject* child = *it;
                child->Notify(this, 4, 0, 0);
                it++;
            }
            Notify(this, 0xf, m_category, 0);
        }
        break;
    case 0xe:
        break;
    case 0xc:
        m_category = 3;
        rc.left = g_uiLeft + 0xa5;
        rc.top = g_uiTop + 0x73;
        rc.right = g_uiLeft + 0x258;
        rc.bottom = g_uiTop + 0x181;
        m_list = new UISkillBox;
        m_list->Setup(rc, 1, 0, 1, 0);
        AddChild(m_list);
        for (i = 0; i < 4; i++) {
            UIRadioBtn* tab = new UIRadioBtn;
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate (the argument is passed as is).
            tab->Setup(g_uiLeft + i * 0x72 + 0xad, g_uiTop + 0x18c,
                       std::string(num[i]), i, 0);
#else
            tab->Setup(g_uiLeft + i * 0x72 + 0xad, g_uiTop + 0x18c,
                       std::string(Translate(num[i])), i, 0);
#endif
            AddChild(tab);
            if (i == 3)
                tab->Check();
        }
        Notify(this, 0xf, m_category, 0);
        break;
    case 0xf:
        if (g_curChar->m_usesMagic != 0)
            break;
        g_skillList.Build(m_category, g_session.GetPartySlot(g_curChar->m_charId));
        if (m_list->HasRows()) {
            m_list->Notify(this, 0xe, -1, 0);
            m_list->Clear();
        }
        for (k = 0; k < g_skillList.m_count; k++) {
            // Only the cure skills can be used outside battle.
            int cur;
            if (g_skillTable.GetSkillTypeInfo(g_skillList.m_ids[k])->useType == 0)
                cur = 0;
            else {
                switch (g_skillList.m_ids[k]) {
                case 0x71:
                case 0x74:
                case 0x75:
                case 0x76:
                case 0x77:
                case 0x79:
                case 0x7b:
                    cur = 1;
                    break;
                default:
                    cur = 0;
                    break;
                }
            }
            char name[80];
            sprintf(name, "%s", g_skillTable.GetSkillTypeInfo(g_skillList.m_ids[k])->name.c_str());
            m_list->Add(std::string(name), cur,
                        g_skillTable.GetSkillTypeInfo(g_skillList.m_ids[k])->cost[0],
                        g_skillTable.GetSkillTypeInfo(g_skillList.m_ids[k])->cost[1],
                        g_skillTable.GetSkillTypeInfo(g_skillList.m_ids[k])->cost[2]);
        }
        break;
    case 0x23:
        if (a != -1) {
            if (sender == &g_desktop->m_playerMenu) {
                // BUG-UI-010: a is the chosen skill, b is the target's row.
                if (g_session.CanUseSkill(g_session.GetPartySlot(g_curChar->m_charId), a)) {
                    g_session.PaySkillCost(g_session.GetPartySlot(g_curChar->m_charId), a);
                    g_session.SupportSkill(g_session.GetPartySlot(g_curChar->m_charId), 1, b, 1, a);
                } else {
#if defined(ARC_FAMILY_2001)
                    // The 2001 family does not translate.
                    g_desktop->m_message.SetText(std::string(E3_TEXT("\xbd\xba\xc5\xb3\xc6\xf7\xc0\xce\xc6\xae\xb0\xa1 \xba\xce\xc1\xb7\xc7\xd5\xb4\xcf\xb4\xd9", "Need Skill Point")), this, code, 0, 0);  // 스킬포인트가 부족합니다
#else
                    g_desktop->m_message.SetText(std::string(Translate("\xbd\xba\xc5\xb3\xc6\xf7\xc0\xce\xc6\xae\xb0\xa1 \xba\xce\xc1\xb7\xc7\xd5\xb4\xcf\xb4\xd9")), this, code, 0, 0);  // 스킬포인트가 부족합니다
#endif
                    g_desktop->m_message.Show(this, 0, 0xe6, 0x96);
                }
            } else {
                int x = g_mouse.GetX();
                int y = g_mouse.GetY();
                g_desktop->m_playerMenu.Open(x + 0xf, y + 0xa, this);
                g_desktop->m_playerMenu.SetArgs(code, a);
            }
        }
        break;
    default:
        UIObject::Notify(sender, code, a, b);
        break;
    }
}

// ---------------------------------------------------------------------
// UIItemDiaryPane: diary page 0, the item encyclopaedia.
// ---------------------------------------------------------------------

UIItemDiaryPane::UIItemDiaryPane()
{
    m_category = 0;
}

// Refills the list of diary page 0 for the current category.
void UIItemDiaryPane::Refresh()
{
    Notify(this, 0xf, 0, m_category);
}

// the item diary desk, then the children.
void UIItemDiaryPane::Draw2d(CRC* rc)
{
    DrawBitmap(rc, g_uiLeft + 0x9a, g_uiTop + 0x26, "UserInterface\\diary_item_desk.bmp", 1, 0xffffff);
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->Draw2d(rc);
        it++;
    }
}

// to every child.
void UIItemDiaryPane::Draw3d(CRC* rc)
{
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->Draw3d(rc);
        it++;
    }
}

// to every child.
void UIItemDiaryPane::OnLeftDown()
{
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->OnLeftDown();
        it++;
    }
}

// to every child.
void UIItemDiaryPane::OnHover()
{
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->OnHover();
        it++;
    }
}

// to every child.
void UIItemDiaryPane::OnWheel()
{
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->OnWheel();
        it++;
    }
}

// to every child.
void UIItemDiaryPane::OnLeftUp()
{
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->OnLeftUp();
        it++;
    }
}

// Codes: 3 a tab was picked (a = category), 0xC build, 0xE
// show entry a of the list, 0xF fill the list (a = diary kind, b =
// category), 0x12 the same as 0xE. Other codes are ignored.
void UIItemDiaryPane::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
#if defined(ARC_RELEASE_E3)
    // E3 2001 (English demo), 0x54EF8E: English tab names.
    const char* foe[5] = { "Weapon", "Defense", "Access.", "Expend.", "Etc." };
#else
    const char* foe[5] = { "\xb9\xab\xb1\xe2", "\xb9\xe6\xbe\xee\xb1\xb8", "\xc0\xe5\xbd\xc5\xb1\xb8", "\xbc\xd2\xb8\xf0\xc7\xb0", "\xb1\xe2\xc5\xb8" };  // 무기 / 방어구 / 장신구 / 소모품 / 기타
#endif
    const char* idx[10] = { "STR", "VIT", "INT", "AGI", "LUK", "ATK", "DEF", "WEI", "MAG", "CRI" };
    RECT rc;
    int i;
    int k;
    int id;
    int who[10];

    switch (code) {
    case 3:
        {
            m_category = a;
            Notify(this, 0xf, b, a);
            m_list->Notify(this, 2, 0, 0);
            m_list->Notify(this, 0xd, 0, 0);
            m_text->Notify(this, 2, 0, 0);
            m_text->Notify(this, 0xd, 0, 0);
            std::list<UIObject*>::iterator it = m_children.begin();
            while (it != m_children.end()) {
                UIObject* child = *it;
                child->Notify(this, 4, 0, 0);
                it++;
            }
        }
        break;
    case 0x12:
        Notify(this, 0xe, a, 0);
        break;
    case 0xe:
        m_text->Notify(this, 2, 0, 0);
        if (g_diaryList.m_count < 1) {
            g_diaryList.Build(0, m_category);
            if (g_diaryList.m_count < 1)
                break;
        }
        m_text->Clear();
        m_stats->Clear();
        m_pic->Clear();
        m_title->Clear();
        // One paragraph per diary level the party has reached.
        for (k = 1; k <= g_session.m_itemDiary[g_diaryList.m_ids[a]]; k++) {
            m_text->AddText(g_itemTable.m_texts[g_diaryList.m_ids[a]][k]);
            if (!m_text->HasLines())
#if defined(ARC_RELEASE_E3)
                // E3 2001 (0x54F2BF): an English literal, no leading space.
                m_text->AddText("There are no related report.");
#elif defined(ARC_FAMILY_2001)
                // The 2001 family does not translate, and the text starts with a
                // space.
                m_text->AddText(" \xb0\xfc\xb7\xc3 \xc0\xda\xb7\xe1 \xbe\xf8\xc0\xbd.");
#else
                m_text->AddText(Translate("\xb0\xfc\xb7\xc3 \xc0\xda\xb7\xe1 \xbe\xf8\xc0\xbd."));  // 관련 자료 없음.
#endif
        }
        if (m_list->HasSel()) {
            char buf[80];
            id = g_itemTable.FindKey(g_diaryList.m_keys[m_list->GetSel()].c_str());
            if (g_itemTable.m_items[id]->m_type == 0 || g_itemTable.m_items[id]->m_type == 1 ||
                g_itemTable.m_items[id]->m_type == 2 || g_itemTable.m_items[id]->m_type == 4 ||
                g_itemTable.m_items[id]->m_type == 3) {
                // Equipment: the five base stats are blank, the
                // parameters 0-4 fill ATK ... CRI.
                for (k = 0; k < 5; k++)
                    who[k] = 0;
                for (k = 5; k < 10; k++)
                    who[k] = g_itemTable.m_items[id]->Param(k - 5);
                m_stats->Clear();
                for (k = 0; k < 10; k++) {
                    if (g_itemTable.m_items[id]->m_type == 4 && k == 7)
                        m_stats->Add("SPD", who[k]);
                    else
                        m_stats->Add(idx[k], who[k]);
                }
            } else if (g_itemTable.m_items[id]->m_type == 5 || g_itemTable.m_items[id]->m_type == 6) {
                // Consumables: parameters 0-4 fill STR ... LUK.
                for (k = 0; k < 5; k++)
                    who[k] = g_itemTable.m_items[id]->Param(k);
                for (k = 5; k < 10; k++)
                    who[k] = 0;
                for (k = 0; k < 10; k++)
                    m_stats->Add(idx[k], who[k]);
            }
            sprintf(buf, "%s", g_itemTable.m_items[id]->m_sprite.c_str());
            m_pic->SetBitmap(buf, 2, 0xffffff);
#if defined(ARC_FAMILY_2001)
            // The 2001 family: the second text is the
            // diary name entry's first name (m_names[id].name, read after a
            // second map lookup), not an item-object field.
            m_title->SetText(g_itemTable.m_names[g_diaryList.m_ids[a]].name2.c_str(),
                             g_itemTable.m_names[g_diaryList.m_ids[a]].name.c_str(),
                             g_itemTable.m_items[g_diaryList.m_ids[a]]->m_description.c_str());
#else
            m_title->SetText(g_itemTable.m_names[g_diaryList.m_ids[a]].name2.c_str(),
                             g_itemTable.m_items[g_diaryList.m_ids[a]]->m_name.c_str(),
                             g_itemTable.m_items[g_diaryList.m_ids[a]]->m_description.c_str());
#endif
        }
        m_text->Notify(this, 2, 0, 0);
        m_text->Notify(this, 0xd, 0, 0);
        break;
    case 0xc:
        m_category = 0;
        rc.left = g_uiLeft + 0xa5;
        rc.top = g_uiTop + 0x10e;
        rc.right = g_uiLeft + 0x258;
        rc.bottom = g_uiTop + 0x181;
        m_list = new UIListBox;
        m_list->Setup(rc, 2, 0, 0, 0);
        AddChild(m_list);
        rc.left = g_uiLeft + 0x154;
        rc.top = g_uiTop + 0x78;
        rc.right = g_uiLeft + 0x258;
        rc.bottom = g_uiTop + 0x104;
        m_text = new UITextBox;
        m_text->Setup(rc);
        AddChild(m_text);
        rc.left = g_uiLeft + 0xa5;
        rc.top = g_uiTop + 0xa0;
        rc.right = g_uiLeft + 0x14a;
        rc.bottom = g_uiTop + 0x104;
        m_stats = new UIListBox3d;
        m_stats->Setup(rc, 2, 1);
        AddChild(m_stats);
        m_pic = new UIBitmap;
        m_pic->SetPos(g_uiLeft + 0xa5, g_uiTop + 0x69);
        AddChild(m_pic);
        m_title = new UITitle;
        m_title->SetPos(g_uiLeft + 0xa0, g_uiTop + 0x2d);
        AddChild(m_title);
        for (i = 0; i < 5; i++) {
            UIRadioBtn* tab = new UIRadioBtn;
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate (the argument is passed as is).
            tab->Setup(g_uiLeft + i * 0x56 + 0xad, g_uiTop + 0x18c,
                       std::string(foe[i]), i, 0);
#else
            tab->Setup(g_uiLeft + i * 0x56 + 0xad, g_uiTop + 0x18c,
                       std::string(Translate(foe[i])), i, 0);
#endif
            AddChild(tab);
            if (i == 0)
                tab->Check();
        }
        Notify(this, 0xf, 0, m_category);
        break;
    case 0xf:
        g_diaryList.Build(a, b);
        m_list->Clear();
        m_text->Clear();
        m_stats->Clear();
        m_pic->Clear();
        m_title->Clear();
#if defined(ARC_RELEASE_JEWEL) || defined(ARC_RELEASE_E3)
        // The 2001 family passes each name through a local string first,
        // as in the item and equip panes.
        for (k = 0; k < g_diaryList.m_count; k++)
        {
            std::string name = g_diaryList.m_names[k];
#if defined(ARC_RELEASE_E3)
            // E3 2001 (0x54FD2D): then the English name of its diary entry.
            name = g_itemTable.m_names[g_itemTable.FindNameKey(name)].name2;
#endif
            m_list->Add(name, s_diaryIcon0, 0, 0);
        }
#else
        for (k = 0; k < g_diaryList.m_count; k++)
            m_list->Add(g_diaryList.m_names[k], s_diaryIcon0, 0, 0);
#endif
        m_list->Notify(this, 0xe, 0, 0);
        break;
    }
}

// ---------------------------------------------------------------------
// UIMonsterPane: diary page 1, the monster encyclopaedia.
// ---------------------------------------------------------------------

UIMonsterPane::UIMonsterPane()
{
    m_category = 0;
}

// Refills the list of diary page 1 for the current category.
void UIMonsterPane::Refresh()
{
    Notify(this, 0xf, 1, m_category);
}

// the monster diary desk, then the children.
void UIMonsterPane::Draw2d(CRC* rc)
{
    DrawBitmap(rc, g_uiLeft + 0x9a, g_uiTop + 0x26, "UserInterface\\diary_monster_desk.bmp", 1, 0xffffff);
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->Draw2d(rc);
        it++;
    }
}

// to every child.
void UIMonsterPane::Draw3d(CRC* rc)
{
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->Draw3d(rc);
        it++;
    }
}

// to every child.
void UIMonsterPane::OnLeftDown()
{
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->OnLeftDown();
        it++;
    }
}

// to every child.
void UIMonsterPane::OnLeftUp()
{
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->OnLeftUp();
        it++;
    }
}

// to every child.
void UIMonsterPane::OnWheel()
{
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->OnWheel();
        it++;
    }
}

// to every child.
void UIMonsterPane::OnHover()
{
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->OnHover();
        it++;
    }
}

// Codes: 3 a tab was picked (a = category), 0xC build, 0xE
// show entry a of the list, 0xF fill the list (a = diary kind). Other
// codes are ignored.
void UIMonsterPane::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    const char* foe[5] = { E3_TEXT("\xc1\xf6\xbb\xf3\xc7\xfc", "Ground"), E3_TEXT("\xba\xf1\xc7\xe0\xc7\xfc", "Flying"), E3_TEXT("\xc0\xce\xb0\xa3\xc7\xfc", "Human"), E3_TEXT("\xb1\xe2\xb0\xe8\xc7\xfc", "Machine"), E3_TEXT("\xb1\xe2\xc5\xb8", "Etc.") };  // 지상형 / 비행형 / 인간형 / 기계형 / 기타
    RECT rc;
    int i;
    int k;

    switch (code) {
    case 3:
        {
            m_category = a;
            Notify(this, 0xf, b, a);
            m_list->Notify(this, 2, 0, 0);
            m_list->Notify(this, 0xd, 0, 0);
            std::list<UIObject*>::iterator it = m_children.begin();
            while (it != m_children.end()) {
                UIObject* child = *it;
                child->Notify(this, 4, 0, 0);
                it++;
            }
        }
        break;
    case 0xe:
        m_text->Notify(this, 2, 0, 0);
        if (g_diaryList.m_count < 1) {
            g_diaryList.Build(1, m_category);
            if (g_diaryList.m_count < 1)
                break;
        }
        m_text->Clear();
        m_pic->Clear();
        m_title->Clear();
        if (m_list->HasSel()) {
            // One page per diary level the party has reached.
            for (k = 1; k <= g_session.m_monsterDiary[g_diaryList.m_ids[a]]; k++)
                m_text->AddText(g_monsterTable.m_pages[g_diaryList.m_ids[a]][k]);
            m_pic->SetBitmap((std::string("userinterface/monster/") +
                              g_monsterTable.m_names[g_diaryList.m_ids[a]].key).c_str(),
                             1, 0x57290f);
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate (the argument is passed as is).
            m_title->SetText(g_monsterTable.m_names[g_diaryList.m_ids[a]].name2.c_str(),
                             g_monsterTable.m_names[g_diaryList.m_ids[a]].name.c_str(),
                             g_monsterTable.GetMonsterTypeInfo(g_diaryList.m_ids[a]).desc.c_str());
#else
            m_title->SetText(g_monsterTable.m_names[g_diaryList.m_ids[a]].name2.c_str(),
                             Translate(g_monsterTable.m_names[g_diaryList.m_ids[a]].name.c_str()),
                             g_monsterTable.GetMonsterTypeInfo(g_diaryList.m_ids[a]).desc.c_str());
#endif
        }
        break;
    case 0xc:
        rc.left = g_uiLeft + 0xa5;
        rc.top = g_uiTop + 0x10e;
        rc.right = g_uiLeft + 0x258;
        rc.bottom = g_uiTop + 0x181;
        m_list = new UIListBox;
        m_list->Setup(rc, 2, 0, 0, 0);
        AddChild(m_list);
        rc.left = g_uiLeft + 0x154;
        rc.top = g_uiTop + 0x78;
        rc.right = g_uiLeft + 0x258;
        rc.bottom = g_uiTop + 0x104;
        m_text = new UITextBox;
        m_text->Setup(rc);
        AddChild(m_text);
        m_pic = new UIBitmap;
        m_pic->SetPos(g_uiLeft + 0x91, g_uiTop + 0x64);
        AddChild(m_pic);
        m_title = new UITitle;
        m_title->SetPos(g_uiLeft + 0xa0, g_uiTop + 0x2d);
        AddChild(m_title);
        for (i = 0; i < 5; i++) {
            UIRadioBtn* tab = new UIRadioBtn;
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate (the argument is passed as is).
            tab->Setup(g_uiLeft + i * 0x56 + 0xad, g_uiTop + 0x18c,
                       std::string(foe[i]), i, 1);
#else
            tab->Setup(g_uiLeft + i * 0x56 + 0xad, g_uiTop + 0x18c,
                       std::string(Translate(foe[i])), i, 1);
#endif
            AddChild(tab);
            if (i == 0)
                tab->Check();
        }
        Notify(this, 0xf, 1, 0);
        break;
    case 0xf:
        g_diaryList.Build(a, m_category);
        m_list->Clear();
        m_text->Clear();
        m_pic->Clear();
        m_title->Clear();
        for (k = 0; k < g_diaryList.m_count; k++)
            m_list->Add(g_diaryList.m_names[k], s_diaryIcon1, 0, 0);
        m_list->Notify(this, 0xe, 0, 0);
        break;
    }
}

// ---------------------------------------------------------------------
// UIScrapPane: diary page 4, the scrap (keyword) encyclopaedia.
// ---------------------------------------------------------------------

UIScrapPane::UIScrapPane()
{
    m_category = 0;
}

// Refills the list of diary page 4 for the current category.
void UIScrapPane::Refresh()
{
    Notify(this, 0xf, 4, m_category);
}

// the scrap diary desk, then the children.
void UIScrapPane::Draw2d(CRC* rc)
{
    DrawBitmap(rc, g_uiLeft + 0x9a, g_uiTop + 0x26, "UserInterface\\diary_scraps_desk.bmp", 1, 0xffffff);
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->Draw2d(rc);
        it++;
    }
}

// to every child.
void UIScrapPane::Draw3d(CRC* rc)
{
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->Draw3d(rc);
        it++;
    }
}

// to every child.
void UIScrapPane::OnLeftDown()
{
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->OnLeftDown();
        it++;
    }
}

// to every child.
void UIScrapPane::OnLeftUp()
{
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->OnLeftUp();
        it++;
    }
}

// to every child.
void UIScrapPane::OnHover()
{
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->OnHover();
        it++;
    }
}

// to every child.
void UIScrapPane::OnWheel()
{
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->OnWheel();
        it++;
    }
}

// Codes: 3 a tab was picked (a = category), 0xC build, 0xE
// show entry a of the list, 0xF fill the list (a = diary kind). Other
// codes are ignored.
void UIScrapPane::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    const char* foe[6] = { E3_TEXT("\xc0\xce\xb8\xed", "People"), E3_TEXT("\xc1\xf6\xb8\xed", "Location"), E3_TEXT("\xbf\xaa\xbb\xe7", "History"), E3_TEXT("\xb0\xb3\xb3\xe4", "Concept"), E3_TEXT("\xb1\xe2\xc5\xb8", "Etc."), E3_TEXT("\xb8\xf0\xb5\xce\xba\xb8\xb1\xe2", "All") };  // 인명 / 지명 / 역사 / 개념 / 기타 / 모두보기
    RECT rc;
    int i;
    int k;

    switch (code) {
    case 3:
        {
            m_category = a;
            Notify(this, 0xf, b, a);
            m_list->Notify(this, 2, 0, 0);
            m_list->Notify(this, 0xd, 0, 0);
            std::list<UIObject*>::iterator it = m_children.begin();
            while (it != m_children.end()) {
                UIObject* child = *it;
                child->Notify(this, 4, 0, 0);
                it++;
            }
        }
        break;
    case 0xe:
        m_text->Clear();
        m_text->Notify(this, 2, 0, 0);
        if (g_diaryList.m_count < 1)
            break;
        if (m_list->HasSel()) {
            // One page per level reached; every <%word%> on a shown
            // page opens that word's scrap.
            for (k = 1; k <= g_session.m_scrapDiary[g_diaryList.m_ids[a]]; k++) {
                char line[4096];
                strcpy(line, g_scrapDict.m_pages[g_diaryList.m_ids[a]][k].c_str());
                int count = CountTags(line);
                for (int j = 0; j < count; j++) {
                    std::string tag = GetTag(line, j);
                    int num = g_scrapDict.Find(tag);
                    // BUG-DIARY-001: an unknown <%keyword%> gives -1.
                    if (num >= 0 && g_session.m_scrapDiary[num] < 1)
                        g_session.SetScrap(num, 1);
                }
                m_text->AddText(g_scrapDict.m_pages[g_diaryList.m_ids[a]][k]);
            }
        }
        break;
    case 0xc:
        rc.left = g_uiLeft + 0xa5;
        rc.top = g_uiTop + 0x10e;
        rc.right = g_uiLeft + 0x258;
        rc.bottom = g_uiTop + 0x181;
        m_list = new UIListBox;
        m_list->Setup(rc, 1, 0, 0, 0);
        AddChild(m_list);
        rc.left = g_uiLeft + 0x118;
        rc.top = g_uiTop + 0x78;
        rc.right = g_uiLeft + 0x258;
        rc.bottom = g_uiTop + 0x104;
        m_text = new UITextBox;
        m_text->Setup(rc);
        AddChild(m_text);
        m_title = new UITitle;
        m_title->SetPos(g_uiLeft + 0xa0, g_uiTop + 0x2d);
        AddChild(m_title);
        for (i = 0; i < 6; i++) {
            UIRadioBtn* tab = new UIRadioBtn;
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate (the argument is passed as is).
            tab->Setup(g_uiLeft + i * 0x43 + 0xad, g_uiTop + 0x18c,
                       std::string(foe[i]), i, 4);
#else
            tab->Setup(g_uiLeft + i * 0x43 + 0xad, g_uiTop + 0x18c,
                       std::string(Translate(foe[i])), i, 4);
#endif
            AddChild(tab);
            if (i == 0)
                tab->Check();
        }
        Notify(this, 0xf, 4, 0);
        break;
    case 0xf:
        g_diaryList.Build(a, m_category);
        m_list->Clear();
        for (k = 0; k < g_diaryList.m_count; k++)
            m_list->Add(g_diaryList.m_names[k], s_diaryIcon2, 0, 0);
        m_list->Notify(this, 0xe, 0, 0);
        break;
    }
}

// ---------------------------------------------------------------------
// UITacticsPane: the tactics page. One card per party member, each with
// a list of the six tactics under it.
// ---------------------------------------------------------------------

UITacticsPane::UITacticsPane()
{
}

void UITacticsPane::Refresh()
{
}

// the tab strip and the desk, then the children.
void UITacticsPane::Draw2d(CRC* rc)
{
    DrawBitmap(rc, g_uiLeft + 0x9a, g_uiTop + 4, "UserInterface\\tab1-5.bmp", 1, 0xffffff);
    DrawBitmap(rc, g_uiLeft + 0x9a, g_uiTop + 0x26, "UserInterface\\tactics_desk.bmp", 1, 0xffffff);
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->Draw2d(rc);
        it++;
    }
}

// the children, then the cards (mode 5: sprite and name only).
void UITacticsPane::Draw3d(CRC* rc)
{
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->Draw3d(rc);
        it++;
    }
    std::vector<CCharCard>::iterator card = m_cards.begin();
    while (card != m_cards.end()) {
        card->Draw(rc, 5, 0);
        card++;
    }
}

// the children, then the picked row of a hovered list becomes
// that member's tactic.
void UITacticsPane::OnLeftDown()
{
    int n;
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->OnLeftDown();
        it++;
    }
    for (n = 0; n < g_session.m_partySize; n++) {
        if (m_boxes[n]->HasHover())
            g_session.m_chars[g_session.m_party[n]].m_tactic = m_boxes[n]->GetSel();
    }
}

// a right click on a list set to custom (5) opens the custom
// tactics popup for that member.
void UITacticsPane::OnRightDown()
{
    for (int i = 0; i < g_session.m_partySize; i++) {
        if (m_boxes[i]->HasHover() && m_boxes[i]->GetSel() == 5) {
            int x = i % 3 * 0x9e + g_uiLeft;
            int y = i / 3 * 0x9b + g_uiTop + 0x50;
            g_desktop->m_tacticsMenu.Open(x, y, g_session.m_party[i], this);
        }
    }
}

// to every child.
void UITacticsPane::OnWheel()
{
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->OnWheel();
        it++;
    }
}

// to every child.
void UITacticsPane::OnHover()
{
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->OnHover();
        it++;
    }
}

// Codes: 0xC build, 0xF make the cards again. Other codes are
// ignored.
void UITacticsPane::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    int i;

    switch (code) {
    case 0xc:
        MakeCards();
        for (i = 0; i < g_session.m_partySize; i++) {
            int x = i % 3 * 0x9e + g_uiLeft + 0xd2;
            int y = i / 3 * 0x9b + g_uiTop + 0x78;
            m_boxes[i] = new UIListBox;
            RECT rc;
            rc.left = x;
            rc.top = y;
            rc.right = x + 0x5f;
            rc.bottom = y + 0x91;
            m_boxes[i]->Setup(rc, 1, 0, 0, 0);
            // 매뉴얼 / 열혈공격 / 공격우선 / 도망우선 / 공격지원 / 커스텀
            // (manual, all-out attack, attack first, flee first, support,
            // custom), shown untranslated.
#if defined(ARC_FAMILY_2001)
            // The 2001 family: the text starts with a space.
            m_boxes[i]->Add(std::string(E3_TEXT(" \xb8\xc5\xb4\xba\xbe\xf3", "Manual")), std::string(s_tacticIcon0), 0, 0);
#else
            m_boxes[i]->Add(std::string("\xb8\xc5\xb4\xba\xbe\xf3"), std::string(s_tacticIcon0), 0, 0);
#endif
            m_boxes[i]->Add(std::string(E3_TEXT("\xbf\xad\xc7\xf7\xb0\xf8\xb0\xdd", "Hot Blood")), std::string(s_tacticIcon1), 0, 0);
            m_boxes[i]->Add(std::string(E3_TEXT("\xb0\xf8\xb0\xdd\xbf\xec\xbc\xb1", "Offensive")), std::string(s_tacticIcon2), 0, 0);
            m_boxes[i]->Add(std::string(E3_TEXT("\xb5\xb5\xb8\xc1\xbf\xec\xbc\xb1", "Defensive")), std::string(s_tacticIcon3), 0, 0);
            m_boxes[i]->Add(std::string(E3_TEXT("\xb0\xf8\xb0\xdd\xc1\xf6\xbf\xf8", "Supporter")), std::string(s_tacticIcon4), 0, 0);
#if defined(ARC_FAMILY_2001)
            // The 2001 family: the text starts with a space.
            m_boxes[i]->Add(std::string(E3_TEXT(" \xc4\xbf\xbd\xba\xc5\xd2", "Custom")), std::string(s_tacticIcon5), 0, 0);
#else
            m_boxes[i]->Add(std::string("\xc4\xbf\xbd\xba\xc5\xd2"), std::string(s_tacticIcon5), 0, 0);
#endif
            AddChild(m_boxes[i]);
            // Select the member's tactic (kept in the card's m_values[8]).
            m_boxes[i]->Notify(this, 0xe, m_cards[i].m_values[8], 0);
        }
        Notify(this, 0xf, 0, 0);
        break;
    case 0xf:
        m_cards.erase(m_cards.begin(), m_cards.end());
        MakeCards();
        break;
    }
}

// one card per party member, three to a row. m_values[8]
// carries the tactic and m_values[9] the experience.
void UITacticsPane::MakeCards()
{
    for (int i = 0; i < g_session.m_partySize; i++) {
        int chr = g_session.m_party[i];
        int aux[10] = {
            g_session.m_chars[chr].m_maxHp, g_session.m_chars[chr].m_hp,
            g_session.m_chars[chr].m_maxSp1, g_session.m_chars[chr].m_sp1,
            g_session.m_chars[chr].m_maxSp2, g_session.m_chars[chr].m_sp2,
            g_session.m_chars[chr].m_maxSp3, g_session.m_chars[chr].m_sp3
        };
        int stats[4] = {
            g_session.m_chars[chr].GetAttack(), g_session.m_chars[chr].GetDefense(),
            g_session.m_chars[chr].GetSpeed(), g_session.m_chars[chr].GetCritical()
        };
        CCharCard card;
        card.m_char = chr;
        // Ten values into the eight of m_values; the last two land on
        // m_level and m_exp, which are set just below.
        for (int idx = 0; idx < 10; idx++)
            card.m_values[idx] = aux[idx];
        card.m_values[8] = g_session.m_chars[chr].m_tactic;
        card.m_values[9] = g_session.m_chars[chr].GetExp();
        card.m_x = i % 3 * 0x9c + g_uiLeft + 0xb4;
        card.m_y = i / 3 * 0x9b + g_uiTop + 0xf0;
        card.m_act = g_session.m_chars[chr].m_actName;
        card.m_spr = g_session.m_chars[chr].m_sprName;
        m_cards.push_back(card);
    }
}

// ---------------------------------------------------------------------
// UIStatusBar

// Left uninitialised so it sorts before the zero-init statics.
UIStatusBar* g_statusBar;                       // fan 00E2D164


UIStatusBar::UIStatusBar()
{
    Reset();
}

void UIStatusBar::Set(std::string line1, std::string line2)
{
    m_line1 = line1;
    m_line2 = line2;
}

void UIStatusBar::Reset()
{
    m_line1 = s_noLine1;
    m_line2 = s_noLine2;
}

void UIStatusBar::Draw2d(CRC* rc)
{
    rc->DrawString(g_uiLeft + 0x96, g_uiTop + 0x1b7, m_line1.c_str(), 0, 0xff, 0xff, 0xff);
    rc->DrawString(g_uiLeft + 0x96, g_uiTop + 0x1c9, m_line2.c_str(), 0, 0xff, 0xff, 0xff);
}

void UIStatusBar::Draw3d(CRC* rc)
{
    char buf[12];
    rc->DrawSpr(g_uiLeft + 0x1e, g_uiTop + 0x1ba,
                (CSprRes*)GetResMgr()->Get("system/system.spr"), 0x3a, -1);
    sprintf(buf, "%d ", g_session.m_money);
    DrawSystemTextRight(rc, g_uiLeft + 0x7a, g_uiTop + 0x1c7, buf, 0);
    sprintf(buf, "%d/%d", g_session.GetCarried() > 0 ? g_session.GetCarried() : 0,
            g_session.GetCapacity());
    DrawSystemTextRight(rc, g_uiLeft + 0x7a, g_uiTop + 0x1d8, buf, 0);
}

// ---------------------------------------------------------------------
// UIListBox3d: a table of labelled numbers (the item diary stats).
// ---------------------------------------------------------------------

UIListBox3d::UIListBox3d()
{
}

UIListBox3d::~UIListBox3d()
{
    m_labels.erase(m_labels.begin(), m_labels.end());
    m_values.erase(m_values.begin(), m_values.end());
    m_count = 0;
}

UIListBox3d::UIListBox3d(RECT rc)
{
    Setup(rc, 2, 0);
}

void UIListBox3d::Setup(RECT rc, int cols, int showValues)
{
    m_left = rc.left;
    m_right = rc.right;
    m_top = rc.top;
    m_bottom = rc.bottom;
    m_padY = 7;
    m_padX = 7;
    m_cols = cols;
    m_showValues = showValues;
    m_innerLeft = m_left + m_padX;
    m_innerRight = m_right - m_padX;
    m_innerTop = m_top + m_padY;
    m_innerBottom = m_bottom - m_padY;
    m_cols2 = cols;
    m_count = 0;
    Clear();
}

void UIListBox3d::Add(std::string label, int value)
{
#if defined(ARC_FAMILY_2001)
    // The 2001 family does not translate and does not
    // copy through c_str(); push_back gets the address of the
    // `label` parameter itself.
    m_labels.push_back(label);
#else
    m_labels.push_back(std::string(Translate(label.c_str())));
#endif
    m_values.push_back(value);
    m_count++;
}

void UIListBox3d::Clear()
{
    m_labels.erase(m_labels.begin(), m_labels.end());
    m_values.erase(m_values.begin(), m_values.end());
    m_count = 0;
}

// nothing.
void UIListBox3d::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    switch (code) {
    }
}

// the rows fill column by column; each cell is the label in
// the bitmap font and, when enabled, the number 0x32 pixels further on.
void UIListBox3d::Draw3d(CRC* rc)
{
    if (m_count != 0) {
        int foe = m_count / m_cols2;
        int tmp = Height() / foe;
        int x;
        int y;
        for (int num = 0; num < m_cols2; num++) {
            for (int r = 0; r < foe; r++) {
                std::string text;
                x = m_innerLeft + Width() / m_cols2 * num;
                y = m_innerTop + tmp * (r + 1) - 3;
                text = m_labels[num * foe + r];
                DrawFontText(rc, x, y, text.c_str(), 0);
                if (m_showValues)
                    DrawFontNumberRight(rc, x + 0x32, y, m_values[num * foe + r], 0);
            }
        }
    }
}

void UIListBox3d::OnLeftDown()
{
}

void UIListBox3d::OnHover()
{
}

void UIListBox3d::OnWheel()
{
}

// ---------------------------------------------------------------------
// UIItemMode: the menu screen. Three tabs down the left edge (status,
// diary, tactics), the status bar and the close button.
// ---------------------------------------------------------------------

UIItemMode::UIItemMode()
{
    m_statusTab = new UIStatusTab;
    m_diaryTab = new UIDiaryTab;
    m_tacticsTab = new UITacticsTab;
    m_statusBar = new UIStatusBar;
    Select(0);
}

UIItemMode::~UIItemMode()
{
    delete m_statusTab;
    delete m_diaryTab;
    delete m_tacticsTab;
    delete m_statusBar;
#if !defined(ARC_FAMILY_2001)
    // The 2001 family does not clear the four pointers.
    m_statusTab = 0;
    m_diaryTab = 0;
    m_tacticsTab = 0;
    m_statusBar = 0;
#endif
}

// show tab n.
void UIItemMode::Select(int n)
{
    m_tab = n;
    switch (m_tab) {
    case 0:
        m_cur = m_statusTab;
        break;
    case 1:
        m_cur = m_diaryTab;
        break;
    case 2:
        m_cur = m_tacticsTab;
        break;
    }
}

// the children, the shown tab, the desktop picture of the
// chosen skin, then the status bar.
void UIItemMode::Draw2d(CRC* rc)
{
    std::string name;
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->Draw2d(rc);
        it++;
    }
    m_cur->Draw2d(rc);
    // Skins 0 to 23 are the game's own pictures; the later ones are
    // named in g_skinNames, which starts at skin 24.
    if (g_session.m_skin > 0x17)
    {
        const std::string* skin = GetSkinName(g_session.m_skin - 0x18);
        name = skin ? *skin : "UserInterface\\desktop1.bmp";
    }
    else
        name = "UserInterface\\desktop" + std::to_string(g_session.m_skin) + ".bmp";
#if defined(ARC_RELEASE_E3)
    // E3 2001 (0x552C4B): the name is then overwritten with the one
    // desktop picture of the demo.
    name = "UserInterface\\desktop1.bmp";
#endif
    DrawBitmap(rc, g_uiLeft, g_uiTop, name.c_str(), 1, 0xffffff);
    m_statusBar->Draw2d(rc);
}

// the children, the shown tab, then the status bar.
void UIItemMode::Draw3d(CRC* rc)
{
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->Draw3d(rc);
        it++;
    }
    m_cur->Draw3d(rc);
    m_statusBar->Draw3d(rc);
}

// the shown tab first, then every child.
void UIItemMode::OnHover()
{
    m_cur->OnHover();
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->OnHover();
        it++;
    }
}

void UIItemMode::OnWheel()
{
    m_cur->OnWheel();
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->OnWheel();
        it++;
    }
}

// a click on the tab strip (left of x0 + 0x16) picks the tab
// by height; then the shown tab and every child get the click.
void UIItemMode::OnLeftDown()
{
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();
    if (x < g_uiLeft + 0x16) {
        if (y > g_uiTop + 0x28 && y < g_uiTop + 0x7b && m_tab != 0)
            Select(0);
        else if (y > g_uiTop + 0x7b && y < g_uiTop + 0xcc && m_tab != 1)
            Select(1);
        else if (y > g_uiTop + 0xcc && y < g_uiTop + 0x11f && m_tab != 2)
            Select(2);
    }
    m_cur->OnLeftDown();
    std::list<UIObject*>::iterator foe = m_children.begin();
    while (foe != m_children.end()) {
        UIObject* child = *foe;
        child->OnLeftDown();
        foe++;
    }
}

void UIItemMode::OnLeftUp()
{
    m_cur->OnLeftUp();
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->OnLeftUp();
        it++;
    }
}

void UIItemMode::OnRightDown()
{
    m_cur->OnRightDown();
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->OnRightDown();
        it++;
    }
}

void UIItemMode::OnRightUp()
{
    m_cur->OnRightUp();
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->OnRightUp();
        it++;
    }
}

// Only 0xC (build) is handled: it adds the close button,
// publishes the status bar, and passes the code on to the three tabs
// and every child (a and b are dropped).
void UIItemMode::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    switch (code) {
    case 0xc:
        {
            UICloseSession* close = new UICloseSession;
            close->Setup(g_uiLeft + 0x265, g_uiTop + 9, g_uiLeft + 0x277, g_uiTop + 0x1b, 1);
            AddChild(close);
            g_statusBar = m_statusBar;
            m_statusTab->Notify(sender, code, 0, 0);
            m_diaryTab->Notify(sender, code, 0, 0);
            m_tacticsTab->Notify(sender, code, 0, 0);
            std::list<UIObject*>::iterator it = m_children.begin();
            while (it != m_children.end()) {
                UIObject* child = *it;
                child->Notify(sender, code, 0, 0);
                it++;
            }
        }
        break;
    }
}
