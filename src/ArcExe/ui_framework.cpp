// ui_framework.cpp - the menu widget framework: the UIObject tree, the
// UIDesktop that owns the menu and shop screens and routes the mouse
// into them, and the generic widgets (tab strip, icons, scroll bar,
// group box and radio buttons, spin box, list boxes, text box, bitmap,
// title, popup menu, message box, close button and panels).

#include "UI.h"
#include "UIWidgets.h"
#include "UIPanes.h"
#include "UiHud.h"
#include "Input.h"
#include "RC.h"
#include "ResMgr.h"
#include "ActRes.h"
#include "Sprite.h"
#include "Math3d.h"
#include "Session.h"
#include "ArcturusFrame.h"
#include <math.h>
#include <stdio.h>
#include <algorithm>

// The shared state of the menu screens (UI.h), in address order.
int          g_msgHover = 0;            // 00E45E20
UIDesktop*   g_desktop = 0;             // 00E45E24
int          g_uiTop = 0;               // 00E45E28
int          g_uiLeft = 0;              // 00E45E2C
CCharRecord* g_curChar = 0;             // 00E45E30
int          g_tacticsTick = 0;         // 00E45E34
int          g_tacticsBlink = 0;        // 00E45E38
int          g_msgTick = 0;             // 00E45E3C

// ---------------------------------------------------------------------
// UIObject
// ---------------------------------------------------------------------

UIObject::UIObject()
{
    m_parent = NULL;
}

UIObject::~UIObject()
{
    DeleteAll();
}

void UIObject::AddChild(UIObject* child)
{
    m_children.push_back(child);
    child->m_parent = this;
}

// The child must be in the list: the result of find is not checked.
void UIObject::RemoveChild(UIObject* child)
{
    std::list<UIObject*>::iterator it = std::find(m_children.begin(), m_children.end(), child);
    (*it)->DeleteAll();
    delete *it;
    *it = NULL;
    m_children.erase(it);
}

void UIObject::DeleteAll()
{
    std::list<UIObject*>::iterator it = m_children.begin();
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

void UIObject::SetCapture()
{
    g_desktop->m_capture = this;
    g_desktop->m_capStack.push(this);
}

void UIObject::ReleaseCapture()
{
    if (g_desktop->m_capStack.size()) {
        g_desktop->m_capStack.pop();
        if (g_desktop->m_capStack.size())
            g_desktop->m_capture = g_desktop->m_capStack.top();
        else
            g_desktop->m_capture = NULL;
    } else {
        g_desktop->m_capture = NULL;
    }
}

void UIObject::OnWheel()
{
    UIObject* child;
    std::list<UIObject*>::iterator iter = m_children.begin();
    while (iter != m_children.end()) {
        child = *iter;
        child->OnWheel();
        iter++;
    }
}

// ---------------------------------------------------------------------
// UIDesktop
// ---------------------------------------------------------------------

// g_desktop is set twice, before and after the members.
UIDesktop::UIDesktop()
{
    g_desktop = this;
    m_open = 1;
    m_mode = -1;
    m_capture = NULL;
    g_desktop = this;
}

void UIDesktop::Close()
{
    m_open = 0;
}

void UIDesktop::Draw2d(CRC* rc)
{
    UIObject* child;
    std::list<UIObject*>::iterator iter = m_children.begin();
    while (iter != m_children.end()) {
        child = *iter;
        child->Draw2d(rc);
        iter++;
    }
}

void UIDesktop::Draw3d(CRC* rc)
{
    UIObject* child;
    std::list<UIObject*>::iterator iter = m_children.begin();
    while (iter != m_children.end()) {
        child = *iter;
        child->Draw3d(rc);
        iter++;
    }
}

void UIDesktop::OnHover()
{
    if (m_capture) {
        m_capture->OnHover();
    } else {
        UIObject* child;
        std::list<UIObject*>::iterator iter = m_children.begin();
        while (iter != m_children.end()) {
            child = *iter;
            child->OnHover();
            iter++;
        }
    }
}

void UIDesktop::OnLeftDown()
{
    if (m_capture) {
        m_capture->OnLeftDown();
    } else {
        UIObject* child;
        std::list<UIObject*>::iterator iter = m_children.begin();
        while (iter != m_children.end()) {
            child = *iter;
            child->OnLeftDown();
            iter++;
        }
    }
}

void UIDesktop::OnLeftUp()
{
    if (m_capture) {
        m_capture->OnLeftUp();
    } else {
        UIObject* child;
        std::list<UIObject*>::iterator iter = m_children.begin();
        while (iter != m_children.end()) {
            child = *iter;
            child->OnLeftUp();
            iter++;
        }
    }
}

void UIDesktop::OnRightDown()
{
    if (m_capture) {
        m_capture->OnRightDown();
    } else {
        UIObject* child;
        std::list<UIObject*>::iterator iter = m_children.begin();
        while (iter != m_children.end()) {
            child = *iter;
            child->OnRightDown();
            iter++;
        }
    }
}

void UIDesktop::OnRightUp()
{
    if (m_capture) {
        m_capture->OnRightUp();
    } else {
        UIObject* child;
        std::list<UIObject*>::iterator iter = m_children.begin();
        while (iter != m_children.end()) {
            child = *iter;
            child->OnRightUp();
            iter++;
        }
    }
}

void UIDesktop::OnWheel()
{
    if (m_capture) {
        m_capture->OnWheel();
    } else {
        UIObject* child;
        std::list<UIObject*>::iterator iter = m_children.begin();
        while (iter != m_children.end()) {
            child = *iter;
            child->OnWheel();
            iter++;
        }
    }
}

void UIDesktop::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    switch (code) {
    case 0: m_mode = 0; break;
    case 1: m_mode = 1; break;
    case 2: m_mode = 2; break;
    }
    UIObject* child;
    std::list<UIObject*>::iterator iter = m_children.begin();
    while (iter != m_children.end()) {
        child = *iter;
        child->Notify(sender, code, a, b);
        iter++;
    }
}

// ---------------------------------------------------------------------
// UITab: the tab strip of the menu. The tab icons sit in one row at the
// top of the menu window, 0x4C pixels apart; the page does the rest.
// ---------------------------------------------------------------------

UITab::UITab()
{
    m_curTab = NULL;
    m_hoverTab = NULL;
}

UITab::~UITab()
{
}

void UITab::Draw2d(CRC* rc)
{
    switch (m_sel) {
    case 0:
    case 5:
        DrawBitmap(rc, g_uiLeft + 0x9a, g_uiTop + 4, "UserInterface\\tab1-5.bmp", 1, 0xffffff);
        break;
    case 1:
        DrawBitmap(rc, g_uiLeft + 0x9a, g_uiTop + 4, "UserInterface\\tab2-5.bmp", 1, 0xffffff);
        break;
    case 2:
        DrawBitmap(rc, g_uiLeft + 0x9a, g_uiTop + 4, "UserInterface\\tab3-5.bmp", 1, 0xffffff);
        break;
    case 3:
        DrawBitmap(rc, g_uiLeft + 0x9a, g_uiTop + 4, "UserInterface\\tab4-5.bmp", 1, 0xffffff);
        break;
    case 4:
        DrawBitmap(rc, g_uiLeft + 0x9a, g_uiTop + 4, "UserInterface\\tab5-5.bmp", 1, 0xffffff);
        break;
    }
    m_page->Draw2d(rc);
}

void UITab::Draw3d(CRC* rc)
{
    m_page->Draw3d(rc);
}

// A click on a tab icon picks that tab and shows its page.
void UITab::OnLeftDown()
{
    int i;
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();
    if (y > g_uiTop + 0xc && y < g_uiTop + 0x23) {
        for (i = 0; i < m_tabs.size(); i++) {
            if (x > i * 0x4c + g_uiLeft + 0x95 && x < i * 0x4c + g_uiLeft + 0xd8) {
                if (m_curTab)
                    m_curTab->Deselect();
                m_curTab = m_tabs[i];
                m_curTab->Select();
                m_curTab->Pulse(1);
                Select(i);
                m_page->Refresh();
            }
        }
    }
    m_page->OnLeftDown();
}

void UITab::OnRightDown()
{
    m_page->OnRightDown();
}

