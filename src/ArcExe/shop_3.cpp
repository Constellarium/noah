// shop_3.cpp - the shop screens (state 4) and the item box,
// party, save and load pages of the system screen (state 7).
//
// The list boxes, panels and mode screens of the shop and the system
// screen. Each mode screen is a UIShopMode holding a few UIPanels; the
// panels talk through Notify.

#include "Common.h"
#include "App.h"
#include "ArcturusFrame.h"
#include "3dContext.h"
#include "Input.h"
#include "Item.h"
#include "MenuLists.h"
#include "RC.h"
#include "ResMgr.h"
#include "Session.h"
#include "UI.h"
#include "UiHud.h"
#include "Shop.h"
#include "TgaTexture.h"

// E3 2001 is the English demo: the shop, storage and save-panel texts
// that the 2001 family pushes as Korean literals are English there
// Limited Edition and
// Jewel keep the Korean texts.
#if defined(ARC_RELEASE_E3)
#define E3_TEXT(kor, eng) (eng)
#else
#define E3_TEXT(kor, eng) (kor)
#endif

CShopView g_shopView;
// g_storeFirst then g_shopFirst. They are zero-initialised, so they sit in
// the second .bss group in that order; the first group's name order would
// put g_shopFirst first.
// The first row of the carried-items list at the inn, kept
// across the refill after an item is stored.
int g_storeFirst = 0;
// The first row the shop list shows after a refill. Only ever
// set to 0, so the list always opens at the top.
int g_shopFirst = 0;

// ---------------------------------------------------------------------
// UIShopBox

UIShopBox::UIShopBox()
{
}

UIShopBox::UIShopBox(RECT rc)
{
    Setup(rc, 1, 0, 0, 0);
}

UIShopBox::~UIShopBox()
{
    m_values.erase(m_values.begin(), m_values.end());
}

void UIShopBox::Add(std::string text, std::string icon, int num, int value)
{
    UIListBox::Add(text, icon, num, 0);
    m_values.push_back(value);
}

void UIShopBox::Remove(int i)
{
    std::vector<int>::iterator it = m_values.begin();
    int k = 0;
    while (k < i) {
        it++;
        k++;
    }
    m_values.erase(it);
    UIListBox::Remove(i);
}

void UIShopBox::Clear()
{
    m_values.erase(m_values.begin(), m_values.end());
    UIListBox::Clear();
}

// Like UIListBox::Draw2d, but long names are cut to the column width
// with "..." and every row shows two numbers: the count and the value.
void UIShopBox::Draw2d(CRC* rc)
{
    int line;
    int row;
    int c;
    int mx;
    int my;
    int len;
    line = 0;
    for (row = 0; row < m_vis / m_cols; row++) {
        for (c = 0; c < m_cols; c++) {
            char numText2[40];
            std::string txt;
            std::string icon;
            if (m_count <= line + m_first)
                continue;
            mx = m_il + InnerW() / m_cols * c + m_xoff;
            my = m_it + m_rowH * row;
            txt = m_text[row * m_cols + c + m_first];
            len = InnerW() / m_cols / 20;
            txt += ' ';
            txt.resize(len);
            if (txt != m_text[row * m_cols + c + m_first])
                txt.resize(len + 3, '.');
            icon = m_icons[row * m_cols + c + m_first];
            int num = m_nums[row * m_cols + c + m_first];
            int value0 = m_values[row * m_cols + c + m_first];
            char valueText[40];
            itoa(num, numText2, 10);
            itoa(value0, valueText, 10);
            if (m_icon)
                DrawBitmap(rc, mx - m_xoff, my - 3, icon.c_str(), 1, 0xffffff);
            if (m_showNum) {
                rc->DrawStringRight(m_il + InnerW() / m_cols * (c + 1) - 60, my,
                                    numText2, 0, 0xff, 0xff, 0xff);
                rc->DrawStringRight(m_il + InnerW() / m_cols * (c + 1) - 20, my,
                                    valueText, 0, 0xff, 0xff, 0xff);
            }
            if (row * m_cols + c + m_first == m_hover
                || row * m_cols + c + m_first == m_sel)
                rc->DrawString(mx, my, (std::string("&r") + txt).c_str(),
                               0, 0xff, 0xff, 0xff);
            else
                rc->DrawStringInv(mx, my, txt.c_str(), 0, 0xff, 0xff, 0xff);
            line++;
        }
    }
}

void UIShopBox::Draw3d(CRC* rc)
{
    int j;
    int y;
    int i;
    int x;
    int shown;
    shown = 0;
    for (i = 0; i < m_vis / m_cols; i++) {
        for (j = 0; j < m_cols; j++) {
            if (m_count <= shown + m_first)
                continue;
            x = m_il + InnerW() / m_cols * j;
            y = m_it + m_rowH * i + 20;
            if (i * m_cols + j + m_first == m_sel)
                DrawSelectionBar(rc, x, y, InnerW() / m_cols / 20, 0xddffffff);
            shown++;
        }
    }
    m_bar->Draw3d(rc);
}

// ---------------------------------------------------------------------
// UISaveBox

UISaveBox::~UISaveBox()
{
    m_values.erase(m_values.begin(), m_values.end());
}

void UISaveBox::Add(std::string text, std::string icon, int num, int value)
{
    UIListBox::Add(text, icon, num, 0);
    m_values.push_back(value);
}

void UISaveBox::Remove(int i)
{
    std::vector<int>::iterator it = m_values.begin();
    int k = 0;
    while (k < i) {
        it++;
        k++;
    }
    m_values.erase(it);
    UIListBox::Remove(i);
}

void UISaveBox::Clear()
{
    m_values.erase(m_values.begin(), m_values.end());
    UIListBox::Clear();
}

// The rows with their play time: "%d시간%2d분" (hours, minutes),
// "%d분%2d초" (minutes, seconds) or "%2d초" (seconds), on the line
// under the name.
void UISaveBox::Draw2d(CRC* rc)
{
    int cm;
    int m;
    int myn;
    int rowx;
    int mxn;
    int line2;
    int h;
    line2 = 0;
    for (rowx = 0; rowx < m_vis / m_cols; rowx++) {
        for (cm = 0; cm < m_cols; cm++) {
            int tx;
            int valuex;
            char timeText[40];
            std::string txt;
            if (m_count <= line2 + m_first)
                continue;
            mxn = m_il + InnerW() / m_cols * cm + m_xoff;
            myn = m_it + m_rowH * rowx;
            txt = m_text[rowx * m_cols + cm + m_first];
            tx = m_nums[rowx * m_cols + cm + m_first];
            valuex = m_values[rowx * m_cols + cm + m_first];
            h = tx / 3600;
            tx -= h * 3600;
            m = tx / 60;
            tx -= m * 60;
            if (h != 0)
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate.
                sprintf(timeText, E3_TEXT("%d\xbd\xc3\xb0\xa3%2d\xba\xd0", "%dhour %2dmin"), h, m);
#else
                sprintf(timeText, Translate("%d\xbd\xc3\xb0\xa3%2d\xba\xd0"), h, m);
#endif
            else if (m != 0)
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate.
                sprintf(timeText, E3_TEXT("%d\xba\xd0%2d\xc3\xca", "%dmin %2dsec"), m, tx);
#else
                sprintf(timeText, Translate("%d\xba\xd0%2d\xc3\xca"), m, tx);
#endif
            else
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate.
                sprintf(timeText, E3_TEXT("%2d\xc3\xca", "%2dsec"), tx);
#else
                sprintf(timeText, Translate("%2d\xc3\xca"), tx);
#endif
            if (m_showNum && tx != -1)
                rc->DrawStringRight(m_il + InnerW() / m_cols * (cm + 1) - 20, myn + 20,
                                    timeText, 0, 0xff, 0xff, 0xff);
            if (rowx * m_cols + cm + m_first == m_hover
                || rowx * m_cols + cm + m_first == m_sel)
                rc->DrawString(mxn, myn, (std::string("&r") + txt).c_str(),
                               0, 0xff, 0xff, 0xff);
            else
                rc->DrawStringInv(mxn, myn, txt.c_str(), 0, 0xff, 0xff, 0xff);
            line2++;
        }
    }
}

// The leader's portrait from system\playericon.spr left of each row.
void UISaveBox::Draw3d(CRC* rc)
{
    int line;
    int row;
    int c;
    int mx;
    int my;
    line = 0;
    for (row = 0; row < m_vis / m_cols; row++) {
        for (c = 0; c < m_cols; c++) {
            std::string icon;
            if (m_count <= line + m_first)
                continue;
            mx = m_il + InnerW() / m_cols * c + m_xoff;
            my = m_it + m_rowH * row;
            icon = m_icons[row * m_cols + c + m_first];
            if (icon != "")
                rc->DrawSpr(mx - m_xoff, my - 10,
                            (CSprRes*)GetResMgr()->Get("system\\playericon.spr"),
                            g_session.FindCharacter(icon) * 2, 0xffffffff);
            line++;
        }
    }
    UIListBox::Draw3d(rc);
}

// ---------------------------------------------------------------------
// UIShopPanel

UIShopPanel::UIShopPanel()
{
}

void UIShopPanel::Draw2d(CRC* rc)
{
    UIPanel::Draw2d(rc);
}

void UIShopPanel::Draw3d(CRC* rc)
{
    UIPanel::Draw3d(rc);
}

void UIShopPanel::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
}

void UIShopPanel::OnLeftDown()
{
}

void UIShopPanel::OnRightDown()
{
}

// ---------------------------------------------------------------------
// UIBuyShopPanel


UIBuyShopPanel::UIBuyShopPanel()
{
    m_list = 0;
    m_mode = 0;
    m_category = 5;
}

void UIBuyShopPanel::Draw2d(CRC* rc)
{
    UIPanel::Draw2d(rc);
}

void UIBuyShopPanel::Draw3d(CRC* rc)
{
    UIPanel::Draw3d(rc);
}

void UIBuyShopPanel::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    // The radio button captions, six per shop kind. A
    // function static: the original emits this table (and its strings)
    // after UISaveBox::Draw3d's literals and right before this
    // function's "oh no!", where VC6 places a function-static pointer
    // table; a file-scope table goes to the front of the file's .data.
    static char* s_shopTabs[12] = {
        E3_TEXT("\xb9\xab \xb1\xe2", "Weapon"),                    // weapon
        E3_TEXT("\xb0\xa9 \xbf\xca", "Armor"),                    // armour
        E3_TEXT("\xb9\xe6 \xc6\xd0", "Shield"),                    // shield
        E3_TEXT("\xc5\xf5 \xb1\xb8", "Helmet"),                    // helmet
        E3_TEXT("\xbd\xc5 \xb9\xdf", "Shoes"),                    // shoes
        E3_TEXT("\xb8\xf0\xb5\xce\xba\xb8\xb1\xe2", "All"),     // show all
        E3_TEXT("\xc8\xb8 \xba\xb9", "Recovery"),                    // recovery
        E3_TEXT("\xb0\xf8 \xb0\xdd", "Attack"),                    // attack
        E3_TEXT("\xc3\xcb \xb8\xc5", "Catalyzer"),                    // catalyst
        E3_TEXT("\xbe\xc7\xbc\xbc\xbc\xad\xb8\xae", "Access."),     // accessory
        E3_TEXT("\xb1\xe2\xc5\xb8", "Etc."),                     // other
        E3_TEXT("\xb8\xf0\xb5\xce\xba\xb8\xb1\xe2", "All"),     // show all
    };
    int i, j;

    switch (code) {
    case 0xC:
        a = a ? a - 1 : 0;
        m_set = a;
        for (i = 0; i < 2; i++) {
            for (j = 0; j < 3; j++) {
                UIRadioBtn* btn = new UIRadioBtn;
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate (the argument is passed as is).
                btn->Setup(m_desc.m_left + j * 90, m_desc.m_bottom - 50 + i * 20,
                           s_shopTabs[i * 3 + j + a * 6],
                           i * 3 + j + a * 6, 0);
#else
                btn->Setup(m_desc.m_left + j * 90, m_desc.m_bottom - 50 + i * 20,
                           Translate(s_shopTabs[i * 3 + j + a * 6]),
                           i * 3 + j + a * 6, 0);
#endif
                AddChild(btn);
                if (i * 3 + j == 5)
                    btn->Check();
            }
        }
        if (m_list)
            ShowError("oh no!");
        m_list = new UIListBox;
        m_list->Setup(InnerRect(), 1, 40, 1, 1);
        m_mode->m_status->m_list = m_list;
        AddChild(m_list);
        g_shopFirst = 0;
        Notify(this, 0xF, m_category + m_set * 6, 0);
        break;
    case 0xF:
        g_shopView.Filter(a);
        m_list->Notify(this, 0xE, -1, 0);
        m_list->Clear();
        for (j = 0; j < g_shopView.m_count; j++) {
            int id = g_shopView.m_itemIds[j];
            m_list->Add(g_shopView.m_names[j],
                        g_itemTable.m_items[id]->m_sprite.c_str(),
                        g_shopView.m_prices[j], 0);
        }
        m_list->ScrollTo(g_shopFirst);
        break;
    case 3: {
        m_category = a;
        m_parent->Notify(this, 0xF, a, 0);
        m_list->Notify(this, 2, 0, 0);
        m_list->Notify(this, 0xD, 0, 0);
        std::list<UIObject*>::iterator it = m_children.begin();
        while (it != m_children.end()) {
            UIObject* child = *it;
            child->Notify(this, 4, 0, 0);
            it++;
        }
        g_shopFirst = 0;
        break;
    }
    case 0xE:
        if (a != -1)
            m_parent->Notify(this, 0x11, g_shopView.m_itemIds[a], 0);
        break;
    case 0x12:
        m_parent->Notify(this, 0x14, g_shopView.m_itemIds[a], b > 1 ? b : 1);
        break;
    case 0x1C:
        m_parent->Notify(this, 0x13, 0, 0);
        m_parent->Notify(this, 0xF, m_category + m_set * 6, 0);
        break;
    }
}

void UIBuyShopPanel::OnLeftDown()
{
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();
    UIPanel::OnLeftDown();
}

void UIBuyShopPanel::OnRightDown()
{
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();
    UIPanel::OnRightDown();
    if (m_list->HasSel()) {
        g_desktop->m_menu.Clear();
#if defined(ARC_FAMILY_2001)
        // The 2001 family does not translate.
        g_desktop->m_menu.AddItem(E3_TEXT("5\xb0\xb3 \xbb\xe7\xb1\xe2", "Buy 5"), 0x12, m_list->GetSel(), 5, 1);
        g_desktop->m_menu.AddItem(E3_TEXT("10\xb0\xb3 \xbb\xe7\xb1\xe2", "Buy 10"), 0x12, m_list->GetSel(), 10, 1);
        g_desktop->m_menu.AddItem(E3_TEXT("20\xb0\xb3 \xbb\xe7\xb1\xe2", "Buy 20"), 0x12, m_list->GetSel(), 20, 1);
        g_desktop->m_menu.AddItem(E3_TEXT("50\xb0\xb3 \xbb\xe7\xb1\xe2", "Buy 50"), 0x12, m_list->GetSel(), 50, 1);
        g_desktop->m_menu.AddItem(E3_TEXT("100\xb0\xb3 \xbb\xe7\xb1\xe2", "Buy 100"), 0x12, m_list->GetSel(), 100, 1);
#else
        g_desktop->m_menu.AddItem(Translate("5\xb0\xb3 \xbb\xe7\xb1\xe2"), 0x12, m_list->GetSel(), 5, 1);
        g_desktop->m_menu.AddItem(Translate("10\xb0\xb3 \xbb\xe7\xb1\xe2"), 0x12, m_list->GetSel(), 10, 1);
        g_desktop->m_menu.AddItem(Translate("20\xb0\xb3 \xbb\xe7\xb1\xe2"), 0x12, m_list->GetSel(), 20, 1);
        g_desktop->m_menu.AddItem(Translate("50\xb0\xb3 \xbb\xe7\xb1\xe2"), 0x12, m_list->GetSel(), 50, 1);
        g_desktop->m_menu.AddItem(Translate("100\xb0\xb3 \xbb\xe7\xb1\xe2"), 0x12, m_list->GetSel(), 100, 1);
#endif
        g_desktop->m_menu.Open(x + 15, y + 10, this);
    }
}

void UIInfoPanel::Draw3d(CRC* rc)
{
    UIPanel::Draw3d(rc);
}

void UIInfoPanel::Draw2d(CRC* rc)
{
    UIPanel::Draw2d(rc);
}

void UIInfoPanel::OnLeftDown()
{
    UIPanel::OnLeftDown();
}

void UIInfoPanel::OnRightDown()
{
    UIPanel::OnRightDown();
}

void UIInfoPanel::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    switch (code) {
    case 0xC: {
        if (m_text)
            ShowError("oh no!");
        m_text = new UITextBox;
        RECT rc = InnerRect();
        rc.top -= 10;
        rc.bottom += 10;
        m_text->Setup(rc);
        AddChild(m_text);
        Notify(this, 0xF, 0, 0);
        break;
    }
    case 0xF:
        Notify(this, 0x11, -1, 0);
        break;
    case 0x11:
        if (a == -1)
            break;
        b = b == 0 ? 1 : b;
        if (m_text) {
            char buf[256];
            m_text->Clear();
#if defined(ARC_FAMILY_2001)
            // The 2001 family uses the format as it is (no
            // Translate) and the item key (+0x04).
            sprintf(buf, E3_TEXT("[&s%s&w] \xba\xce\xc7\xc7 : %d", "[&s%s&w] Volume : %d"),
                    g_itemTable.GetItem(a)->m_key.c_str(), g_itemTable.GetItem(a)->m_supplyVolume);
#else
            sprintf(buf, Translate("[&s%s&w] \xba\xce\xc7\xc7 : %d"),
                    g_itemTable.GetItem(a)->m_name.c_str(), g_itemTable.GetItem(a)->m_supplyVolume);
#endif
            m_text->AddText(buf);
            if (a != -1) {
                std::string text = g_itemTable.m_texts[a][b];
                m_text->AddText(text);
            }
            m_text->Notify(this, 2, 0, 0);
            m_text->Notify(this, 0xD, 0, 0);
        }
        break;
    }
}

UIBasketPanel::UIBasketPanel()
{
    m_list = 0;
    Recount();
}

void UIBasketPanel::Add(int id, int half)
{
    BasketEntry et;
    std::vector<BasketEntry>::iterator it = m_entries.begin();
    while (it != m_entries.end()) {
        if (it->m_id == id) {
            it->m_count++;
            Notify(this, 0xF, 0, 0);
            return;
        }
        it++;
    }
    et.m_id = id;
#if defined(ARC_FAMILY_2001)
    // The 2001 family uses the item key (+0x04).
    et.m_name = g_itemTable.m_items[id]->m_key;
#else
    et.m_name = g_itemTable.m_items[id]->m_name;
#endif
    et.m_price = half == 1 ? g_itemTable.m_items[id]->m_price / 2 : g_itemTable.m_items[id]->m_price;
    et.m_count = 1;
    m_entries.push_back(et);
    Notify(this, 0xF, 0, 0);
}

void UIBasketPanel::Remove(int row, int n)
{
    std::vector<BasketEntry>::iterator it = m_entries.begin();
    if (m_entries[row].m_count - n > 0) {
        m_entries[row].m_count -= n;
    } else {
        for (int i = 0; i < row; i++)
            it++;
        m_entries.erase(it);
    }
    Notify(this, 0xF, 0, 0);
}

void UIBasketPanel::Reset()
{
    m_50 = 0;
    m_entries.erase(m_entries.begin(), m_entries.end());
    Notify(this, 0xF, 0, 0);
}

void UIBasketPanel::Buy()
{
    std::vector<BasketEntry>::iterator it = m_entries.begin();
    while (it != m_entries.end()) {
        g_session.AddItem(it->m_id, it->m_count);
        g_session.DropGold(it->m_price * it->m_count);
        it++;
    }
    Reset();
}

void UIBasketPanel::Recount()
{
    std::vector<BasketEntry>::iterator it;
    int capacity = g_session.GetCapacity();
    int carried = g_session.GetCarried();
    m_cost = 0;
    m_free = 0;
    m_weight = 0;
    it = m_entries.begin();
    while (it != m_entries.end()) {
        m_cost += it->m_price * it->m_count;
        m_weight += g_itemTable.m_items[it->m_id]->m_supplyVolume * it->m_count;
        it++;
    }
    m_free = capacity - carried;
}

void UIBasketPanel::Draw3d(CRC* rc)
{
    char buf[12];
    UIPanel::Draw3d(rc);
    rc->DrawSpr(m_desc.m_left, m_desc.m_bottom - 38,
                (CSprRes*)GetResMgr()->Get("system/system.spr"), 0x3B, -1);
    sprintf(buf, "%d ", m_cost);
    DrawSystemTextRight(rc, m_desc.m_left + 60, m_desc.m_bottom - 10, buf, 0);
    rc->DrawSpr(m_desc.m_left + 70, m_desc.m_bottom - 38,
                (CSprRes*)GetResMgr()->Get("system/system.spr"), 0x3C, -1);
    sprintf(buf, "%d/%d", m_weight > 0 ? m_weight : 0, m_free);
    DrawSystemTextRight(rc, m_desc.m_left + 125, m_desc.m_bottom - 10, buf, 0);
}

void UIBasketPanel::Draw2d(CRC* rc)
{
    UIPanel::Draw2d(rc);
}