// The tab icon under the mouse pulses once when the mouse reaches it.
// Tab 5 (no tab picked) does not track the mouse.
void UITab::OnHover()
{
    int i;
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();
    if (m_sel != 5 && y > g_uiTop + 0xc && y < g_uiTop + 0x23) {
        for (i = 0; i < m_tabs.size(); i++) {
            if (x > i * 0x4c + g_uiLeft + 0x95 && x < i * 0x4c + g_uiLeft + 0xd8) {
                if (m_tabs[i] != m_hoverTab) {
                    m_hoverTab = m_tabs[i];
                    m_hoverTab->Pulse(0);
                }
            }
        }
    }
    m_page->OnHover();
}

void UITab::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
}

// ---------------------------------------------------------------------
// The icons: a sprite action with a caption, clicked within 20 pixels
// left and right of (x, y), 30 above and 10 below.
// ---------------------------------------------------------------------

UIIcon::UIIcon()
{
    m_frame = 0x12;
    m_selected = 0;
    m_kind = 0;
    m_scale = 1.0f;
    m_w = 0x14;
    m_h = 0;
}

void UIIcon::Setup(int x, int y, const char* act, const char* spr,
                   int action, int frame, const char* label, int id)
{
    m_id = id;
    m_x = x;
    m_y = y;
    m_spr = (CSprRes*)GetResMgr()->Get(spr);
    m_act = (CActRes*)GetResMgr()->Get(act);
    m_action = action;
    m_checked = frame;
    m_label = label;
}

void UIIcon::RefreshFiles(const char* act, const char* spr)
{
    CResMgr* mgr = GetResMgr();
    if (mgr->FindName(m_act) != act || mgr->FindName(m_spr) != spr)
    {
        m_act = (CActRes*)mgr->Get(act);
        m_spr = (CSprRes*)mgr->Get(spr);
    }
}

void UIIcon::OnLeftDown()
{
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();
    if (x > m_x - 0x14 && x < m_x + 0x14 && y > m_y - 0x1e && y < m_y + 10) {
        Select();
        Pulse(1);
        m_parent->Notify(this, 0x17, m_id, 0);
    } else {
        Deselect();
    }
}

void UIIcon::Draw3d(CRC* rc)
{
    rc->DrawAct(m_x, m_y, m_act, m_spr, m_action, m_checked, m_scale, 0, -1, 1);
    if (m_selected)
        DrawFontTextRight(rc, m_x + m_w, m_y + m_h, m_label.c_str(), 1);
    else
        DrawFontTextRight(rc, m_x + m_w, m_y + m_h, m_label.c_str(), 0);
}

// The zoom: 18 frames of a sine pulse, 10 degrees a frame. A pick swells
// to 1.5 times the size, a hover to 1.2 times.
void UIZoomIcon::Draw3d(CRC* rc)
{
    if (m_frame > 0x11) {
        m_scale = 1.0f;
        m_kind = 0;
    } else if (m_kind == 1) {
        m_scale = sin(DegToRad(m_frame * 10 % 360)) * 0.5 + 1.0;
    } else {
        m_scale = sin(DegToRad(m_frame * 10 % 360)) * 0.2f + 1.0;
    }
    m_frame++;
    UIIcon::Draw3d(rc);
}

void UICheckIcon::Draw3d(CRC* rc)
{
    UIZoomIcon::Draw3d(rc);
    if (m_selected)
        rc->DrawSpr(m_x - 0x23, m_y - 0x14,
                    (CSprRes*)GetResMgr()->Get("system\\ok_shop.spr"), 0, -1);
}

UIAniIcon::UIAniIcon()
{
    m_frame = 0x15;
    m_selected = 0;
    m_kind = 0;
}

void UIAniIcon::Draw3d(CRC* rc)
{
    int frame;
    if (m_selected) {
        m_action = 9;
        m_frame = m_frame > 0x14 ? 0 : m_frame + 1;
    } else {
        m_frame = 0;
        m_action = 1;
    }
    frame = m_frame / 3;
    rc->DrawAct(m_x, m_y, m_act, m_spr, m_action, frame, 1.0f, 0, -1, 1);
}

// ---------------------------------------------------------------------
// UIScrollBar: two arrows, a track of 20-pixel pieces and a thumb, all
// actions of system\widget.act. It reports code 2 (a = new position) to
// its parent.
// ---------------------------------------------------------------------

UIScrollBar::UIScrollBar()
{
    m_x = 0;
    m_y = 0;
    m_len = 0;
    m_step = 0;
    m_pos = 0;
    m_thumb = 0;
    m_down = 0;
    m_up = 0;
    m_on = 0;
}

// The arrows sit 10 pixels inside the bar's start.
void UIScrollBar::Setup(int x, int y, int length, int horiz, int always)
{
    m_horiz = horiz;
    if (m_horiz == 0) {
        m_x = x + 10;
        m_y = y;
    } else {
        m_x = x;
        m_y = y + 10;
    }
    m_len = length;
    m_step = 0x14;
    m_pos = 0;
    m_on = 1;
    m_always = always;
}

void UIScrollBar::MoveTo(int x, int y)
{
    if (m_horiz == 0) {
        m_x = x + 10;
        m_y = y;
    } else {
        m_x = x;
        m_y = y + 10;
    }
}

void UIScrollBar::SetRange(int max)
{
    m_max = max - m_len / m_step - 1;
    if (m_max < 0)
        m_max = 0;
}

void UIScrollBar::Draw3d(CRC* rc)
{
    int i;
    int j;
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();
    if (!m_always && !m_max)
        return;
    m_thumb = g_desktop->m_capture == this ? 2 : m_thumb;
    if (m_horiz == 0) {
        for (i = 0; i < m_len; i += 0x14)
            rc->DrawAct(m_x, m_y + i, (CActRes*)GetResMgr()->Get("system\\widget.act"),
                    (CSprRes*)GetResMgr()->Get("system\\widget.spr"), 1, 0, 1.0f, 0, -1, 1);
        rc->DrawAct(m_x, m_y, (CActRes*)GetResMgr()->Get("system\\widget.act"),
                    (CSprRes*)GetResMgr()->Get("system\\widget.spr"), 2, m_up, 1.0f, 0, -1, 1);
        rc->DrawAct(m_x, m_y + m_len, (CActRes*)GetResMgr()->Get("system\\widget.act"),
                    (CSprRes*)GetResMgr()->Get("system\\widget.spr"), 0, m_down, 1.0f, 0, -1, 1);
        rc->DrawAct(m_x, m_y + ThumbPos(), (CActRes*)GetResMgr()->Get("system\\widget.act"),
                    (CSprRes*)GetResMgr()->Get("system\\widget.spr"), 3, m_thumb, 1.0f, 0, -1, 1);
    } else {
        for (j = 0; j < ThumbPos(); j += 0x14)
            rc->DrawAct(m_x + j, m_y, (CActRes*)GetResMgr()->Get("system\\widget.act"),
                    (CSprRes*)GetResMgr()->Get("system\\widget.spr"), 6, 1, 1.0f, 0, -1, 1);
        for (; j < m_len; j += 0x14)
            rc->DrawAct(m_x + j, m_y, (CActRes*)GetResMgr()->Get("system\\widget.act"),
                    (CSprRes*)GetResMgr()->Get("system\\widget.spr"), 6, 0, 1.0f, 0, -1, 1);
        rc->DrawAct(m_x, m_y, (CActRes*)GetResMgr()->Get("system\\widget.act"),
                    (CSprRes*)GetResMgr()->Get("system\\widget.spr"), 5, m_up, 1.0f, 0, -1, 1);
        rc->DrawAct(m_x + m_len, m_y, (CActRes*)GetResMgr()->Get("system\\widget.act"),
                    (CSprRes*)GetResMgr()->Get("system\\widget.spr"), 7, m_down, 1.0f, 0, -1, 1);
        rc->DrawAct(m_x + ThumbPos(), m_y, (CActRes*)GetResMgr()->Get("system\\widget.act"),
                    (CSprRes*)GetResMgr()->Get("system\\widget.spr"), 8, m_thumb, 1.0f, 0, -1, 1);
    }
}

int UIScrollBar::ThumbPos()
{
    float f = (float)m_pos / m_max;
    return (m_len - 0x14) * f;
}

int UIScrollBar::PosFromX(int px)
{
    float f = (float)px / (m_len - 0x14);
    return m_max * f;
}

int UIScrollBar::PosFromY(int py)
{
    float f = (float)py / (m_len - 0x14);
    return m_max * f;
}

// The wheel moves three lines.
void UIScrollBar::OnWheel()
{
    int wheel = g_mouse.GetWheel();
    if (wheel < 0)
        m_pos += 3;
    else if (wheel > 0)
        m_pos -= 3;
    if (m_pos < 0)
        m_pos = 0;
    if (m_pos >= m_max)
        m_pos = m_max;
    m_parent->Notify(this, 2, m_pos, 0);
}

// An arrow moves one line, the track one page step (a twentieth of the
// range on a vertical bar, at least 1), the thumb is dragged. On a
// horizontal bar the arrows move a hundredth of the range instead.
void UIScrollBar::OnLeftDown()
{
    int step;
    if (m_max == 0)
        return;
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();
    if (m_max < 100)
        step = 1;
    else
        step = (int)(m_max / 20.0f) > 1 ? (int)(m_max / 20.0f) : 1;
    if (m_horiz == 0) {
        if (x > m_x - 10 && x < m_x + 10 && y > m_y - 0x14 && y < m_y + m_len + 0x14) {
            if (y < m_y)
                m_pos -= 1;
            else if (y < m_y + ThumbPos())
                m_pos -= step;
            else if (y < m_y + ThumbPos() + 0x14)
                SetCapture();
            else if (y < m_y + m_len)
                m_pos += step;
            else if (y > m_y + m_len)
                m_pos += 1;
        }
    } else {
        if (y > m_y - 10 && y < m_y + 10 && x > m_x - 0x14 && x < m_x + m_len + 0x14) {
            if (x > m_x + ThumbPos() && x < m_x + ThumbPos() + 0x14)
                SetCapture();
            else if (x < m_x)
                m_pos -= (int)(m_max / 100.0f) > 1 ? (int)(m_max / 100.0f) : 1;
            else if (x > m_x + m_len)
                m_pos += (int)(m_max / 100.0f) > 1 ? (int)(m_max / 100.0f) : 1;
            else if (x < m_x + ThumbPos())
                m_pos -= step;
            else if (x > m_x + ThumbPos() + 0x14)
                m_pos += step;
        }
    }
    if (m_pos < 0)
        m_pos = 0;
    if (m_pos >= m_max)
        m_pos = m_max;
    m_parent->Notify(this, 2, m_pos, 0);
}

void UIScrollBar::OnLeftUp()
{
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();
    ReleaseCapture();
}

// Hover frames of the arrows and the thumb, and the drag while the bar
// holds the mouse. Bug: the vertical thumb test compares y with
// the bar's x.
void UIScrollBar::OnHover()
{
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();
    m_thumb = 0;
    m_down = 0;
    m_up = 0;
    if (m_horiz == 0) {
        if (x > m_x - 10 && x < m_x + 10 && y > m_y - 0x14 && y < m_y)
            m_up = 1;
        if (x > m_x - 10 && x < m_x + 10 && y > m_y + m_len && y < m_y + m_len + 0x14)
            m_down = 1;
        // BUG-UI-008: the vertical scroll bar thumb hover tests y against the bar's x.
        if (x > m_x - 10 && x < m_x + 10 && y > m_y + ThumbPos() && y < m_y + ThumbPos() + 0x14)
            m_thumb = 1;
        if (g_desktop->m_capture == this) {
            m_down = 2;
            m_up = 2;
            m_pos = PosFromY(y - m_y);
            if (m_pos < 0)
                m_pos = 0;
            if (m_pos > m_max)
                m_pos = m_max;
            m_parent->Notify(this, 2, m_pos, 0);
        }
    } else {
        if (y > m_y - 10 && y < m_y + 10 && x > m_x - 0x14 && x < m_x)
            m_up = 1;
        if (y > m_y - 10 && y < m_y + 10 && x > m_x + m_len && x < m_x + m_len + 0x14)
            m_down = 1;
        if (y > m_y - 10 && y < m_y + 10 && x > m_x + ThumbPos() && x < m_x + ThumbPos() + 0x14)
            m_thumb = 1;
        if (g_desktop->m_capture == this) {
            m_down = 2;
            m_up = 2;
            m_pos = PosFromX(x - m_x);
            if (m_pos < 0)
                m_pos = 0;
            if (m_pos > m_max)
                m_pos = m_max;
            m_parent->Notify(this, 2, m_pos, 0);
        }
    }
}

// ---------------------------------------------------------------------
// UIGroupBox: a row of radio buttons. A child reporting code 3 (clicked)
// becomes the selection; every child gets code 4 (clear) first and the
// clicked one sets itself again. The parent then gets code 15.
// ---------------------------------------------------------------------

void UIGroupBox::Setup(int x, int y, int w, int h)
{
    m_x = x;
    m_y = y;
    m_h = h;
    m_w = w;
}

// Code 14 tells the child at index id that it is the selection.
void UIGroupBox::MoveChildrenTo(int x, int y)
{
    int dx = x - m_x;
    int dy = y - m_y;
    m_x = x;
    m_y = y;
    std::list<UIObject*>::iterator iter = m_children.begin();
    while (iter != m_children.end()) {
        UIRadioBtn* radio = static_cast<UIRadioBtn*>(*iter);
        radio->m_x += dx;
        radio->m_y += dy;
        iter++;
    }
}

void UIGroupBox::Select(int id)
{
    UIObject* child;
    m_sel = id;
    int idx = 0;
    std::list<UIObject*>::iterator iter = m_children.begin();
    while (iter != m_children.end()) {
        child = *iter;
        if (idx == id)
            child->Notify(this, 0xe, 0, 0);
        iter++;
        idx++;
    }
}

void UIGroupBox::OnHover()
{
    UIObject* child;
    std::list<UIObject*>::iterator iter = m_children.begin();
    while (iter != m_children.end()) {
        child = *iter;
        child->OnHover();
        iter++;
    }
}

void UIGroupBox::OnLeftDown()
{
    UIObject* child;
    std::list<UIObject*>::iterator iter = m_children.begin();
    while (iter != m_children.end()) {
        child = *iter;
        child->OnLeftDown();
        iter++;
    }
}

void UIGroupBox::OnLeftUp()
{
    UIObject* child;
    std::list<UIObject*>::iterator iter = m_children.begin();
    while (iter != m_children.end()) {
        child = *iter;
        child->OnLeftUp();
        iter++;
    }
}

void UIGroupBox::Draw3d(CRC* rc)
{
    UIObject* child;
    std::list<UIObject*>::iterator iter = m_children.begin();
    while (iter != m_children.end()) {
        child = *iter;
        child->Draw3d(rc);
        iter++;
    }
}

void UIGroupBox::Draw2d(CRC* rc)
{
    UIObject* child;
    std::list<UIObject*>::iterator iter = m_children.begin();
    while (iter != m_children.end()) {
        child = *iter;
        child->Draw2d(rc);
        iter++;
    }
}

void UIGroupBox::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    switch (code) {
    case 3: {
        UIObject* child;
        int idx = 0;
        std::list<UIObject*>::iterator iter = m_children.begin();
        while (iter != m_children.end()) {
            child = *iter;
            child->Notify(this, 4, 0, 0);
            if (sender == child)
                m_sel = idx;
            iter++;
            idx++;
        }
        m_parent->Notify(this, 0xf, 0, 0);
        break;
    }
    default:
        m_parent->Notify(sender, code, a, b);
    }
}

// ---------------------------------------------------------------------
// UISpin: a number between 1 and m_max with an arrow on each side. The
// value wraps; every change reports code 15 to the parent.
// ---------------------------------------------------------------------

void UISpin::Setup(int x, int y, int width, int max)
{
    m_x = x;
    m_y = y + 8;
    m_max = max;
    m_value = 1;
    m_w = width;
}

void UISpin::MoveTo(int x, int y)
{
    m_x = x;
    m_y = y + 8;
}

void UISpin::OnHover()
{
}