void UIBasketPanel::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    int codes[3] = { 0x1C, 0x1E, 0x1D };
    char* namesv[3] = { "OK", "Reset", "Close" };
    int i;
    switch (code) {
    case 0xC: {
        if (m_list)
            ShowError("oh no!");
        m_list = new UIShopBox;
        m_list->Setup(InnerRect(), 1, 40, 1, 1);
        AddChild(m_list);
        for (i = 0; i < 3; i++) {
            UIZoomIcon* button = new UIZoomIcon;
            button->Setup(m_desc.m_left + 150 + i * 50, m_desc.m_bottom - 10,
                          "system\\ok_shop.act", "system\\ok_shop.spr", 0, i, namesv[i], codes[i]);
            if (i == 2) {
                UICloseSession* close = new UICloseSession;
                close->Setup(m_desc.m_left + 120 + i * 50, m_desc.m_bottom - 30,
                             m_desc.m_left + 170 + i * 50, m_desc.m_bottom, 0);
                AddChild(close);
            }
            AddChild(button);
        }
        break;
    }
    case 0xF: {
        m_list->Clear();
        Recount();
        std::vector<BasketEntry>::iterator it = m_entries.begin();
        while (it != m_entries.end()) {
            m_list->Add(it->m_name, g_itemTable.m_items[it->m_id]->m_sprite.c_str(),
                        it->m_price, it->m_count);
            it++;
        }
        break;
    }
    case 0xE:
        if (a != -1)
            m_parent->Notify(this, 0x11, m_entries[a].m_id, 0);
        break;
    case 0x12:
        m_parent->Notify(this, 0x15, a, b);
        break;
    case 0x14: {
        int have0 = 0;
        std::vector<BasketEntry>::iterator it = m_entries.begin();
        while (it != m_entries.end()) {
            if (it->m_id == a) {
                have0 = it->m_count;
                break;
            }
            it++;
        }
        if (g_session.GetItemCount(a) + have0 + b >= 256) {
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate.
            g_desktop->m_message.SetText(E3_TEXT("\xb0\xb0\xc0\xba \xbe\xc6\xc0\xcc\xc5\xdb\xc0\xba 256\xb0\xb3 \xc0\xcc\xbb\xf3 \xb0\xa1\xc1\xfa \xbc\xf6 \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9", "You can't have same item more then 256."),
                                         this, 0x1B, 0, 0);
#else
            g_desktop->m_message.SetText(Translate("\xb0\xb0\xc0\xba \xbe\xc6\xc0\xcc\xc5\xdb\xc0\xba 256\xb0\xb3 \xc0\xcc\xbb\xf3 \xb0\xa1\xc1\xfa \xbc\xf6 \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9"),
                                         this, 0x1B, 0, 0);
#endif
            g_desktop->m_message.Show(this, 0, 230, 150);
            break;
        }
        for (int i = 0; i < b; i++)
            Add(a, 0);
        Recount();
        if (g_session.m_money - m_cost < 0 || m_free - m_weight < 0) {
            std::vector<BasketEntry>::iterator it = m_entries.begin();
            while (it != m_entries.end() && m_entries.size()) {
                if (it->m_id == a) {
                    it->m_count -= b;
                    if (it->m_count <= 0)
                        it = m_entries.erase(it);
                    else
                        it++;
                } else {
                    it++;
                }
            }
            if (g_session.m_money < m_cost) {
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate.
                g_desktop->m_message.SetText(E3_TEXT("\xb5\xb7\xc0\xcc \xb8\xf0\xc0\xda\xb6\xf8\xb4\xcf\xb4\xd9", "Need more money."),
                                             this, 0x1B, 0, 0);
#else
                g_desktop->m_message.SetText(Translate("\xb5\xb7\xc0\xcc \xb8\xf0\xc0\xda\xb6\xf8\xb4\xcf\xb4\xd9"),
                                             this, 0x1B, 0, 0);
#endif
                g_desktop->m_message.Show(this, 0, 230, 150);
            } else if (m_free < m_weight) {
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate.
                g_desktop->m_message.SetText(E3_TEXT("\xbc\xd2\xc1\xf6\xb7\xae\xc1\xa6\xc7\xd1 \xc3\xca\xb0\xfa\xc0\xd4\xb4\xcf\xb4\xd9", "Overflow the possession limit"),
                                             this, 0x1B, 0, 0);
#else
                g_desktop->m_message.SetText(Translate("\xbc\xd2\xc1\xf6\xb7\xae\xc1\xa6\xc7\xd1 \xc3\xca\xb0\xfa\xc0\xd4\xb4\xcf\xb4\xd9"),
                                             this, 0x1B, 0, 0);
#endif
                g_desktop->m_message.Show(this, 0, 230, 150);
            }
        }
        Notify(this, 0xF, 0, 0);
        break;
    }
    case 0x1E:
        Reset();
        m_list->Notify(this, 0xD, 0, 0);
        break;
    case 0x15:
        Remove(a, b > 1 ? b : 1);
        break;
    case 0x13:
        Buy();
        m_list->Notify(this, 0xD, 0, 0);
        break;
    case 0x1F: {
        std::vector<BasketEntry>::iterator it = m_entries.begin();
        while (it != m_entries.end()) {
            g_session.AddItem(it->m_id, it->m_count);
            it++;
        }
        Reset();
        break;
    }
    case 0x17:
        m_parent->Notify(this, a, 0, 0);
        break;
    }
}

void UIBasketPanel::OnLeftDown()
{
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIObject* child = *it;
        child->OnLeftDown();
        it++;
    }
}

void UIBasketPanel::OnRightDown()
{
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();
    std::list<UIObject*>::iterator it0 = m_children.begin();
    while (it0 != m_children.end()) {
        UIObject* child = *it0;
        child->OnRightDown();
        it0++;
    }
    if (m_list->HasSel()) {
        g_desktop->m_menu.Clear();
#if defined(ARC_FAMILY_2001)
        // The 2001 family does not translate.
        g_desktop->m_menu.AddItem(E3_TEXT("5\xb0\xb3 \xb4\xfa\xb1\xe2", "Move 5"), 0x12, m_list->GetSel(), 5, 1);
        g_desktop->m_menu.AddItem(E3_TEXT("10\xb0\xb3 \xb4\xfa\xb1\xe2", "Move 10"), 0x12, m_list->GetSel(), 10, 1);
        g_desktop->m_menu.AddItem(E3_TEXT("20\xb0\xb3 \xb4\xfa\xb1\xe2", "Move 20"), 0x12, m_list->GetSel(), 20, 1);
        g_desktop->m_menu.AddItem(E3_TEXT("50\xb0\xb3 \xb4\xfa\xb1\xe2", "Move 50"), 0x12, m_list->GetSel(), 50, 1);
        g_desktop->m_menu.AddItem(E3_TEXT("100\xb0\xb3 \xb4\xfa\xb1\xe2", "Move 100"), 0x12, m_list->GetSel(), 100, 1);
        g_desktop->m_menu.AddItem(E3_TEXT("\xb8\xf0\xb5\xce \xb4\xfa\xb1\xe2", "Move All"), 0x12, m_list->GetSel(), 256, 1);
#else
        g_desktop->m_menu.AddItem(Translate("5\xb0\xb3 \xb4\xfa\xb1\xe2"), 0x12, m_list->GetSel(), 5, 1);
        g_desktop->m_menu.AddItem(Translate("10\xb0\xb3 \xb4\xfa\xb1\xe2"), 0x12, m_list->GetSel(), 10, 1);
        g_desktop->m_menu.AddItem(Translate("20\xb0\xb3 \xb4\xfa\xb1\xe2"), 0x12, m_list->GetSel(), 20, 1);
        g_desktop->m_menu.AddItem(Translate("50\xb0\xb3 \xb4\xfa\xb1\xe2"), 0x12, m_list->GetSel(), 50, 1);
        g_desktop->m_menu.AddItem(Translate("100\xb0\xb3 \xb4\xfa\xb1\xe2"), 0x12, m_list->GetSel(), 100, 1);
        g_desktop->m_menu.AddItem(Translate("\xb8\xf0\xb5\xce \xb4\xfa\xb1\xe2"), 0x12, m_list->GetSel(), 256, 1);
#endif
        g_desktop->m_menu.Open(x + 15, y + 10, this);
    }
}

void UIMoneyPanel::Fetch()
{
    int capacity = g_session.GetCapacity();
    int carried = g_session.GetCarried();
    m_money = g_session.m_money;
    m_carried = carried;
    m_capacity = capacity;
}

void UIMoneyPanel::Draw3d(CRC* rc)
{
    char buf[12];
    Fetch();
    UIPanel::Draw3d(rc);
    rc->DrawSpr(m_desc.m_left, m_desc.m_bottom - 25,
                (CSprRes*)GetResMgr()->Get("system/system.spr"), 0x3B, -1);
    sprintf(buf, "%d ", m_money);
    DrawSystemTextRight(rc, m_desc.m_left + 90, m_desc.m_bottom - 12, buf, 0);
    rc->DrawSpr(m_desc.m_left + 140, m_desc.m_bottom - 25,
                (CSprRes*)GetResMgr()->Get("system/system.spr"), 0x3C, -1);
    sprintf(buf, "%d/%d", m_carried > 0 ? m_carried : 0, m_capacity);
    DrawSystemTextRight(rc, m_desc.m_left + 250, m_desc.m_bottom - 12, buf, 0);
}

// ---------------------------------------------------------------------
// UIStatusPanel

// The portraits' caption. Zero-initialised (= {0}) so it sits in the
// second .bss group after g_storeFirst and g_shopFirst.
// VC6 emits each "" literal
// as its own 4-byte slot in .bss, in source order together with the
// zero-initialised statics; with "" at the 16 uses this file's .bss order
// and spacing equal the original's, starting with the ""
// of UISaveBox::Draw3d.

UIStatusPanel::UIStatusPanel()
{
    Clear();
}

void UIStatusPanel::Fill()
{
    for (int iv = 0; iv < g_session.m_partySize; iv++) {
        int idn = g_session.m_party[iv];
        UIAniIcon* iconm = 0;
        std::list<UIObject*>::iterator itm = m_children.begin();
        while (itm != m_children.end()) {
            UIAniIcon* child = (UIAniIcon*)*itm;
            if (child->m_slot == iv) {
                iconm = child;
                break;
            }
            itm++;
        }

        int sel = m_list->GetSel();
        int itemx = (sel >= 0 && sel < static_cast<int>(g_shopView.m_itemIds.size()))
                        ? g_shopView.m_itemIds[sel]
                        : -1;
        m_now[iv][0] = g_session.m_chars[idn].GetMaxBp();
        m_now[iv][1] = g_session.m_chars[idn].GetAttack();
        m_now[iv][2] = g_session.m_chars[idn].GetDefense();
        m_now[iv][3] = g_session.m_chars[idn].GetSpeed();
        m_now[iv][4] = g_session.m_chars[idn].GetMagicPower();
        m_now[iv][5] = g_session.m_chars[idn].GetCritical();

        if (itemx != -1) {
            CCharRecord tmp(g_session.m_chars[idn]);
            g_session.EquipByType(iv, itemx, &tmp);
            m_after[iv][0] = tmp.GetMaxBp();
            m_after[iv][1] = tmp.GetAttack();
            m_after[iv][2] = tmp.GetDefense();
            m_after[iv][3] = tmp.GetSpeed();
            m_after[iv][4] = tmp.GetMagicPower();
            m_after[iv][5] = tmp.GetCritical();
        } else {
            for (int k = 0; k < 6; k++)
                m_after[iv][k] = m_now[iv][k];
        }

        if (itemx != -1 && m_list->HasSel() && g_session.CanEquip(idn, itemx))
            iconm->Select();
    }
}

void UIStatusPanel::Clear()
{
    for (int k = 0; k < 6; k++) {
        for (int i = 0; i < 6; i++) {
            m_now[i][k] = 0;
            m_after[i][k] = 0;
        }
    }
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        UIIcon* icon = (UIIcon*)*it;
        icon->Deselect();
        it++;
    }
}

void UIStatusPanel::Draw3d(CRC* rc)
{
#if defined(ARC_FAMILY_2001)
    // The 2001 family uses a six-entry table; the glyphs are passed as literals.
    const char* label[6] = { "BP", "ATK", "DEF", "SPD", "MAG", "CRI" };
#else
    // The last three are system font glyphs: up, same, down.
    const char* label[9] = { "BP", "ATK", "DEF", "SPD", "MAG", "CRI",
                             "!", "-", "." };
#endif
    UIPanel::Draw3d(rc);
    for (int i = 0; i < g_session.m_partySize; i++) {
        for (int k = 0; k < 6; k++) {
            int x = m_desc.m_left + i * 100 + 10;
            int y = m_desc.m_top + k * 14 + 5;
            DrawFontText(rc, x, y, label[k], 0);
            DrawFontNumberRight(rc, x + 45, y, m_now[i][k], 1);
            if (m_after[i][k] != m_now[i][k])
                DrawFontNumberRight(rc, x + 75, y, m_after[i][k], 1);
            if (m_after[i][k] < m_now[i][k])
#if defined(ARC_FAMILY_2001)
                DrawSystemText(rc, x + 47, y, ".", 0);
#else
                DrawSystemText(rc, x + 47, y, label[8], 0);
#endif
            else if (m_after[i][k] > m_now[i][k])
#if defined(ARC_FAMILY_2001)
                DrawSystemText(rc, x + 47, y, "!", 0);
#else
                DrawSystemText(rc, x + 47, y, label[6], 0);
#endif
        }
    }
}

void UIStatusPanel::OnLeftDown()
{
}

void UIStatusPanel::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    switch (code) {
    case 0xC: {
        for (int i = 0; i < g_session.m_partySize; i++) {
            UIAniIcon* icon = new UIAniIcon;
            icon->Setup(m_desc.m_left + 10 + i * 100, m_desc.m_bottom - 10,
                        g_session.m_chars[g_session.m_party[i]].m_actName.c_str(),
                        g_session.m_chars[g_session.m_party[i]].m_sprName.c_str(),
                        1, 0, "", -1);
            icon->m_slot = i;
            AddChild(icon);
        }
        Notify(this, 0x11, 0, 0);
        break;
    }
    case 0x11:
        Clear();
        Fill();
        break;
    }
}

// ---------------------------------------------------------------------
// UIPointsPanel (never made)

void UIPointsPanel::FillPoints()
{
    for (int i = 0; i < g_session.m_partySize; i++) {
        int id = g_session.m_party[i];
        int vn[8];
        vn[0] = g_session.m_chars[id].m_maxHp;
        vn[1] = g_session.m_chars[id].m_hp;
        vn[2] = g_session.m_chars[id].m_maxSp1;
        vn[3] = g_session.m_chars[id].m_sp1;
        vn[4] = g_session.m_chars[id].m_maxSp2;
        vn[5] = g_session.m_chars[id].m_sp2;
        vn[6] = g_session.m_chars[id].m_maxSp3;
        vn[7] = g_session.m_chars[id].m_sp3;
        for (int k = 0; k < 8; k++)
            m_points[i][k] = vn[k];
    }
}

void UIPointsPanel::ClearPoints()
{
    for (int k = 0; k < 8; k++) {
        for (int i = 0; i < 6; i++)
            m_points[i][k] = 0;
    }
}

void UIPointsPanel::Draw3d(CRC* rc)
{
    UIPanel::Draw3d(rc);
    const char* label[4] = { "HP", "LSP", "ESP", "PSP" };
    for (int i = 0; i < g_session.m_partySize; i++) {
        for (int k = 0; k < 4; k++) {
            int x = m_desc.m_left + i * 100 + 10;
            int y = m_desc.m_top + k * 14 - 5;
            DrawFontText(rc, x - 10, y, label[k], 1);
            DrawFontNumberRight(rc, x + 40, y, m_points[i][k * 2 + 1], 0);
            DrawFontNumberRight(rc, x + 80, y, m_points[i][k * 2], 0);
            DrawFontText(rc, x + 43, y, "/", 0);
        }
    }
}

void UIPointsPanel::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    switch (code) {
    case 0xF:
        ClearPoints();
        FillPoints();
        break;
    default:
        UIStatusPanel::Notify(sender, code, a, b);
        break;
    }
}

// ---------------------------------------------------------------------
// UIItemPanel

void UIItemPanel::Draw3d(CRC* rc)
{
    UIPanel::Draw3d(rc);
}

void UIItemPanel::Draw2d(CRC* rc)
{
    UIPanel::Draw2d(rc);
}

void UIItemPanel::OnLeftDown()
{
    UIPanel::OnLeftDown();
}

void UIItemPanel::OnRightDown()
{
    UIPanel::OnRightDown();
}

void UIItemPanel::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
}

// ---------------------------------------------------------------------
// UIPartyPanel

void UIPartyPanel::Draw3d(CRC* rc)
{
    UIPanel::Draw3d(rc);
}

void UIPartyPanel::Draw2d(CRC* rc)
{
    UIPanel::Draw2d(rc);
}

void UIPartyPanel::OnLeftDown()
{
    UIPanel::OnLeftDown();
}

void UIPartyPanel::OnRightDown()
{
    UIPanel::OnRightDown();
    m_page++;
    m_page %= 5;
    m_hover = -1;
    Notify(this, 0xF, 0, 0);
}

void UIPartyPanel::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
}

// ---------------------------------------------------------------------
// CCharCard

// Another zeroed global, the start text of a card line.
// = {0}: second .bss group with g_storeFirst, g_shopFirst and the caption.

void CCharCard::Draw(CRC* rc, int mode, int highlighted)
{
    int y0;
    int xs;
    const char* label[4];
    int equip2m[4];
    std::string textv;
    int i;
    RECT frame;
    int equip1[4];
    label[0] = "ATK";
    label[1] = "DEF";
    label[2] = "SPD";
    label[3] = "CRI";
    equip1[0] = g_session.m_chars[m_char].GetEquip7F0();
    equip1[1] = g_session.m_chars[m_char].GetBody();
    equip1[2] = g_session.m_chars[m_char].GetWeapon();
    equip1[3] = g_session.m_chars[m_char].GetShield();
    equip2m[0] = g_session.m_chars[m_char].GetNeck();
    equip2m[1] = g_session.m_chars[m_char].GetAccessory1();
    equip2m[2] = g_session.m_chars[m_char].GetAccessory2();
    equip2m[3] = g_session.m_chars[m_char].GetEquip7F4();
    frame.left = m_x - 20;
    frame.top = m_y - 80;
    frame.right = m_x + 20;
    frame.bottom = m_y - 30;
    if (highlighted)
        rc->DrawFrame(&frame, 0xFFFF0000);
    rc->DrawAct(m_x, m_y, (CActRes*)GetResMgr()->Get(m_act.c_str()),
                (CSprRes*)GetResMgr()->Get(m_spr.c_str()), 1, 0, 1.0f, 0, -1, 1);
    if (mode != 5) {
        DrawFontText(rc, m_x + 15, m_y - 70, "Lv", 1);
        DrawFontNumberRight(rc, m_x + 65, m_y - 70, m_values[8], 0);
    }
    textv = "";
    switch (mode) {
    case 0: {
        for (i = 0; i < 20; i++) {
            textv += toupper(g_session.m_chars[m_char].m_engName[i]);
            if (g_session.m_chars[m_char].m_engName[i + 1] == 0)
                continue;
        }
        DrawFontText(rc, m_x, m_y - 20, textv.c_str(), 1);
        break;
    }
    case 1: {
        for (i = 0; i < 4; i++) {
            xs = m_x - 20;
            y0 = m_y + i * 14 - 35;
            DrawFontNumberRight(rc, xs + 40, y0, m_values[i * 2 + 1],
                                m_values[i * 2 + 1] < m_values[i * 2] * 20 / 100);
            DrawFontNumberRight(rc, xs + 80, y0, m_values[i * 2],
                                m_values[i * 2 + 1] < m_values[i * 2] * 20 / 100);
            DrawFontText(rc, xs + 43, y0, "/",
                         m_values[i * 2 + 1] < m_values[i * 2] * 20 / 100);
        }
        break;
    }
    case 2: {
        for (i = 0; i < 4; i++) {
            xs = m_x - 20;
            y0 = m_y + i * 14 - 35;
            DrawFontText(rc, xs, y0, label[i], 1);
            DrawFontNumberRight(rc, xs + 80, y0, m_values[i], 0);
        }
        break;
    }
    case 3: {
        for (i = 0; i < 4; i++) {
            xs = m_x - 20;
            y0 = m_y + i * 14 - 35;
            textv = g_itemTable.m_names[equip1[i]].name2;
            DrawFontText(rc, xs, y0, textv.c_str(), 1);
        }
        break;
    }
    case 4: {
        for (i = 0; i < 4; i++) {
            xs = m_x - 20;
            y0 = m_y + i * 14 - 35;
            textv = g_itemTable.m_names[equip2m[i]].name2;
            DrawFontText(rc, xs, y0, textv.c_str(), 1);
        }
        break;
    }
    }
}

// ---------------------------------------------------------------------
// UIInnPartyPanel

void UIInnPartyPanel::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    switch (code) {
    case 0xC: {
        UIZoomIcon* button = new UIZoomIcon;
        button->Setup(m_desc.m_right, m_desc.m_top + 10, "system\\ok_shop.act",
                      "system\\ok_shop.spr", 0, 2, "Close", -1);
        AddChild(button);
        UICloseSession* close = new UICloseSession;
        close->Setup(m_desc.m_right - 20, m_desc.m_top - 10,
                     m_desc.m_right, m_desc.m_top + 10, 0);
        AddChild(close);
        m_page = 0;
        Notify(this, 0xF, 0, 0);
        break;
    }
    case 0xF:
        m_cards.erase(m_cards.begin(), m_cards.end());
        Fill();
        break;
    case 0x12:
        if (g_session.m_partySize >= 6)
            break;
        g_gameFrame->GetWorld()->RemoveParty();
        g_session.GetupPlayer(g_session.m_bench[a]);
        g_gameFrame->GetWorld()->SpawnParty();
        m_parent->Notify(this, 0xF, 0, 0);
        m_hover = -1;
        break;
    }
}

void UIInnPartyPanel::Fill()
{
    for (int i = 0; i < g_session.m_benchSize; i++) {
        int index = g_session.m_bench[i];
        int j;
        int points[10] = {
            g_session.m_chars[index].m_maxHp, g_session.m_chars[index].m_hp,
            g_session.m_chars[index].m_maxSp1, g_session.m_chars[index].m_sp1,
            g_session.m_chars[index].m_maxSp2, g_session.m_chars[index].m_sp2,
            g_session.m_chars[index].m_maxSp3, g_session.m_chars[index].m_sp3
        };
        int status[4] = {
            g_session.m_chars[index].GetAttack(), g_session.m_chars[index].GetDefense(),
            g_session.m_chars[index].GetSpeed(), g_session.m_chars[index].GetCritical()
        };
        CCharCard card;
        card.m_char = index;
        switch (m_page) {
        case 1: {
            // Ten values; the last two are overwritten just below.
            for (j = 0; j < 10; j++)
                card.m_values[j] = points[j];
            break;
        }
        case 2: {
            for (int j = 0; j < 4; j++)
                card.m_values[j] = status[j];
            break;
        }
        }
        card.m_values[8] = g_session.m_chars[index].m_level;
        card.m_values[9] = g_session.m_chars[index].GetExp();
        card.m_x = i % 5 * (Width() / 5) + m_desc.m_left + 40;
        card.m_y = i / 5 * (Height() / 2) + m_desc.m_top + 100;
        card.m_act = g_session.m_chars[index].m_actName;
        card.m_spr = g_session.m_chars[index].m_sprName;
        m_cards.push_back(card);
    }
}

int UIInnPartyPanel::HitCard()
{
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();
    int col = 0;
    if (x < m_desc.m_left || x > m_desc.m_right || y < m_desc.m_top || y > m_desc.m_bottom)
        return -1;
    for (int i = 0; i < 5; i++) {
        if (x > m_desc.m_left + Width() / 5 * i)
            col++;
    }
    int n = (y - m_desc.m_top) / (Height() / 2) * 5 + col - 1;
    if (n < g_session.m_benchSize)
        return n;
    return -1;
}

void UIInnPartyPanel::Draw3d(CRC* rc)
{
    UIPartyPanel::Draw3d(rc);
    int i = 0;
    std::vector<CCharCard>::iterator it = m_cards.begin();
    while (it != m_cards.end()) {
        it->Draw(rc, m_page, i == m_hover);
        i++;
        it++;
    }
}

void UIInnPartyPanel::OnLeftDown()
{
    int old = m_hover;
    m_hover = HitCard();
    if (m_hover != -1) {
        Notify(this, 0xE, m_hover, 0);
        if (m_hover == old)
            Notify(this, 0x12, m_hover, 0);
    }
    UIPartyPanel::OnLeftDown();
}

// ---------------------------------------------------------------------
// UICurPartyPanel

void UICurPartyPanel::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    switch (code) {
    case 0xC:
        m_page = 0;
        Notify(this, 0xF, 0, 0);
        break;
    case 0xF:
        m_cards.erase(m_cards.begin(), m_cards.end());
        Fill();
        break;
    case 0x12:
        if (g_session.m_partySize == 1)
            break;
        g_gameFrame->GetWorld()->RemoveParty();
        g_session.WaitPlayer(g_session.m_party[a]);
        g_gameFrame->GetWorld()->SpawnParty();
        m_parent->Notify(this, 0xF, 0, 0);
        m_hover = -1;
        break;
    }
}