void UISpin::OnLeftDown()
{
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();
    if (x > m_x - 10 && x < m_x + 10 && y > m_y - 10 && y < m_y + 10) {
        m_value = m_value < 2 ? m_max : m_value - 1;
        m_parent->Notify(this, 0xf, 0, 0);
        // BUG-UI-009: the spin box's right arrow only answers on its upper half.
    } else if (x > m_x + m_w - 10 && x < m_x + m_w + 10 && y > m_y - 10 && y < m_y + 10) {
        m_value = m_value > m_max - 1 ? 1 : m_value + 1;
        m_parent->Notify(this, 0xf, 0, 0);
    }
}

void UISpin::OnLeftUp()
{
}

// The arrows use action 10 while the mouse is over them, 9 otherwise.
void UISpin::Draw3d(CRC* rc)
{
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();
    int less = 9;
    int more = 9;
    if (x > m_x - 10 && x < m_x + 10 && y > m_y - 10 && y < m_y + 10)
        less = 10;
    // BUG-UI-009: the spin box's right arrow only answers on its upper half.
    else if (x > m_x + m_w - 10 && x < m_x + m_w + 10 && y > m_y - 10 && y < m_y + 10)
        more = 10;
    rc->DrawAct(m_x, m_y, (CActRes*)GetResMgr()->Get("system\\widget.act"),
                (CSprRes*)GetResMgr()->Get("system\\widget.spr"), less, 0, 1.0f, 0, -1, 1);
    rc->DrawAct(m_x + m_w / 2, m_y, (CActRes*)GetResMgr()->Get("system\\widget.act"),
                (CSprRes*)GetResMgr()->Get("system\\widget.spr"), 9, 1, 1.0f, 0, -1, 1);
    rc->DrawAct(m_x + m_w, m_y, (CActRes*)GetResMgr()->Get("system\\widget.act"),
                (CSprRes*)GetResMgr()->Get("system\\widget.spr"), more, 2, 1.0f, 0, -1, 1);
}

// The maximum right of the middle, the value right-aligned left of it.
void UISpin::Draw2d(CRC* rc)
{
    char buf[20];
    sprintf(buf, "%d", m_max);
    rc->DrawStringRight(m_x + m_w / 2 + 0x1e, m_y - 8, buf, 0, 0xff, 0xff, 0xff);
    sprintf(buf, "%d", m_value);
    rc->DrawStringRight(m_x + m_w / 2 - 10, m_y - 8, buf, 0, 0xff, 0xff, 0xff);
}

void UISpin::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    switch (code) {
    default:
        m_parent->Notify(sender, code, a, b);
    }
}

// ---------------------------------------------------------------------
// UIRadioBtn: a click sends code 14 with the mouse position to itself;
// the group box sends code 14 (0, 0) to check a button from code. A hit
// reports code 3 (a = id, b = checked value) to the group box, which
// clears every button with code 4 before this one turns itself on.
// ---------------------------------------------------------------------

void UIRadioBtn::OnLeftDown()
{
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();
    if (x > m_x && x < m_x + 0x3c && y < m_y + 0x14 && y > m_y)
        Notify(this, 0xe, m_x, m_y);
}

void UIRadioBtn::Draw2d(CRC* rc)
{
    rc->DrawString(m_x + 0x14, m_y, m_caption.c_str(), 0, 0x95, 0x6d, 0x36);
}

void UIRadioBtn::Draw3d(CRC* rc)
{
    rc->DrawAct(m_x, m_y, (CActRes*)GetResMgr()->Get("system\\Widget.act"),
                (CSprRes*)GetResMgr()->Get("system\\Widget.spr"), 4, m_on, 1.0f, 0, -1, 1);
}

void UIRadioBtn::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    switch (code) {
    case 4:
        m_on = 0;
        break;
    case 0xe:
        if (a >= m_x && a <= m_x + 0x3c && b <= m_y + 0x14 && b >= m_y || a == b && b == 0) {
            m_parent->Notify(this, 3, m_id, m_value);
            m_on = 1;
        }
        break;
    }
}

// ---------------------------------------------------------------------
// UIListBox: rows of text in one or more columns. A cell is
// row * m_cols + col; m_first is the first visible cell.

UIListBox::UIListBox()
{
    m_bar = 0;
}

UIListBox::UIListBox(RECT rc)
{
    m_bar = 0;
    Setup(rc, 1, 0, 0, 0);
}

UIListBox::~UIListBox()
{
    m_text.erase(m_text.begin(), m_text.end());
    m_nums.erase(m_nums.begin(), m_nums.end());
    m_icons.erase(m_icons.begin(), m_icons.end());
    m_flags.erase(m_flags.begin(), m_flags.end());
    m_count = 0;
}

void UIListBox::Setup(RECT rc, int cols, int xoff, int showNum, int icon)
{
    m_left = rc.left;
    m_right = rc.right;
    m_top = rc.top;
    m_bottom = rc.bottom;
    m_my = 7;
    m_mx = 7;
    m_cols0 = cols;
    m_rowH = 20;
    m_xoff = xoff;
    m_icon = icon;
    m_showNum = showNum;
    m_il = m_left + m_mx;
    m_ir = m_right - m_mx;
    m_it = m_top + m_my;
    m_ib = m_bottom - m_my;
    m_vis = InnerH() / m_rowH * m_cols0;
    m_first = 0;
    m_count = 0;
    m_cols = cols;
    m_sel = -1;
    Clear();
    DeleteAll();
    m_bar = new UIScrollBar;
    m_bar->Setup(m_right, m_it + 10, InnerH() - 20, 0, 0);
    AddChild(m_bar);
    m_bar->SetRange(m_count / m_cols + (m_count % m_cols != 0));
}

void UIListBox::Add(std::string text, std::string icon, int num, int flag)
{
#if defined(ARC_FAMILY_2001)
    // The 2001 family does not translate and does not
    // copy through c_str(); the first push_back gets the
    // address of the `text` parameter itself.
    m_text.push_back(text);
#else
    m_text.push_back(std::string(Translate(text.c_str())));
#endif
    m_icons.push_back(icon);
    m_nums.push_back(num);
    m_flags.push_back(flag);
    m_count++;
    m_bar->SetRange(m_count / m_cols + (m_count % m_cols != 0));
}

void UIListBox::Remove(int row)
{
    std::vector<std::string>::iterator it1 = m_text.begin();
    std::vector<std::string>::iterator it2 = m_icons.begin();
    std::vector<int>::iterator it3 = m_nums.begin();
    std::vector<int>::iterator it4 = m_flags.begin();
    int i = 0;
    while (i < row) {
        it1++;
        it2++;
        it3++;
        it4++;
        i++;
    }
    m_text.erase(it1);
    m_icons.erase(it2);
    m_nums.erase(it3);
    m_flags.erase(it4);
    m_sel = -1;
    m_count--;
    Notify(this, 0xd, 0, 0);
}

void UIListBox::Clear()
{
    m_text.erase(m_text.begin(), m_text.end());
    m_icons.erase(m_icons.begin(), m_icons.end());
    m_nums.erase(m_nums.begin(), m_nums.end());
    m_flags.erase(m_flags.begin(), m_flags.end());
    m_first = 0;
    m_count = 0;
    m_hover = -1;
    m_sel = -1;
    if (m_bar)
        m_bar->ResetPos();
}

int UIListBox::HitTest()
{
    int mx = g_mouse.GetX();
    int my = g_mouse.GetY();
    int col = 0;
    if (mx < m_il || mx > m_ir || my < m_it || my > m_ib)
        return m_sel;
    for (int c = 0; c < m_cols; c++) {
        if (mx > m_il + InnerW() / m_cols * c)
            col++;
    }
    int cell = m_first + (my - m_it) / m_rowH * m_cols + col - 1;
    if (cell < m_count)
        return cell;
    return -1;
}

void UIListBox::OnWheel()
{
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();
    int wheel = g_mouse.GetWheel();
    if (x < m_il || x > m_ir || y < m_it || y > m_ib)
        return;
    m_bar->OnWheel();
}

void UIListBox::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    switch (code) {
    case 2:
        m_first = a * m_cols;
        if (m_first >= m_count)
            m_first = m_count - 1;
        if (m_first < 0)
            m_first = 0;
        if (a == 0)
            m_bar->ResetPos();
        break;
    case 0xd:
        m_bar->SetRange(m_count / m_cols + (m_count % m_cols != 0));
        break;
    case 0xe:
        if (HasRows())
            m_sel = a;
        m_parent->Notify(this, 0xe, a, 0);
        break;
    default:
        m_parent->Notify(sender, code, a, b);
    }
}