void UICurPartyPanel::Fill()
{
    for (int i = 0; i < g_session.m_partySize; i++) {
        int id = g_session.m_party[i];
        int statsv[4];
        int points[10] = {
            g_session.m_chars[id].m_maxHp, g_session.m_chars[id].m_hp,
            g_session.m_chars[id].m_maxSp1, g_session.m_chars[id].m_sp1,
            g_session.m_chars[id].m_maxSp2, g_session.m_chars[id].m_sp2,
            g_session.m_chars[id].m_maxSp3, g_session.m_chars[id].m_sp3
        };
        statsv[0] = g_session.m_chars[id].GetAttack();
        statsv[1] = g_session.m_chars[id].GetDefense();
        statsv[2] = g_session.m_chars[id].GetSpeed();
        statsv[3] = g_session.m_chars[id].GetCritical();
        int k;
        CCharCard cardv;
        cardv.m_char = id;
        switch (m_page) {
        case 1:
            for (k = 0; k < 8; k++)
                cardv.m_values[k] = points[k];
            break;
        case 2:
            for (k = 0; k < 4; k++)
                cardv.m_values[k] = statsv[k];
            break;
        }
        cardv.m_values[8] = g_session.m_chars[id].m_level;
        cardv.m_values[9] = g_session.m_chars[id].GetExp();
        cardv.m_x = i % 6 * (Width() / 6) + m_desc.m_left + 40;
        cardv.m_y = m_desc.m_top + 70;
        cardv.m_act = g_session.m_chars[id].m_actName;
        cardv.m_spr = g_session.m_chars[id].m_sprName;
        m_cards.push_back(cardv);
    }
}

void UICurPartyPanel::Draw3d(CRC* rc)
{
    UIPartyPanel::Draw3d(rc);
    int i = 0;
    std::vector<CCharCard>::iterator it = m_cards.begin();
    while (it != m_cards.end()) {
        it->Draw(rc, m_page, i == m_hover);
        i++;
        it++;
    }
}

int UICurPartyPanel::HitCard()
{
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();
    int col = 0;
    if (x < m_desc.m_left || x > m_desc.m_right || y < m_desc.m_top || y > m_desc.m_bottom)
        return -1;
    for (int i = 0; i < 6; i++) {
        if (x > m_desc.m_left + Width() / 6 * i)
            col++;
    }
    int n = col - 1;
    if (n < g_session.m_partySize)
        return n;
    return -1;
}

void UICurPartyPanel::OnLeftDown()
{
    int old = m_hover;
    m_hover = HitCard();
    if (m_hover != -1) {
        Notify(this, 0xE, m_hover, 0);
        if (m_hover == old)
            Notify(this, 0x12, m_hover, 0);
    }
    UIPartyPanel::OnLeftDown();
}

// ---------------------------------------------------------------------
// UIInnItemPanel

void UIInnItemPanel::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    int firstt;
    int i;

    switch (code) {
    case 0xC:
        m_category = 0xF;
        if (m_list)
            ShowError("oh no!");
        m_list = new UIListBox;
        m_list->Setup(InnerRect(), 1, 40, 1, 1);
        AddChild(m_list);
        g_storeFirst = 0;
    case 0xF:
        m_category = a;
        g_items.Build(m_category, 1);
        m_list->Notify(this, 0xE, -1, 0);
        firstt = m_list->GetFirst();
        m_list->Clear();
        for (i = 0; i < g_items.m_count; i++) {
            m_list->Add(g_items.m_names[i],
                        g_itemTable.m_items[g_items.m_ids[i]]->m_sprite.c_str(),
                        g_items.m_counts[i], 0);
        }
        m_list->ScrollTo(firstt);
        break;
    case 0xE:
        g_items.Build(m_category, 1);
        if (a != -1 && g_items.m_count > 0)
            m_parent->Notify(this, 0x11, g_items.m_ids[a], 0);
        break;
    case 0x12:
        if (g_session.GetItemCount(g_items.m_ids[a])
                + min(g_session.GetStoredCount(g_items.m_ids[a]), b > 1 ? b : 1) >= 256) {
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate.
            g_desktop->m_message.SetText(E3_TEXT("\xb0\xb0\xc0\xba \xbe\xc6\xc0\xcc\xc5\xdb\xc0\xba 256\xb0\xb3 \xc0\xcc\xbb\xf3 \xb0\xa1\xc1\xfa \xbc\xf6 \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9", "You can't have same item more then 256."),
                                         this, 0x1B, 0, 0);
#else
            g_desktop->m_message.SetText(Translate("\xb0\xb0\xc0\xba \xbe\xc6\xc0\xcc\xc5\xdb\xc0\xba 256\xb0\xb3 \xc0\xcc\xbb\xf3 \xb0\xa1\xc1\xfa \xbc\xf6 \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9"),
                                         this, 0x1B, 0, 0);
#endif
            g_desktop->m_message.Show(this, 0, 230, 150);
            break;
        }
        g_session.TakeOutItem(g_items.m_ids[a], b > 1 ? b : 1);
        m_parent->Notify(this, 0xF, m_category, 0);
        break;
    default:
        UIItemPanel::Notify(sender, code, a, b);
        break;
    }
}

void UIInnItemPanel::OnRightDown()
{
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();
    UIPanel::OnRightDown();
    if (m_list->HasSel()) {
        g_desktop->m_menu.Clear();
#if defined(ARC_FAMILY_2001)
        // The 2001 family does not translate, and the inn uses the basket's
        // "remove" texts (N\xb0\xb3 \xb4\xfa\xb1\xe2, \xb8\xf0\xb5\xce \xb4\xfa\xb1\xe2), the literals of UIBasketPanel's menu.
        g_desktop->m_menu.AddItem(E3_TEXT("5\xb0\xb3 \xb4\xfa\xb1\xe2", "Move 5"), 0x12, m_list->GetSel(), 5, 1);
        g_desktop->m_menu.AddItem(E3_TEXT("10\xb0\xb3 \xb4\xfa\xb1\xe2", "Move 10"), 0x12, m_list->GetSel(), 10, 1);
        g_desktop->m_menu.AddItem(E3_TEXT("20\xb0\xb3 \xb4\xfa\xb1\xe2", "Move 20"), 0x12, m_list->GetSel(), 20, 1);
        g_desktop->m_menu.AddItem(E3_TEXT("50\xb0\xb3 \xb4\xfa\xb1\xe2", "Move 50"), 0x12, m_list->GetSel(), 50, 1);
        g_desktop->m_menu.AddItem(E3_TEXT("100\xb0\xb3 \xb4\xfa\xb1\xe2", "Move 100"), 0x12, m_list->GetSel(), 100, 1);
        g_desktop->m_menu.AddItem(E3_TEXT("\xb8\xf0\xb5\xce \xb4\xfa\xb1\xe2", "Move All"), 0x12, m_list->GetSel(), 0x100, 1);
#else
        g_desktop->m_menu.AddItem(Translate("5\xb0\xb3 \xb2\xa8\xb3\xbb\xb1\xe2"), 0x12, m_list->GetSel(), 5, 1);
        g_desktop->m_menu.AddItem(Translate("10\xb0\xb3 \xb2\xa8\xb3\xbb\xb1\xe2"), 0x12, m_list->GetSel(), 10, 1);
        g_desktop->m_menu.AddItem(Translate("20\xb0\xb3 \xb2\xa8\xb3\xbb\xb1\xe2"), 0x12, m_list->GetSel(), 20, 1);
        g_desktop->m_menu.AddItem(Translate("50\xb0\xb3 \xb2\xa8\xb3\xbb\xb1\xe2"), 0x12, m_list->GetSel(), 50, 1);
        g_desktop->m_menu.AddItem(Translate("100\xb0\xb3 \xb2\xa8\xb3\xbb\xb1\xe2"), 0x12, m_list->GetSel(), 100, 1);
        g_desktop->m_menu.AddItem(Translate("\xb8\xf0\xb5\xce \xb2\xa8\xb3\xbb\xb1\xe2"), 0x12, m_list->GetSel(), 0x100, 1);
#endif
        g_desktop->m_menu.Open(x + 15, y + 10, this);
    }
}

// ---------------------------------------------------------------------
// UIPartyItemPanel

void UIPartyItemPanel::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    char* namesv[3] = { E3_TEXT("\xbe\xc6\xc0\xcc\xc5\xdb", "Item"), E3_TEXT("\xc0\xe5 \xba\xf1", "Equipment"), E3_TEXT("\xb8\xf0\xb5\xce\xba\xb8\xb1\xe2", "All") };
    int i;
    int j;

    switch (code) {
    case 0xC: {
        m_category = 0xF;
        for (j = 0; j < 3; j++) {
            UIRadioBtn* btn = new UIRadioBtn;
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate (the argument is passed as is).
            btn->Setup(m_desc.m_left + j * 90, m_desc.m_bottom - 30, namesv[j], j, 0);
#else
            btn->Setup(m_desc.m_left + j * 90, m_desc.m_bottom - 30, Translate(namesv[j]), j, 0);
#endif
            AddChild(btn);
            if (j == 2)
                btn->Check();
        }
        if (m_list)
            ShowError("oh no!");
        m_list = new UIListBox;
        m_list->Setup(InnerRect(), 1, 40, 1, 1);
        AddChild(m_list);
        UIZoomIcon* button = new UIZoomIcon;
        button->Setup(m_desc.m_right, m_desc.m_top + 10,
                      "system\\ok_shop.act", "system\\ok_shop.spr", 0, 2, "Close", -1);
        AddChild(button);
        UICloseSession* close = new UICloseSession;
        close->Setup(m_desc.m_right - 20, m_desc.m_top - 10,
                     m_desc.m_right + 30, m_desc.m_top + 10, 0);
        AddChild(close);
        m_parent->Notify(this, 0xF, m_category, 0);
        break;
    }
    case 3: {
        m_list->Notify(this, 2, 0, 0);
        m_list->Notify(this, 0xD, 0, 0);
        m_category = a * 5 + 5;
        std::list<UIObject*>::iterator it = m_children.begin();
        while (it != m_children.end()) {
            UIObject* child = *it;
            child->Notify(this, 4, 0, 0);
            it++;
        }
        g_storeFirst = 0;
        m_parent->Notify(this, 0xF, m_category, 0);
        break;
    }
    case 0xF:
        g_items.Build(a, 0);
        m_list->Notify(this, 0xE, -1, 0);
        m_list->Clear();
        for (i = 0; i < g_items.m_count; i++) {
            m_list->Add(g_items.m_names[i],
                        g_itemTable.m_items[g_items.m_ids[i]]->m_sprite.c_str(),
                        g_items.m_counts[i], 0);
        }
        m_list->ScrollTo(g_storeFirst);
        break;
    case 0xE:
        g_items.Build(m_category, 0);
        if (a != -1 && g_items.m_count > 0)
            m_parent->Notify(this, 0x11, g_items.m_ids[a], 0);
        break;
    case 0x12:
        if (g_itemTable.m_items[g_items.m_ids[a]]->m_type == 0xE) {
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate.
            g_desktop->m_message.SetText(E3_TEXT("\xba\xb8\xb0\xfc\xc7\xd2 \xbc\xf6 \xbe\xf8\xb4\xc2 \xbe\xc6\xc0\xcc\xc5\xdb\xc0\xd4\xb4\xcf\xb4\xd9", "You can't carry it."),
                                         this, 0x1B, 0, 0);
#else
            g_desktop->m_message.SetText(Translate("\xba\xb8\xb0\xfc\xc7\xd2 \xbc\xf6 \xbe\xf8\xb4\xc2 \xbe\xc6\xc0\xcc\xc5\xdb\xc0\xd4\xb4\xcf\xb4\xd9"),
                                         this, 0x1B, 0, 0);
#endif
            g_desktop->m_message.Show(this, 0, 230, 150);
        } else {
            g_session.StoreItem(g_items.m_ids[a], b > 1 ? b : 1);
            g_storeFirst = m_list->GetFirst();
            m_parent->Notify(this, 0xF, m_category, 0);
        }
        break;
    default:
        UIItemPanel::Notify(sender, code, a, b);
        break;
    }
}

void UIPartyItemPanel::Draw3d(CRC* rc)
{
    char buf[12];
    UIItemPanel::Draw3d(rc);
    Fetch();
    rc->DrawSpr(m_desc.m_left, m_desc.m_top - 2,
                (CSprRes*)GetResMgr()->Get("system/system.spr"), 0x3B, -1);
    sprintf(buf, "%d ", m_money);
    DrawSystemTextRight(rc, m_desc.m_left + 60, m_desc.m_top + 10, buf, 0);
    rc->DrawSpr(m_desc.m_left + 80, m_desc.m_top - 2,
                (CSprRes*)GetResMgr()->Get("system/system.spr"), 0x3C, -1);
    sprintf(buf, "%d/%d", m_carried > 0 ? m_carried : 0, m_capacity);
    DrawSystemTextRight(rc, m_desc.m_left + 160, m_desc.m_top + 10, buf, 0);
}