void UIListBox::ScrollTo(int i)
{
    m_first = min(max(m_count - m_vis, 0), i);
    m_bar->SetRange(m_count / m_cols + (m_count % m_cols != 0));
    m_bar->SetPos(m_first / m_cols);
}

int UIListBox::GetFirst()
{
    return m_first;
}

void UIListBox::Draw2d(CRC* rc)
{
    int shown = 0;
    int x;
    int y;
    for (int i = 0; i < m_vis / m_cols; i++) {
        for (int j = 0; j < m_cols; j++) {
            std::string txt;
            std::string icon;
            if (m_count <= shown + m_first)
                continue;
            x = m_il + InnerW() / m_cols * j + m_xoff;
            y = m_it + m_rowH * i;
            txt = m_text[i * m_cols + j + m_first];
            int num = m_nums[i * m_cols + j + m_first];
            icon = m_icons[i * m_cols + j + m_first];
            int maxLen = 0x18;
            if (m_showNum && num != -1)
                maxLen -= 8;
            char digits[80];
            itoa(num, digits, 10);
            if (m_icon)
                DrawBitmap(rc, x - m_xoff, y - 3, icon.c_str(), 1, 0xffffff);
            if (m_showNum && num != -1)
                rc->DrawStringRight(m_il + InnerW() / m_cols * (j + 1) - 20, y,
                                    digits, 0, 0xff, 0xff, 0xff);
            int colour = m_flags[i * m_cols + j + m_first];
            if (i * m_cols + j + m_first == m_hover
                || i * m_cols + j + m_first == m_sel) {
                if (colour == 0)
                    rc->DrawString(x, y, (std::string("&r") + txt).c_str(),
                                   0, 0xff, 0xff, 0xff);
                else
                    rc->DrawString(x, y, (std::string("&b") + txt).c_str(),
                                   0, 0xff, 0xff, 0xff);
            } else {
                if (m_cols > 1 && txt.size() > maxLen)
                    txt = CutName(txt, maxLen);
                if (colour == 0)
                    rc->DrawStringInv(x, y, txt.c_str(), 0, 0xff, 0xff, 0xff);
                else
                    rc->DrawString(x, y, (std::string("&e") + txt).c_str(),
                                   0, 0xff, 0xff, 0xff);
            }
            shown++;
        }
    }
}