void UIPartyItemPanel::Fetch()
{
    int capacity = g_session.GetCapacity();
    int carried = g_session.GetCarried();
    m_money = g_session.m_money;
    m_carried = carried;
    m_capacity = capacity;
}

void UIPartyItemPanel::OnRightDown()
{
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();
    UIPanel::OnRightDown();
    if (m_list->HasSel()) {
        g_desktop->m_menu.Clear();
#if defined(ARC_FAMILY_2001)
        // The 2001 family does not translate.
        g_desktop->m_menu.AddItem(E3_TEXT("5\xb0\xb3 \xba\xb8\xb0\xfc", "KEEP 5"), 0x12, m_list->GetSel(), 5, 1);
        g_desktop->m_menu.AddItem(E3_TEXT("10\xb0\xb3 \xba\xb8\xb0\xfc", "KEEP 10"), 0x12, m_list->GetSel(), 10, 1);
        g_desktop->m_menu.AddItem(E3_TEXT("20\xb0\xb3 \xba\xb8\xb0\xfc", "KEEP 20"), 0x12, m_list->GetSel(), 20, 1);
        g_desktop->m_menu.AddItem(E3_TEXT("50\xb0\xb3 \xba\xb8\xb0\xfc", "KEEP 50"), 0x12, m_list->GetSel(), 50, 1);
        g_desktop->m_menu.AddItem(E3_TEXT("100\xb0\xb3 \xba\xb8\xb0\xfc", "KEEP 100"), 0x12, m_list->GetSel(), 100, 1);
        g_desktop->m_menu.AddItem(E3_TEXT("\xb8\xf0\xb5\xce \xba\xb8\xb0\xfc", "KEEP ALL"), 0x12, m_list->GetSel(), 0x100, 1);
#else
        g_desktop->m_menu.AddItem(Translate("5\xb0\xb3 \xba\xb8\xb0\xfc"), 0x12, m_list->GetSel(), 5, 1);
        g_desktop->m_menu.AddItem(Translate("10\xb0\xb3 \xba\xb8\xb0\xfc"), 0x12, m_list->GetSel(), 10, 1);
        g_desktop->m_menu.AddItem(Translate("20\xb0\xb3 \xba\xb8\xb0\xfc"), 0x12, m_list->GetSel(), 20, 1);
        g_desktop->m_menu.AddItem(Translate("50\xb0\xb3 \xba\xb8\xb0\xfc"), 0x12, m_list->GetSel(), 50, 1);
        g_desktop->m_menu.AddItem(Translate("100\xb0\xb3 \xba\xb8\xb0\xfc"), 0x12, m_list->GetSel(), 100, 1);
        g_desktop->m_menu.AddItem(Translate("\xb8\xf0\xb5\xce \xba\xb8\xb0\xfc"), 0x12, m_list->GetSel(), 0x100, 1);
#endif
        g_desktop->m_menu.Open(x + 15, min(y + 10, 360), this);
    }
}

// ---------------------------------------------------------------------
// UIBitmapPanel

void UIBitmapPanel::Draw2d(CRC* rc)
{
    DrawBitmap(rc, m_desc.m_left - 15, m_desc.m_top - 15, m_bitmap.c_str(), 1, 0xFFFFFF);
    UIPanel::Draw2d(rc);
}

// ---------------------------------------------------------------------
// UISaveInfoPanel, UILoadInfoPanel

void UISaveInfoPanel::Draw2d(CRC* rc)
{
    char path2[100];
    char money[20];
    FILE* fp;
    int x;

    sprintf(path2, "%s..\\Save\\%d.srs", g_dataPath, m_record.m_playTime);
    RECT inner = InnerRect();
    x = inner.left;
    int y = inner.bottom + 20;
    UIPanel::Draw2d(rc);
    fp = fopen(path2, "rb");
    if (fp == NULL)
        return;
    fclose(fp);
    if (m_record.m_playTime == -1) {
        rc->DrawThumbnail(inner.left, inner.top, 0);
        return;
    }
    rc->DrawThumbnail(inner.left, inner.top, path2);
    sprintf(money, "%d", m_record.m_money);
#if defined(ARC_FAMILY_2001)
    // The 2001 family does not translate.
    rc->DrawStringInv(x, y + 100, E3_TEXT("\xbc\xd2\xc1\xf6\xb1\xdd", "Money"), 0, 255, 255, 255);
#else
    rc->DrawStringInv(x, y + 100, Translate("\xbc\xd2\xc1\xf6\xb1\xdd"), 0, 255, 255, 255);
#endif
    rc->DrawStringRight(x + 220, y + 100, money, 0, 255, 255, 255);
}

void UISaveInfoPanel::Draw3d(CRC* rc)
{
    int j;
    int y;
    int i;
    int x;

    UIPanel::Draw3d(rc);
    RECT inner = InnerRect();
    char text[20];
    CSprRes* icons2;
    if (m_record.m_playTime == -1)
        return;
    x = inner.left;
    y = inner.bottom + 20;
    icons2 = (CSprRes*)GetResMgr()->Get("system/playericon.spr");
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 3; j++) {
            if (m_record.m_partySize == i * 3 + j)
                return;
            rc->DrawSpr(x + j * 80, y + i * 50, icons2, m_record.m_party[i * 3 + j] * 2, -1);
            sprintf(text, "Lv %d", m_record.m_level[i * 3 + j]);
            DrawFontText(rc, x + j * 80 + 35, y + i * 50 + 40, text, 0);
        }
    }
}

void UISaveInfoPanel::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    int codes[3] = { 0x1C, 0x1D, 0x1F };
    char* namesv[3] = { "Save", "Delete", "Close" };
    int i;
    switch (code) {
    case 0xC: {
        for (i = 0; i < 3; i++) {
            UIZoomIcon* button = new UIZoomIcon;
            button->Setup(m_desc.m_left + 50 + i * 80, m_desc.m_bottom - 10,
                          "system\\ok_shop.act", "system\\ok_shop.spr", 0, i, namesv[i], codes[i]);
            if (i == 2) {
                UICloseSession* close = new UICloseSession;
                close->Setup(m_desc.m_left + 30 + i * 80, m_desc.m_bottom - 30,
                             m_desc.m_left + 70 + i * 80, m_desc.m_bottom, 0);
                AddChild(close);
            }
            AddChild(button);
        }
        m_record.m_playTime = -1;
        break;
    }
    case 0x17:
        m_parent->Notify(this, a, 0, 0);
        break;
    case 0x11:
        if (a == -1)
            m_record.m_playTime = -1;
        else
            memcpy(&m_record, (void*)a, sizeof(CSaveRecord));
        break;
    }
}

void UILoadInfoPanel::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    int codes[3] = { 0x1C, 0x1D, 0x1F };
    char* namesv[3] = { "Load", "Delete", "Close" };
    int i;
    switch (code) {
    case 0xC: {
        for (i = 0; i < 3; i++) {
            UIZoomIcon* button = new UIZoomIcon;
            button->Setup(m_desc.m_left + 50 + i * 80, m_desc.m_bottom - 10,
                          "system\\ok_shop.act", "system\\ok_shop.spr", 0, i, namesv[i], codes[i]);
            if (i == 2) {
                UICloseSession* close = new UICloseSession;
                close->Setup(m_desc.m_left + 30 + i * 80, m_desc.m_bottom - 30,
                             m_desc.m_left + 70 + i * 80, m_desc.m_bottom, 0);
                AddChild(close);
            }
            AddChild(button);
        }
        m_record.m_playTime = -1;
        break;
    }
    case 0x17:
        m_parent->Notify(this, a, 0, 0);
        break;
    case 0x11:
        if (a == -1)
            m_record.m_playTime = -1;
        else
            memcpy(&m_record, (void*)a, sizeof(CSaveRecord));
        break;
    }
}

// ---------------------------------------------------------------------
// UISaveListPanel

void UISaveListPanel::Draw2d(CRC* rc)
{
    UIPanel::Draw2d(rc);
}

void UISaveListPanel::OnRightDown()
{
    UIPanel::OnRightDown();
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();
    if (m_list->HasSel() && m_list->GetSel() > 0) {
        g_desktop->m_menu.Clear();
#if defined(ARC_FAMILY_2001)
        // The 2001 family does not translate.
        g_desktop->m_menu.AddItem(E3_TEXT("\xb5\xa4\xbe\xee\xbe\xb2\xb1\xe2", "Overwrite"), 0x1C, 0, 0, 1);
        g_desktop->m_menu.AddItem(E3_TEXT("\xc1\xf6\xbf\xec\xb1\xe2", "Delete"), 0x1D, 0, 0, 1);
#else
        g_desktop->m_menu.AddItem(Translate("\xb5\xa4\xbe\xee\xbe\xb2\xb1\xe2"), 0x1C, 0, 0, 1);
        g_desktop->m_menu.AddItem(Translate("\xc1\xf6\xbf\xec\xb1\xe2"), 0x1D, 0, 0, 1);
#endif
        g_desktop->m_menu.Open(x + 15, y + 10, this);
    }
}

// The zeroed global the "new save" row takes as its icon.

void UISaveListPanel::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    std::string name;

    switch (code) {
    case 0xC:
        m_4C = 0;
        m_list = new UISaveBox;
        m_list->Setup(InnerRect(), 1, 45, 1, 0);
        m_list->SetRowH(50);
        AddChild(m_list);
        m_names.Load();
        m_saves.ReadIndex();
        Notify(this, 0xF, 0, 0);
        break;
    case 0xF: {
        m_list->Clear();
        m_list->Add("N E W   S A V E", "", -1, 0);
        std::list<CSaveRecord>::iterator it = m_saves.m_list.begin();
        while (it != m_saves.m_list.end()) {
            name = m_names.Lookup(it->m_map);
            m_list->Add(name, g_session.m_chars[it->m_party[0]].m_engName,
                        it->m_playTime, it->m_varCount);
            it++;
        }
        if (m_list->HasRows())
            Notify(this, 0xE, 0, 0);
        else
            Notify(this, 0xE, -1, 0);
        break;
    }
    case 0xE:
        if (a != 0 && a != -1) {
            int n = a - 1;
            m_saves.m_selected = n;
            int i = 0;
            std::list<CSaveRecord>::iterator pv = m_saves.m_list.begin();
            CSaveRecord record2;
            while (pv != m_saves.m_list.end()) {
                if (i == n) {
                    record2 = *pv;
                    m_parent->Notify(this, 0x11, (intptr_t)&record2, 0);
                    return;
                }
                pv++;
                i++;
            }
        } else {
            m_saves.m_selected = -1;
            m_parent->Notify(this, 0x11, -1, 0);
        }
        break;
    case 0x12:
        Notify(this, 0x1C, 0, 0);
        break;
    case 0x1D:
        if (m_list->HasSel() && m_list->GetSel() > 0) {
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate.
            g_desktop->m_message.SetText(E3_TEXT("\xc0\xcc GAME\xc0\xbb \xc1\xf6\xbf\xec\xbd\xc3\xb0\xda\xbd\xc0\xb4\xcf\xb1\xee?", "Are you really delete it ?"), this, 0x1A, 0, 0);
#else
            g_desktop->m_message.SetText(Translate("\xc0\xcc GAME\xc0\xbb \xc1\xf6\xbf\xec\xbd\xc3\xb0\xda\xbd\xc0\xb4\xcf\xb1\xee?"), this, 0x1A, 0, 0);
#endif
            g_desktop->m_message.Show(this, 1, 230, 150);
        } else {
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate.
            g_desktop->m_message.SetText(E3_TEXT("\xbc\xb1\xc5\xc3\xb5\xc8 GAME\xc0\xcc \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9", "Please select game slot."), this, 0x1B, 0, 0);
#else
            g_desktop->m_message.SetText(Translate("\xbc\xb1\xc5\xc3\xb5\xc8 GAME\xc0\xcc \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9"), this, 0x1B, 0, 0);
#endif
            g_desktop->m_message.Show(this, 0, 230, 150);
        }
        break;
    case 0x1C:
        if (m_list->HasSel() && m_list->GetSel() > 0) {
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate.
            g_desktop->m_message.SetText(E3_TEXT("\xc0\xcc GAME\xbf\xa1 \xb5\xa4\xbe\xee \xbe\xb2\xb0\xda\xbd\xc0\xb4\xcf\xb1\xee?", "Really overwrite this game ?"), this, 0x18, 0, 0);
#else
            g_desktop->m_message.SetText(Translate("\xc0\xcc GAME\xbf\xa1 \xb5\xa4\xbe\xee \xbe\xb2\xb0\xda\xbd\xc0\xb4\xcf\xb1\xee?"), this, 0x18, 0, 0);
#endif
            g_desktop->m_message.Show(this, 1, 230, 150);
        } else {
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate.
            g_desktop->m_message.SetText(E3_TEXT("\xbb\xf5\xb7\xce GAME\xc0\xbb \xc0\xfa\xc0\xe5 \xc7\xcf\xb0\xda\xbd\xc0\xb4\xcf\xb1\xee?", "Save game to new slot ?"), this, 0x18, 0, 0);
#else
            g_desktop->m_message.SetText(Translate("\xbb\xf5\xb7\xce GAME\xc0\xbb \xc0\xfa\xc0\xe5 \xc7\xcf\xb0\xda\xbd\xc0\xb4\xcf\xb1\xee?"), this, 0x18, 0, 0);
#endif
            g_desktop->m_message.Show(this, 1, 230, 150);
        }
        break;
    case 0x1A:
        m_saves.Delete();
        m_saves.WriteIndex();
        Notify(this, 0xF, 0, 0);
        break;
    case 0x18: {
        int isNew;
        if (m_list->GetSel() == 0 || !m_list->HasSel())
            isNew = 1;
        else
            isNew = 0;
        m_saves.Save(g_gameFrame->GetRC(), isNew);
        m_saves.WriteIndex();
        Notify(this, 0xF, 0, 0);
        break;
    }
    }
}