void UIListBox::Draw3d(CRC* rc)
{
    int shown = 0;
    int x;
    int y;
    for (int i = 0; i < m_vis / m_cols; i++) {
        for (int j = 0; j < m_cols; j++) {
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

void UIListBox::OnLeftDown()
{
    m_bar->OnLeftDown();
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();
    if (x < m_il || x > m_ir || y < m_it || y > m_ib)
        return;
    int oldSel = m_sel;
    m_sel = HitTest();
    if (m_sel != -1) {
        Notify(this, 0xe, m_sel, 0);
        if (m_sel == oldSel)
            m_parent->Notify(this, 0x12, m_sel, 0);
    }
}

void UIListBox::OnLeftUp()
{
    m_bar->OnLeftUp();
}

void UIListBox::OnRightDown()
{
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();
    if (x < m_il || x > m_ir || y < m_it || y > m_ib) {
        m_sel = -1;
        return;
    }
    int oldSel = m_sel;
    m_sel = HitTest();
    if (m_sel != -1 && m_sel != oldSel)
        m_parent->Notify(this, 0xe, m_sel, 0);
}

void UIListBox::OnHover()
{
    int mx = g_mouse.GetX();
    int my = g_mouse.GetY();
    int cell = HitTest();
    m_hover = cell;
    if (mx < m_il || mx > m_ir || my < m_it || my > m_ib)
        m_hover = -1;
    m_bar->OnHover();
}

// ---------------------------------------------------------------------------
// UITextBox

UITextBox::UITextBox()
{
    m_bar = 0;
}

UITextBox::~UITextBox()
{
    m_lines.erase(m_lines.begin(), m_lines.end());
}

UITextBox::UITextBox(RECT rc)
{
    m_bar = 0;
    Setup(rc);
}

void UITextBox::Setup(RECT rc)
{
    m_rc = rc;
    m_lineH = 20;
    m_vis = Height() / m_lineH;
    Clear();
    DeleteAll();
    m_bar = new UIScrollBar;
    m_bar->Setup(m_rc.right, m_rc.top + 20, Height() - 40, 0, 0);
    AddChild(m_bar);
    m_bar->SetRange(m_count);
}

void UITextBox::AddText(std::string text)
{
    char c = 0;
    std::string line("");
    int isWide = 0;
    int i = 0;
    if (m_lines.size()) {
        m_lines.push_back("&n");
        m_count++;
    }
    while (i < text.size()) {
        if (text[i] == '&') {
            if (text[i + 1] == 'n') {
                m_lines.push_back(line);
                line = "";
                m_count++;
            } else
                line.append(text, i, 2);
            isWide = 1;
        } else if (text[i] & 0x80) {
            line.append(text, i, 2);
            isWide = 1;
        } else {
            line.append(text, i, 1);
            isWide = 0;
        }
        if (text[i] == ' ' && c != ' ') {
            char last = text[i];
            std::string tmp(line);
            for (int j = i + 1; j < text.size(); j++) {
                if (text[j] == '&') {
                    if (text[j + 1] == 'n')
                        break;
                    j++;
                } else if (text[j] & 0x80) {
                    tmp.append(text, j, 2);
                    j++;
                } else
                    tmp.append(text, j, 1);
                if (text[j] == ' ' && last != ' ') {
                    if (Width() - 18 <= GetStringWidth(tmp.c_str())) {
                        m_lines.push_back(line);
                        line = "";
                        m_count++;
                    }
                    break;
                }
                last = text[j];
            }
        }
        c = text[i];
        i += isWide + 1;
        if (Width() - 18 <= GetStringWidth(line.c_str())) {
            m_lines.push_back(line);
            line = "";
            m_count++;
        }
    }
    if (line != "") {
        m_lines.push_back(line);
        m_count++;
    }
    m_bar->SetRange(m_count);
}

void UITextBox::AddRaw(std::string& text)
{
    std::string line("");
    int isWide;
    int i = 0;
    while (i < text.size()) {
        if (text[i] == '&') {
            if (text[i + 1] == 'n') {
                m_lines.push_back(line);
                line = "";
                m_count++;
            } else
                line.append(text, i, 2);
            isWide = 1;
        } else if (text[i] == ' ') {
            line.append(text, i, 1);
            isWide = 0;
        } else if (text[i] == '\r') {
            isWide = 0;
            if (i == 0) {
                m_lines.push_back(line);
                line = "";
                m_count++;
            }
        } else if (text[i] & 0x80) {
            line.append(text, i, 2);
            isWide = 1;
        } else {
            line.append(text, i, 1);
            isWide = 0;
        }
        if (Width() - 18 <= GetStringWidth(line.c_str())) {
            m_lines.push_back(line);
            line = "";
            m_count++;
        }
        if (isWide == 1)
            i += 2;
        else
            i++;
    }
    if (line != "") {
        m_lines.push_back(line);
        m_count++;
    }
    m_bar->SetRange(m_count);
}

int UITextBox::HasLines()
{
    if (m_lines.size())
        return 1;
    return 0;
}

void UITextBox::Clear()
{
    if (HasLines())
        m_lines.erase(m_lines.begin(), m_lines.end());
    m_first = 0;
    m_count = 0;
}

void UITextBox::OnWheel()
{
    int x = g_mouse.GetX();
    int y = g_mouse.GetY();
    int wheel = g_mouse.GetWheel();
    if (x < m_rc.left || x > m_rc.right || y < m_rc.top || y > m_rc.bottom)
        return;
    m_bar->OnWheel();
}

void UITextBox::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    switch (code) {
    case 2:
        m_first = a;
        if (m_first >= m_count)
            m_first = m_count - 1;
        if (m_first < 0)
            m_first = 0;
        if (a == 0)
            m_bar->ResetPos();
        break;
    case 0xd:
        m_bar->SetRange(m_count);
        break;
    }
}

void UITextBox::Draw2d(CRC* rc)
{
    int shown = 0;
    std::string s;
    int x;
    int y;
    for (int i = 0; i < m_vis; i++) {
        if (m_count <= shown + m_first)
            continue;
        x = m_rc.left;
        y = m_rc.top + m_lineH * i;
        s = m_lines[i + m_first];
        rc->DrawStringInv(x, y, s.c_str(), 0, 0xff, 0xff, 0xff);
        shown++;
    }
}

void UITextBox::Draw3d(CRC* rc)
{
    m_bar->Draw3d(rc);
}

void UITextBox::OnLeftDown()
{
    m_bar->OnLeftDown();
}

void UITextBox::OnLeftUp()
{
    m_bar->OnLeftUp();
}

void UITextBox::OnHover()
{
    m_bar->OnHover();
}

// ---------------------------------------------------------------------------
// UIBitmap

UIBitmap::UIBitmap()
{
    m_color = 0xffffff;
}

UIBitmap::UIBitmap(const char* name, int x, int y, int scale)
{
    SetPos(x, y);
    SetBitmap(name, scale, 0xffffff);
}

void UIBitmap::Draw2d(CRC* rc)
{
    if (m_name != "") {
        if (m_color == 0xffffff)
            DrawBitmap(rc, m_x, m_y, m_name.c_str(), m_scale, 0xffffff);
        else
            DrawBitmap(rc, m_x, m_y, m_name.c_str(), m_scale, m_color);
    }
}

// ---------------------------------------------------------------------------
// UITitle

UITitle::UITitle()
{
}

UITitle::UITitle(int x, int y)
{
    SetPos(x, y);
}

void UITitle::Draw3d(CRC* rc)
{
}

void UITitle::Draw2d(CRC* rc)
{
    if (m_title != "")
        DrawBitmapText(rc, m_x, m_y, m_title.c_str(), 0x57290f);
    if (m_text1 != "" || m_text2 != "")
        rc->DrawString(m_x + 0x3b, m_y + 0x1d,
                       (m_text1 + " " + m_text2).c_str(), 0, 0x57, 0x29, 0xf);
}

// ---------------------------------------------------------------------------
// UIPane: the empty slots of the page base

void UIPane::Refresh()
{
}

void UIPane::OnLeftDown()
{
}

void UIPane::OnHover()
{
}

UIMenu::UIMenu()
{
    m_count = 0;
    m_open = 0;
    m_owner = NULL;
}

void UIMenu::AddItem(const char* text, int id, int row, int arg, int enabled)
{
    m_items[m_count].m_id = id;
    m_items[m_count].m_text = text;
    m_items[m_count].m_row = row;
    m_items[m_count].m_arg = arg;
    m_items[m_count].m_enabled = enabled;
    m_count++;
}

void UIMenu::Open(int x, int y, UIObject* owner)
{
    int maxWidth = 0;
    int i;
    int len;
    for (i = 0; i < m_count; i++)
    {
        len = GetStringWidth(m_items[i].m_text.c_str()) - 20;
        if (len > maxWidth)
            maxWidth = len;
    }
    m_width = (maxWidth + 19) / 20;
    m_height = m_count;
    m_x = maxWidth + x + 19 > g_gameFrame->GetRC()->m_width ? x - (maxWidth + 19) : x;
    m_y = y;
    m_owner = owner;
    SetOpen(1);
}

int UIMenu::HitTest()
{
    int mx = g_mouse.GetX();
    int my = g_mouse.GetY();
    if (mx < m_x || my < m_y)
        return -1;
    if (mx > m_x + (m_width + 1) * 20 || my > m_y + m_height * 20)
        return -1;
    return (my - m_y) / 20;
}

void UIMenu::SetOpen(int open)
{
    m_open = open;
    if (open)
        SetCapture();
    else
        ReleaseCapture();
}

void UIMenu::Draw3d(CRC* rc)
{
    if (IsOpen())
        DrawDialogFrame(rc, m_x, m_y, m_width, m_height, 0, -1, 1);
}

void UIMenu::Draw2d(CRC* rc)
{
    if (IsOpen())
    {
        int hit = HitTest();
        for (int i = 0; i < m_height; i++)
        {
            if (hit == i && m_items[i].m_enabled)
                rc->DrawString(m_x, m_y + i * 20 - 2, m_items[i].m_text.c_str(), 0, 0xff, 0, 0);
            else if (m_items[i].m_enabled)
                rc->DrawStringInv(m_x, m_y + i * 20 - 2, m_items[i].m_text.c_str(), 0, 0xff, 0xff, 0xff);
            else
                rc->DrawString(m_x, m_y + i * 20 - 2, m_items[i].m_text.c_str(), 0, 0xaa, 0xaa, 0xaa);
        }
    }
}

void UIMenu::OnRightDown()
{
    if (IsOpen() && HitTest() == -1)
        SetOpen(0);
}

void UIMenu::OnLeftDown()
{
    int mx = g_mouse.GetX();
    int my = g_mouse.GetY();
    if (IsOpen())
    {
        int hit = HitTest();
        if (hit == -1)
            SetOpen(0);
        else
        {
            if (!m_items[hit].m_enabled)
                return;
            int unused = 0;
            SetOpen(0);
            m_owner->Notify(this, m_items[hit].m_id, m_items[hit].m_row, m_items[hit].m_arg);
        }
    }
}

void UIPlayerMenu::Open(int x, int y, UIObject* owner)
{
    m_width = g_session.m_partySize * 3;
    m_height = 4;
    m_x = g_uiLeft + 200;
    m_y = y;
    m_owner = owner;
    SetOpen(1);
}

void UIPlayerMenu::SetArgs(int a, int b)
{
    m_a = a;
    m_b = b;
}

int UIPlayerMenu::HitTest()
{
    int mx = g_mouse.GetX();
    int my = g_mouse.GetY();
    if (mx < m_x || my < m_y)
        return -1;
    if (mx > m_x + (m_width + 1) * 20 || my > m_y + m_height * 20)
        return -1;
    return (mx - m_x) / 60;
}

void UIPlayerMenu::Draw2d(CRC* rc)
{
}

void UIPlayerMenu::Draw3d(CRC* rc)
{
    int mx = g_mouse.GetX();
    int my = g_mouse.GetY();
    UIMenu::Draw3d(rc);
    if (IsOpen())
    {
        for (int i = 0; i < g_session.m_partySize; i++)
        {
            char buf[80];
            int x = m_x + i * 60 + 30;
            int y = m_y + 35;
            if (HitTest() == i)
                rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get("system\\PlayerIcon.act"),
                            (CSprRes*)GetResMgr()->Get("system\\PlayerIcon.spr"),
                            g_session.m_party[i], 1, 1.5f, 0, -1, 1);
            else
                rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get("system\\PlayerIcon.act"),
                            (CSprRes*)GetResMgr()->Get("system\\PlayerIcon.spr"),
                            g_session.m_party[i], 0, 1.0f, 0, -1, 1);
            sprintf(buf, "%d/%d", g_session.m_chars[g_session.m_party[i]].m_hp,
                    g_session.m_chars[g_session.m_party[i]].m_maxHp);
            DrawFontTextRight(rc, x + 20, y + 37, buf, 0);
        }
    }
}

void UIPlayerMenu::OnLeftDown()
{
    int mx = g_mouse.GetX();
    int my = g_mouse.GetY();
    if (IsOpen())
    {
        int hit = HitTest();
        if (hit == -1)
            SetOpen(0);
        else
        {
            SetOpen(0);
            m_owner->Notify(this, m_a, m_b, hit);
        }
    }
}

void UITacticsMenu::Open(int x, int y, int ch, UIObject* owner)
{
    m_x = x;
    m_y = y;
    m_char = ch;
    m_owner = owner;
    m_bands[0] = (g_session.m_chars[ch].m_customTactic >> 24) & 0xff;
    m_bands[1] = (g_session.m_chars[ch].m_customTactic >> 16) & 0xff;
    m_bands[2] = (g_session.m_chars[ch].m_customTactic >> 8) & 0xff;
    m_bands[3] = g_session.m_chars[ch].m_customTactic & 0xff;
    SetOpen(1);
}