// ---------------------------------------------------------------------
// UILoadListPanel

void UILoadListPanel::OnRightDown()
{
    UIPanel::OnRightDown();
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();
    if (m_list->HasSel()) {
        g_desktop->m_menu.Clear();
#if defined(ARC_FAMILY_2001)
        // The 2001 family does not translate, and "\xc0\xd0 \xb1\xe2" has a space.
        g_desktop->m_menu.AddItem(E3_TEXT("\xc0\xd0 \xb1\xe2", "Read"), 0x1C, 0, 0, 1);  // E3: "Read" (0x5A9B4B)
        g_desktop->m_menu.AddItem(E3_TEXT("\xc1\xf6\xbf\xec\xb1\xe2", "Delete"), 0x1D, 0, 0, 1);
#else
        g_desktop->m_menu.AddItem(Translate("\xc0\xd0\xb1\xe2"), 0x1C, 0, 0, 1);
        g_desktop->m_menu.AddItem(Translate("\xc1\xf6\xbf\xec\xb1\xe2"), 0x1D, 0, 0, 1);
#endif
        g_desktop->m_menu.Open(x + 15, y + 10, this);
    }
}

void UILoadListPanel::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    std::string name;

    switch (code) {
    case 0xF: {
        m_list->Clear();
        std::list<CSaveRecord>::iterator it = m_saves.m_list.begin();
        while (it != m_saves.m_list.end()) {
            name = m_names.Lookup(it->m_map);
            m_list->Add(name, g_session.m_chars[it->m_party[0]].m_engName,
                        it->m_playTime, 0);
            it++;
        }
        if (m_list->HasRows())
            Notify(this, 0xE, 0, 0);
        else
            Notify(this, 0xE, -1, 0);
        if (m_saves.m_list.size() == 0) {
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate, and the text ends with a full
            // stop.
            g_desktop->m_message.SetText(E3_TEXT("\xc0\xfa\xc0\xe5\xb5\xc8 GAME\xc0\xcc \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9.", "There are no saved game."), this, 0x21, 0, 0);
#else
            g_desktop->m_message.SetText(Translate("\xc0\xfa\xc0\xe5\xb5\xc8 GAME\xc0\xcc \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9"), this, 0x21, 0, 0);
#endif
            g_desktop->m_message.Show(this, 0, 230, 150);
        }
        break;
    }
    case 0x12:
        Notify(this, 0x19, 0, 0);
        break;
    case 0xE:
        m_saves.m_selected = a;
        if (a != -1) {
            int n = a;
            int i = 0;
            std::list<CSaveRecord>::iterator pv = m_saves.m_list.begin();
            CSaveRecord record2;
            while (pv != m_saves.m_list.end()) {
                if (i == n) {
                    record2 = *pv;
                    m_parent->Notify(this, 0x11, (intptr_t)&record2, 0);
                    return;
                }
                pv++;
                i++;
            }
        }
        m_parent->Notify(this, 0x11, -1, 0);
        break;
    case 0x1D:
        if (m_list->HasSel()) {
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate.
            g_desktop->m_message.SetText(E3_TEXT("\xc0\xcc GAME\xc0\xbb \xc1\xf6\xbf\xec\xbd\xc3\xb0\xda\xbd\xc0\xb4\xcf\xb1\xee?", "Are you really delete it ?"), this, 0x1A, 0, 0);
#else
            g_desktop->m_message.SetText(Translate("\xc0\xcc GAME\xc0\xbb \xc1\xf6\xbf\xec\xbd\xc3\xb0\xda\xbd\xc0\xb4\xcf\xb1\xee?"), this, 0x1A, 0, 0);
#endif
            g_desktop->m_message.Show(this, 1, 230, 150);
        } else {
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate.
            g_desktop->m_message.SetText(E3_TEXT("\xbc\xb1\xc5\xc3\xb5\xc8 GAME\xc0\xcc \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9", "Please select game slot."), this, 0x1B, 0, 0);
#else
            g_desktop->m_message.SetText(Translate("\xbc\xb1\xc5\xc3\xb5\xc8 GAME\xc0\xcc \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9"), this, 0x1B, 0, 0);
#endif
            g_desktop->m_message.Show(this, 0, 230, 150);
        }
        break;
    case 0x1C:
        if (m_list->HasSel()) {
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate.
            g_desktop->m_message.SetText(E3_TEXT("\xc0\xcc GAME\xc0\xbb \xc0\xd0\xb0\xda\xbd\xc0\xb4\xcf\xb1\xee?", "Load this game ?"), this, 0x19, 0, 0);
#else
            g_desktop->m_message.SetText(Translate("\xc0\xcc GAME\xc0\xbb \xc0\xd0\xb0\xda\xbd\xc0\xb4\xcf\xb1\xee?"), this, 0x19, 0, 0);
#endif
            g_desktop->m_message.Show(this, 1, 230, 150);
        } else {
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate.
            g_desktop->m_message.SetText(E3_TEXT("\xbc\xb1\xc5\xc3\xb5\xc8 GAME\xc0\xcc \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9", "Please select game slot."), this, 0x1B, 0, 0);
#else
            g_desktop->m_message.SetText(Translate("\xbc\xb1\xc5\xc3\xb5\xc8 GAME\xc0\xcc \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9"), this, 0x1B, 0, 0);
#endif
            g_desktop->m_message.Show(this, 0, 230, 150);
        }
        break;
    case 0x21:
        m_parent->Notify(this, 0x1F, 0, 0);
        g_desktop->Close();
        break;
    case 0x19:
        // BUG-SAVE-009: a failed load leaves the load screen open.
        if (m_saves.Load())
        {
            m_parent->Notify(this, 0x1F, 0, 0);
            g_desktop->Close();
            g_session.GoToSnapshot();
        }
        break;
    case 0x18:
        break;
    default:
        UISaveListPanel::Notify(sender, code, a, b);
        break;
    }
}

// ---------------------------------------------------------------------
// The mode screens of the shop and the system screen (state 7)


UIBuyMode::UIBuyMode()
{
    UIPanelDesc desc;
    m_shop = new UIBuyShopPanel;
    desc.m_left = g_uiLeft + 30;
    desc.m_top = g_uiTop + 30;
    desc.m_right = g_uiLeft + 270;
    desc.m_bottom = g_uiTop + 310;
    desc.m_framed = 1;
    desc.m_titled = 1;
#if defined(ARC_FAMILY_2001)
    // The 2001 family does not translate.
    desc.m_title = E3_TEXT("\xb1\xb8\xc0\xd4\xc7\xd2 \xbe\xc6\xc0\xcc\xc5\xdb\xc0\xbb \xb0\xed\xb8\xa3\xbc\xbc\xbf\xe4.", "Please select item.");
#else
    desc.m_title = Translate("\xb1\xb8\xc0\xd4\xc7\xd2 \xbe\xc6\xc0\xcc\xc5\xdb\xc0\xbb \xb0\xed\xb8\xa3\xbc\xbc\xbf\xe4.");
#endif
    desc.m_rows = 2;
    m_shop->Setup(desc, 0);
    m_shop->m_mode = this;
    AddChild(m_shop);
    m_basket = new UIBasketPanel;
    desc.m_left = g_uiLeft + 350;
    desc.m_top = g_uiTop + 180;
    desc.m_right = g_uiLeft + 590;
    desc.m_bottom = g_uiTop + 360;
    desc.m_framed = 1;
    desc.m_titled = 0;
    desc.m_rows = 1;
    desc.m_title = "";
    m_basket->Setup(desc, 0);
    AddChild(m_basket);
    m_money = new UIMoneyPanel;
    desc.m_left = g_uiLeft + 30;
    desc.m_top = g_uiTop + 340;
    desc.m_right = g_uiLeft + 270;
    desc.m_bottom = g_uiTop + 360;
    desc.m_framed = 0;
    desc.m_titled = 0;
    desc.m_rows = 0;
    desc.m_title = "";
    m_money->Setup(desc, 0);
    AddChild(m_money);
    m_info = new UIInfoPanel;
    desc.m_left = g_uiLeft + 350;
    desc.m_top = g_uiTop + 30;
    desc.m_right = g_uiLeft + 590;
    desc.m_bottom = g_uiTop + 150;
    desc.m_framed = 0;
    desc.m_titled = 0;
    desc.m_rows = 0;
    desc.m_title = "";
    m_info->Setup(desc, 0);
    AddChild(m_info);
    m_status = new UIStatusPanel;
    desc.m_left = g_uiLeft + 30;
    desc.m_top = g_uiTop + 390;
    desc.m_right = g_uiLeft + 590;
    desc.m_bottom = g_uiTop + 470;
    desc.m_framed = 0;
    desc.m_titled = 0;
    desc.m_rows = 0;
    desc.m_title = "";
    m_status->Setup(desc, 0);
    AddChild(m_status);
}

void UIBuyMode::Draw2d(CRC* rc)
{
    UIShopMode::Draw2d(rc);
}

void UIBuyMode::Draw3d(CRC* rc)
{
    UIShopMode::Draw3d(rc);
}

void UIBuyMode::OnHover()
{
    UIShopMode::OnHover();
}

void UIBuyMode::OnLeftDown()
{
    UIShopMode::OnLeftDown();
}

void UIBuyMode::OnLeftUp()
{
    UIShopMode::OnRightUp();
}

void UIBuyMode::OnRightDown()
{
    UIShopMode::OnRightDown();
}

void UIBuyMode::OnRightUp()
{
    UIShopMode::OnRightUp();
}

void UIBuyMode::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    UIShopMode::Notify(sender, code, a, b);
}