void UITacticsMenu::Draw3d(CRC* rc)
{
    g_tacticsTick++;
    if (g_tacticsTick % 20 == 0)
        g_tacticsBlink = 1 - g_tacticsBlink;
    if (IsOpen())
    {
        for (int i = 0; i < 20; i++)
        {
            int x = i % 5 * 27 + m_x + 17;
            int y = i / 5 * 28 + m_y + 44;
            int lit = m_bands[i / 5] == i % 5;
            if (lit == 1)
                lit = g_tacticsBlink;
            rc->DrawAct(x, y, (CActRes*)GetResMgr()->Get("system\\tactics.act"),
                        (CSprRes*)GetResMgr()->Get("system\\tactics.spr"),
                        i % 5, lit, 1.0f, 0, -1, 1);
        }
    }
}

void UITacticsMenu::Draw2d(CRC* rc)
{
    if (IsOpen())
        DrawBitmap(rc, m_x, m_y, "UserInterface\\tactics.bmp", 1, 0xffffff);
}

int UITacticsMenu::HitTest()
{
    int mx = g_mouse.GetX();
    int my = g_mouse.GetY();
    if (mx < m_x + 4 || my < m_y + 22)
        return -1;
    if (mx > m_x + 139 || my > m_y + 132)
        return -1;
    return (my - m_y - 22) / 27;
}

void UITacticsMenu::OnLeftDown()
{
    int mx = g_mouse.GetX();
    int my = g_mouse.GetY();
    if (IsOpen())
    {
        int row = HitTest();
        if (row != -1)
        {
            m_bands[row] = (mx - m_x - 4) / 27;
            g_session.m_chars[m_char].m_customTactic = (m_bands[0] << 24) & 0xff000000;
            g_session.m_chars[m_char].m_customTactic += (m_bands[1] << 16) & 0xff0000;
            g_session.m_chars[m_char].m_customTactic += (m_bands[2] << 8) & 0xff00;
            g_session.m_chars[m_char].m_customTactic += m_bands[3] & 0xff;
        }
        else
            SetOpen(0);
    }
}

// ---------------------------------------------------------------------
// UIMessage
// ---------------------------------------------------------------------

UIMessage::UIMessage()
{
    m_reply.m_text = "";
    m_shown = 0;
    m_pressed = -1;
    m_owner = 0;
    m_result = 0;
}

void UIMessage::SetShown(int show)
{
    m_shown = show;
    if (show)
        SetCapture();
    else
        ReleaseCapture();
}

int UIMessage::ButtonAt()
{
    int mx = g_mouse.GetX();
    int my = g_mouse.GetY();

    if (mx > m_buttons[0].GetX() - 25 && mx < m_buttons[0].GetX() + 30
        && my > m_buttons[0].GetY() - 20 && my < m_buttons[0].GetY() + 10)
        return 0;
    if (m_kind == 0)
        return -1;
    if (mx > m_buttons[1].GetX() - 25 && mx < m_buttons[1].GetX() + 30
        && my > m_buttons[1].GetY() - 20 && my < m_buttons[1].GetY() + 10)
        return 1;
    if (m_kind == 1)
        return -1;
    if (mx > m_buttons[2].GetX() - 25 && mx < m_buttons[2].GetX() + 30
        && my > m_buttons[2].GetY() - 20 && my < m_buttons[2].GetY() + 10)
        return 1;
    return -1;
}

void UIMessage::Draw3d(CRC* rc)
{
    g_msgTick++;
    if (IsShown()) {
        DrawDialogFrame(rc, m_x, m_y, m_width, m_height, 1, -1, 1);
        switch (m_kind) {
        case 0:
            m_buttons[0].Draw3d(rc);
            break;
        case 1:
            m_buttons[0].Draw3d(rc);
            m_buttons[1].Draw3d(rc);
            break;
        case 2:
            m_buttons[0].Draw3d(rc);
            m_buttons[2].Draw3d(rc);
            break;
        }
        m_textBox.Draw3d(rc);
    }
}

void UIMessage::Draw2d(CRC* rc)
{
    if (IsShown())
        m_textBox.Draw2d(rc);
}

void UIMessage::OnRightDown()
{
    if (ButtonAt() == -1) {
        if (m_kind == 1) {
            m_buttons[1].Pulse(1);
            m_pressed = 1;
        }
        else if (m_kind == 2) {
            m_buttons[2].Pulse(1);
            m_pressed = 2;
        }
    }
    if (IsShown()) {
        if (m_pressed != -1)
            SetShown(0);
        m_textBox.OnRightDown();
    }
    if (m_pressed == 0)
        Notify(this, 0x1c, 0, 0);
    else if (m_pressed == 1 && m_kind == 1)
        Notify(this, 0x1d, 0, 0);
    else if (m_pressed == 1 && m_kind == 2)
        Notify(this, 0x1e, 0, 0);
}

void UIMessage::OnLeftDown()
{
    m_pressed = ButtonAt();
    if (IsShown()) {
        if (m_pressed != -1)
            SetShown(0);
        m_textBox.OnLeftDown();
    }
    if (m_pressed == 0)
        Notify(this, 0x1c, 0, 0);
    else if (m_pressed == 1 && m_kind == 1)
        Notify(this, 0x1d, 0, 0);
    else if (m_pressed == 1 && m_kind == 2)
        Notify(this, 0x1e, 0, 0);
}

void UIMessage::OnHover()
{
    int mx = g_mouse.GetX();
    int my = g_mouse.GetY();

    if (IsShown()) {
        int hit = ButtonAt();
        if (hit == 0) {
            if (g_msgHover != hit) {
                m_buttons[0].Pulse(1);
                g_msgHover = hit;
            }
            m_buttons[1].Deselect();
            m_buttons[2].Deselect();
            m_buttons[0].Select();
        }
        else if (hit == 1 && m_kind == 1) {
            if (g_msgHover != hit) {
                m_buttons[1].Pulse(1);
                g_msgHover = hit;
            }
            m_buttons[0].Deselect();
            m_buttons[2].Deselect();
            m_buttons[1].Select();
        }
        else if (hit == 1 && m_kind == 2) {
            if (g_msgHover != hit) {
                m_buttons[2].Pulse(1);
                g_msgHover = hit;
            }
            m_buttons[0].Deselect();
            m_buttons[1].Deselect();
            m_buttons[2].Select();
        }
        else {
            for (int i = 0; i < 3; i++) {
                m_buttons[i].Deselect();
                g_msgHover = hit;
            }
        }
        m_textBox.OnHover();
    }
}

void UIMessage::OnWheel()
{
    m_textBox.OnWheel();
}

void UIMessage::Show(UIObject* owner, int kind, int x, int y)
{
    int cells = 0;
    int w = GetStringWidth(m_reply.m_text.c_str()) - 20;
    x += g_uiLeft;
    y += g_uiTop;
    if (w > cells)
        cells = (w + 19) / 20;
    m_width = cells > 12 ? 12 : cells;
    m_height = cells / 12 + 3;

    RECT rc;
    rc.left = x;
    rc.top = y;
    rc.right = x + m_width * 20 + 30;
    rc.bottom = y + m_height * 20;
    m_textBox.Setup(rc);
    m_textBox.AddText(m_reply.m_text);
    m_x = x;
    m_y = y;

    m_buttons[0].Setup(m_x + m_width * 20 / ((kind != 0) + 2), m_y + m_height * 20 - 20,
                       "system\\ok_shop.act", "system\\ok_shop.spr", 0, 0,
                       kind == 0 ? "OK" : "YES", -1);
    m_buttons[1].Setup(m_x + m_width * 20 / 3 + 70, m_y + m_height * 20 - 20,
                       "system\\ok_shop.act", "system\\ok_shop.spr", 0, 2, "NO", -1);
    m_buttons[2].Setup(m_x + m_width * 20 / 3 + 70, m_y + m_height * 20 - 20,
                       "system\\ok_shop.act", "system\\ok_shop.spr", 0, 3, "CANCEL", -1);
    m_pressed = -1;
    m_owner = owner;
    m_kind = kind;
    SetShown(1);
}

void UIMessage::ShowLarge(UIObject* owner, int kind, int x, int y)
{
    kind = 0;
    x = 40;
    y = 40;
    x += g_uiLeft;
    y += g_uiTop;
    m_width = 27;
    m_height = 20;

    RECT rc;
    rc.left = x;
    rc.top = y;
    rc.right = x + 560;
    rc.bottom = y + 360;
    m_textBox.Setup(rc);
    m_textBox.Clear();
    m_x = x;
    m_y = y;

    m_buttons[0].Setup(g_uiLeft + 320, g_uiTop + 427,
                       "system\\ok_shop.act", "system\\ok_shop.spr", 0, 0,
                       kind == 0 ? "OK" : "YES", -1);
    m_buttons[1].Setup(m_x + m_width * 20 / 3 + 70, m_y + m_height * 20 - 20,
                       "system\\ok_shop.act", "system\\ok_shop.spr", 0, 2, "NO", -1);
    m_buttons[2].Setup(m_x + m_width * 20 / 3 + 70, m_y + m_height * 20 - 20,
                       "system\\ok_shop.act", "system\\ok_shop.spr", 0, 3, "CANCEL", -1);
    m_pressed = -1;
    m_owner = owner;
    m_kind = kind;
    SetShown(1);
}

void UIMessage::AddLine(std::string& text)
{
    m_textBox.AddRaw(text);
}

void UIMessage::SetText(std::string text, UIObject* owner, int code, int a, int b)
{
    m_reply.m_text = text.c_str();
    m_reply.m_code = code;
    m_reply.m_a = a;
    m_reply.m_b = b;
    m_owner = owner;
}

void UIMessage::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    switch (code) {
    case 0x1c:
        m_result = 1;
        m_owner->Notify(this, m_reply.m_code, m_reply.m_a, m_reply.m_b);
        break;
    case 0x1d:
        m_result = 0;
        break;
    case 0x1e:
        m_result = 0;
        break;
    }
}

int UIMessage::TakeResult()
{
    int result = m_result;
    m_result = 0;
    return result;
}

// ---------------------------------------------------------------------
// UICloseSession
// ---------------------------------------------------------------------

void UICloseSession::Setup(int left, int top, int right, int bottom, int visible)
{
    m_left = left;
    m_top = top;
    m_right = right;
    m_bottom = bottom;
    m_visible = visible;
}

void UICloseSession::Draw3d(CRC* rc)
{
    if (!m_visible)
        return;
    int mx = g_mouse.GetX();
    int my = g_mouse.GetY();
    if (mx > m_left && mx < m_right && my > m_top && my < m_bottom) {
        if (m_pressed == 0)
            rc->DrawAct(m_left, m_top, (CActRes*)GetResMgr()->Get("system\\closeBtn.act"),
                        (CSprRes*)GetResMgr()->Get("system\\closeBtn.spr"), 0, 0, 1.0f, 0, -1, 1);
        else
            rc->DrawAct(m_left, m_top, (CActRes*)GetResMgr()->Get("system\\closeBtn.act"),
                        (CSprRes*)GetResMgr()->Get("system\\closeBtn.spr"), 0, 2, 1.0f, 0, -1, 1);
    }
    else
        rc->DrawAct(m_left, m_top, (CActRes*)GetResMgr()->Get("system\\closeBtn.act"),
                    (CSprRes*)GetResMgr()->Get("system\\closeBtn.spr"), 0, 1, 1.0f, 0, -1, 1);
}

void UICloseSession::OnLeftDown()
{
    int mx = g_mouse.GetX();
    int my = g_mouse.GetY();
    if (mx > m_left && mx < m_right && my > m_top && my < m_bottom) {
        m_pressed = 1;
        SetCapture();
    }
}

void UICloseSession::OnLeftUp()
{
    m_pressed = 0;
    int mx = g_mouse.GetX();
    int my = g_mouse.GetY();
    if (g_desktop->m_capture == this)
        ReleaseCapture();
    if (mx > m_left && mx < m_right && my > m_top && my < m_bottom) {
        m_parent->Notify(this, 0x17, 5, 0);
        g_desktop->Close();
    }
}

// ---------------------------------------------------------------------
// UIPanel
// ---------------------------------------------------------------------

void UIPanel::Setup(UIPanelDesc desc, int animate)
{
    m_desc = desc;
    m_animate = animate;
    m_step = m_animate ? 8 : 0;
    m_opened = 1;
}

RECT UIPanel::InnerRect()
{
    RECT rc;
    if (m_desc.m_framed) {
        rc.left = m_desc.m_left;
        rc.top = m_desc.m_top + (m_desc.m_titled ? 20 : 0);
        rc.right = m_desc.m_right + 20;
        rc.bottom = m_desc.m_bottom - m_desc.m_rows * 20 - 20;
    }
    else {
        rc.left = m_desc.m_left;
        rc.top = m_desc.m_top;
        rc.right = m_desc.m_right + 20;
        rc.bottom = m_desc.m_bottom - 20;
    }
    return rc;
}

void UIPanel::Draw3d(CRC* rc)
{
    int type = m_desc.m_titled ? 2 : m_desc.m_framed != 0;
    if (m_animate) {
        if (m_step > 8) {
            m_opened = 1;
            m_step = 0;
        }
        else if (m_opened == 0) {
            DrawPanelFrame(rc, m_desc.m_left, m_desc.m_top, Width() / 20 * m_step / 8,
                           Height() / 20 * m_step / 8, 0, 0, 0xeeffffff);
            m_step++;
        }
        else
            DrawPanelFrame(rc, m_desc.m_left, m_desc.m_top, Width() / 20, Height() / 20,
                           type, m_desc.m_rows, 0xeeffffff);
    }
    else
        DrawPanelFrame(rc, m_desc.m_left, m_desc.m_top, Width() / 20, Height() / 20,
                       type, m_desc.m_rows, 0xeeffffff);

    std::list<UIObject*>::iterator iter = m_children.begin();
    UIObject* child;
    while (iter != m_children.end()) {
        child = *iter;
        child->Draw3d(rc);
        iter++;
    }
}

void UIPanel::Draw2d(CRC* rc)
{
    std::list<UIObject*>::iterator iter = m_children.begin();
    UIObject* child;
    while (iter != m_children.end()) {
        child = *iter;
        child->Draw2d(rc);
        iter++;
    }
    if (m_desc.m_titled)
        rc->DrawString(m_desc.m_left, m_desc.m_top - 5, m_desc.m_title.c_str(), 0, 0x95, 0x6d, 0x36);
}

void UIPanel::OnHover()
{
    std::list<UIObject*>::iterator iter = m_children.begin();
    UIObject* child;
    while (iter != m_children.end()) {
        child = *iter;
        child->OnHover();
        iter++;
    }
}

void UIPanel::OnLeftDown()
{
    std::list<UIObject*>::iterator iter = m_children.begin();
    UIObject* child;
    while (iter != m_children.end()) {
        child = *iter;
        child->OnLeftDown();
        iter++;
    }
}

void UIPanel::OnLeftUp()
{
    std::list<UIObject*>::iterator iter = m_children.begin();
    UIObject* child;
    while (iter != m_children.end()) {
        child = *iter;
        child->OnLeftUp();
        iter++;
    }
}

void UIPanel::OnRightDown()
{
    std::list<UIObject*>::iterator iter = m_children.begin();
    UIObject* child;
    while (iter != m_children.end()) {
        child = *iter;
        child->OnRightDown();
        iter++;
    }
}

void UIPanel::OnRightUp()
{
    std::list<UIObject*>::iterator iter = m_children.begin();
    UIObject* child;
    while (iter != m_children.end()) {
        child = *iter;
        child->OnRightUp();
        iter++;
    }
}

void UIPanel::Notify(UIObject* sender, int code, intptr_t a, intptr_t b)
{
    std::list<UIObject*>::iterator iter = m_children.begin();
    UIObject* child;
    while (iter != m_children.end()) {
        child = *iter;
        child->Notify(sender, code, a, b);
        iter++;
    }
}

// ---------------------------------------------------------------------
// CutName
// ---------------------------------------------------------------------

std::string __fastcall CutName(std::string s, int len)
{
    int i;
    for (i = 0; i < len - 3; i++) {
        if (s[i] & 0x80)
            i++;
    }
    s.resize(i);
    s += "...";
    return s;
}