UIItemBoxMode::UIItemBoxMode()
{
    UIPanelDesc desc;
    m_storage = new UIInnItemPanel;
    desc.m_left = g_uiLeft + 30;
    desc.m_top = g_uiTop + 110;
    desc.m_right = g_uiLeft + 270;
    desc.m_bottom = g_uiTop + 310;
    desc.m_framed = 1;
    desc.m_titled = 0;
    desc.m_rows = 0;
    desc.m_title = "";
    m_storage->Setup(desc, 0);
    AddChild(m_storage);
    m_items = new UIPartyItemPanel;
    desc.m_left = g_uiLeft + 350;
    desc.m_top = g_uiTop + 110;
    desc.m_right = g_uiLeft + 590;
    desc.m_bottom = g_uiTop + 470;
    desc.m_framed = 1;
    desc.m_titled = 1;
    desc.m_rows = 1;
    desc.m_title = "";
    m_items->Setup(desc, 0);
    AddChild(m_items);
    m_info = new UIInfoPanel;
    desc.m_left = g_uiLeft + 30;
    desc.m_top = g_uiTop + 350;
    desc.m_right = g_uiLeft + 270;
    desc.m_bottom = g_uiTop + 470;
    desc.m_framed = 0;
    desc.m_titled = 0;
    desc.m_rows = 0;
    desc.m_title = "";
    m_info->Setup(desc, 0);
    AddChild(m_info);
}

void UIItemBoxMode::Draw2d(CRC* rc)
{
    UIShopMode::Draw2d(rc);
}

void UIItemBoxMode::Draw3d(CRC* rc)
{
    RECT r;
    UIShopMode::Draw3d(rc);
    r.top = rc->m_halfHeight - 230;
    r.bottom = rc->m_halfHeight - 102;
    r.left = rc->m_halfWidth - 220;
    r.right = rc->m_halfWidth + 36;
    rc->DrawTexture(&r, g_tgaTextures.Get("rogers-l.tga"), 1.0f, 0xFFFFFF, 1, 1);
    r.left = rc->m_halfWidth + 36;
    r.right = rc->m_halfWidth + 292;
    rc->DrawTexture(&r, g_tgaTextures.Get("rogers-r.tga"), 1.0f, 0xFFFFFF, 1, 1);
}

void UIItemBoxMode::OnHover()
{
    UIShopMode::OnHover();
}

void UIItemBoxMode::OnLeftDown()
{
    UIShopMode::OnLeftDown();
}

void UIItemBoxMode::OnLeftUp()
{
    UIShopMode::OnLeftUp();
}

void UIItemBoxMode::OnRightDown()
{
    UIShopMode::OnRightDown();
}

void UIItemBoxMode::OnRightUp()
{
    UIObject* child;
    std::list<UIObject*>::iterator iter = m_children.begin();
    while (iter != m_children.end()) {
        child = *iter;
        child->OnRightDown();
        iter++;
    }
}

void UIItemBoxMode::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    UIShopMode::Notify(sender, code, a, b);
}


UISaveMode::UISaveMode()
{
    UIPanelDesc desc;
    m_info = new UISaveInfoPanel;
    desc.m_left = g_uiLeft + 30;
    desc.m_top = g_uiTop + 110;
    desc.m_right = g_uiLeft + 230;
    desc.m_bottom = g_uiTop + 470;
    desc.m_framed = 1;
    desc.m_titled = 0;
    desc.m_rows = 8;
    desc.m_title = "";
    m_info->Setup(desc, 0);
    AddChild(m_info);
    m_list = new UISaveListPanel;
    desc.m_left = g_uiLeft + 310;
    desc.m_top = g_uiTop + 110;
    desc.m_right = g_uiLeft + 590;
    desc.m_bottom = g_uiTop + 470;
    desc.m_framed = 1;
    desc.m_titled = 1;
    desc.m_rows = 0;
    desc.m_title = "";
    m_list->Setup(desc, 0);
    AddChild(m_list);
}

void UISaveMode::Draw2d(CRC* rc)
{
    UIShopMode::Draw2d(rc);
}

void UISaveMode::Draw3d(CRC* rc)
{
    RECT r;
    UIShopMode::Draw3d(rc);
    r.top = rc->m_halfHeight - 230;
    r.bottom = rc->m_halfHeight - 102;
    r.left = rc->m_halfWidth - 220;
    r.right = rc->m_halfWidth + 36;
    rc->DrawTexture(&r, g_tgaTextures.Get("save-l.tga"), 1.0f, 0xFFFFFF, 1, 1);
    r.left = rc->m_halfWidth + 36;
    r.right = rc->m_halfWidth + 292;
    rc->DrawTexture(&r, g_tgaTextures.Get("save-r.tga"), 1.0f, 0xFFFFFF, 1, 1);
}

void UISaveMode::OnHover()
{
    UIShopMode::OnHover();
}

void UISaveMode::OnLeftDown()
{
    UIShopMode::OnLeftDown();
}

void UISaveMode::OnLeftUp()
{
    UIShopMode::OnLeftUp();
}

void UISaveMode::OnRightDown()
{
    UIShopMode::OnRightDown();
}

void UISaveMode::OnRightUp()
{
    UIShopMode::OnRightUp();
}

void UISaveMode::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    UIShopMode::Notify(sender, code, a, b);
}


UILoadMode::UILoadMode()
{
    UIPanelDesc desc;
    m_info = new UILoadInfoPanel;
    desc.m_left = g_uiLeft + 30;
    desc.m_top = g_uiTop + 110;
    desc.m_right = g_uiLeft + 230;
    desc.m_bottom = g_uiTop + 470;
    desc.m_framed = 1;
    desc.m_titled = 0;
    desc.m_rows = 8;
    desc.m_title = "";
    m_info->Setup(desc, 0);
    AddChild(m_info);
    m_list = new UILoadListPanel;
    desc.m_left = g_uiLeft + 310;
    desc.m_top = g_uiTop + 110;
    desc.m_right = g_uiLeft + 590;
    desc.m_bottom = g_uiTop + 470;
    desc.m_framed = 1;
    desc.m_titled = 1;
    desc.m_rows = 0;
    desc.m_title = "";
    m_list->Setup(desc, 0);
    AddChild(m_list);
}

void UILoadMode::Draw2d(CRC* rc)
{
    UIShopMode::Draw2d(rc);
}

void UILoadMode::Draw3d(CRC* rc)
{
    RECT r;
    UIShopMode::Draw3d(rc);
    r.top = rc->m_halfHeight - 230;
    r.bottom = rc->m_halfHeight - 102;
    r.left = rc->m_halfWidth - 220;
    r.right = rc->m_halfWidth + 36;
    rc->DrawTexture(&r, g_tgaTextures.Get("load-l.tga"), 1.0f, 0xFFFFFF, 1, 1);
    r.left = rc->m_halfWidth + 36;
    r.right = rc->m_halfWidth + 292;
    rc->DrawTexture(&r, g_tgaTextures.Get("load-r.tga"), 1.0f, 0xFFFFFF, 1, 1);
}

void UILoadMode::OnHover()
{
    UIShopMode::OnHover();
}

void UILoadMode::OnLeftDown()
{
    UIShopMode::OnLeftDown();
}

void UILoadMode::OnLeftUp()
{
    UIShopMode::OnLeftUp();
}

void UILoadMode::OnRightDown()
{
    UIShopMode::OnRightDown();
}

void UILoadMode::OnRightUp()
{
    UIShopMode::OnRightUp();
}

void UILoadMode::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    UIShopMode::Notify(sender, code, a, b);
}


UIPartyMode::UIPartyMode()
{
    UIPanelDesc desc;
    m_bench = new UIInnPartyPanel;
    desc.m_left = g_uiLeft + 30;
    desc.m_top = g_uiTop + 110;
    desc.m_right = g_uiLeft + 590;
    desc.m_bottom = g_uiTop + 350;
    desc.m_framed = 0;
    desc.m_titled = 0;
    desc.m_rows = 0;
    desc.m_title = "";
    m_bench->Setup(desc, 0);
    AddChild(m_bench);
    m_party = new UICurPartyPanel;
    desc.m_left = g_uiLeft + 30;
    desc.m_top = g_uiTop + 390;
    desc.m_right = g_uiLeft + 590;
    desc.m_bottom = g_uiTop + 470;
    desc.m_framed = 0;
    desc.m_titled = 0;
    desc.m_rows = 0;
    desc.m_title = "";
    m_party->Setup(desc, 0);
    AddChild(m_party);
}

void UIPartyMode::Draw2d(CRC* rc)
{
    UIShopMode::Draw2d(rc);
}

void UIPartyMode::Draw3d(CRC* rc)
{
    RECT r;
    UIShopMode::Draw3d(rc);
    r.top = rc->m_halfHeight - 230;
    r.bottom = rc->m_halfHeight - 102;
    r.left = rc->m_halfWidth - 220;
    r.right = rc->m_halfWidth + 36;
    rc->DrawTexture(&r, g_tgaTextures.Get("party-l.tga"), 1.0f, 0xFFFFFF, 1, 1);
    r.left = rc->m_halfWidth + 36;
    r.right = rc->m_halfWidth + 292;
    rc->DrawTexture(&r, g_tgaTextures.Get("party-r.tga"), 1.0f, 0xFFFFFF, 1, 1);
}

void UIPartyMode::OnHover()
{
    UIShopMode::OnHover();
}

void UIPartyMode::OnLeftDown()
{
    UIShopMode::OnLeftDown();
}

void UIPartyMode::OnLeftUp()
{
    UIShopMode::OnLeftUp();
}

void UIPartyMode::OnRightDown()
{
    UIShopMode::OnRightDown();
}

void UIPartyMode::OnRightUp()
{
    UIShopMode::OnRightUp();
}

void UIPartyMode::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    UIShopMode::Notify(sender, code, a, b);
}

UIShopMode::UIShopMode()
{
}

void UIShopMode::Draw2d(CRC* rc)
{
    UIObject* child;
    std::list<UIObject*>::iterator iter = m_children.begin();
    while (iter != m_children.end()) {
        child = *iter;
        child->Draw2d(rc);
        iter++;
    }
}

void UIShopMode::Draw3d(CRC* rc)
{
    UIObject* child;
    std::list<UIObject*>::iterator iter = m_children.begin();
    while (iter != m_children.end()) {
        child = *iter;
        child->Draw3d(rc);
        iter++;
    }
}

void UIShopMode::OnHover()
{
    UIObject* child;
    std::list<UIObject*>::iterator iter = m_children.begin();
    while (iter != m_children.end()) {
        child = *iter;
        child->OnHover();
        iter++;
    }
}

void UIShopMode::OnLeftDown()
{
    UIObject* child;
    std::list<UIObject*>::iterator iter = m_children.begin();
    while (iter != m_children.end()) {
        child = *iter;
        child->OnLeftDown();
        iter++;
    }
}

void UIShopMode::OnLeftUp()
{
    UIObject* child;
    std::list<UIObject*>::iterator iter = m_children.begin();
    while (iter != m_children.end()) {
        child = *iter;
        child->OnLeftUp();
        iter++;
    }
}

void UIShopMode::OnRightDown()
{
    UIObject* child;
    std::list<UIObject*>::iterator iter = m_children.begin();
    while (iter != m_children.end()) {
        child = *iter;
        child->OnRightDown();
        iter++;
    }
}

void UIShopMode::OnRightUp()
{
    UIObject* child;
    std::list<UIObject*>::iterator iter = m_children.begin();
    while (iter != m_children.end()) {
        child = *iter;
        child->OnRightUp();
        iter++;
    }
}

void UIShopMode::OnWheel()
{
    UIObject* child;
    std::list<UIObject*>::iterator iter = m_children.begin();
    while (iter != m_children.end()) {
        child = *iter;
        child->OnWheel();
        iter++;
    }
}

void UIShopMode::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    UIObject* child;
    std::list<UIObject*>::iterator iter = m_children.begin();
    while (iter != m_children.end()) {
        child = *iter;
        child->Notify(sender, code, a, b);
        iter++;
    }
}
