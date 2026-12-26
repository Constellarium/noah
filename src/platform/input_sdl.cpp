#include <algorithm>
#include "Common.h"
#include "Input.h"
#include "Controller.h"
#include <SDL3/SDL.h>
#include "platform/settings.h"
#include "platform/actions.h"
#include "Device.h"
#include <cstring>

CMouse g_mouse;
CControllerList g_pads;
CController* g_keyPad = nullptr;

namespace noah::input {
static int s_wheelDelta = 0;

void onMouseWheel(float y) {
    if (y > 0.0f) s_wheelDelta += 120;
    else if (y < 0.0f) s_wheelDelta -= 120;
}

// Android Back acts as Escape, held while the key is down and for two polls after release.
static constexpr int kHeld = 1 << 30;
static int s_backFrames = 0;

void onBackKey(bool down) {
    s_backFrames = down ? kHeld : 2;
}

bool backActive() { return s_backFrames > 0; }
} // namespace noah::input

static SDL_Scancode vkToScancode(int vk) {
    if (vk >= 'A' && vk <= 'Z') {
        return static_cast<SDL_Scancode>(SDL_SCANCODE_A + (vk - 'A'));
    }
    if (vk >= '0' && vk <= '9') {
        return (vk == '0') ? SDL_SCANCODE_0 : static_cast<SDL_Scancode>(SDL_SCANCODE_1 + (vk - '1'));
    }
    if (vk >= 0x70 && vk <= 0x7B) { // VK_F1..VK_F12
        return static_cast<SDL_Scancode>(SDL_SCANCODE_F1 + (vk - 0x70));
    }
    switch (vk) {
        case VK_BACK:     return SDL_SCANCODE_BACKSPACE;
        case VK_TAB:      return SDL_SCANCODE_TAB;
        case VK_RETURN:   return SDL_SCANCODE_RETURN;
        case VK_SHIFT:    return SDL_SCANCODE_LSHIFT;
        case VK_CONTROL:  return SDL_SCANCODE_LCTRL;
        case VK_MENU:     return SDL_SCANCODE_LALT;
        case VK_ESCAPE:   return SDL_SCANCODE_ESCAPE;
        case VK_SPACE:    return SDL_SCANCODE_SPACE;
        case VK_PRIOR:    return SDL_SCANCODE_PAGEUP;
        case VK_NEXT:     return SDL_SCANCODE_PAGEDOWN;
        case VK_END:      return SDL_SCANCODE_END;
        case VK_HOME:     return SDL_SCANCODE_HOME;
        case VK_LEFT:     return SDL_SCANCODE_LEFT;
        case VK_UP:       return SDL_SCANCODE_UP;
        case VK_RIGHT:    return SDL_SCANCODE_RIGHT;
        case VK_DOWN:     return SDL_SCANCODE_DOWN;
        case VK_SNAPSHOT: return SDL_SCANCODE_PRINTSCREEN;
        case VK_INSERT:   return SDL_SCANCODE_INSERT;
        case VK_DELETE:   return SDL_SCANCODE_DELETE;
        case VK_NUMPAD0:  return SDL_SCANCODE_KP_0;
        case VK_NUMPAD1:  return SDL_SCANCODE_KP_1;
        case VK_NUMPAD2:  return SDL_SCANCODE_KP_2;
        case VK_NUMPAD3:  return SDL_SCANCODE_KP_3;
        case VK_NUMPAD4:  return SDL_SCANCODE_KP_4;
        case VK_NUMPAD5:  return SDL_SCANCODE_KP_5;
        case VK_NUMPAD6:  return SDL_SCANCODE_KP_6;
        case VK_NUMPAD7:  return SDL_SCANCODE_KP_7;
        case VK_NUMPAD8:  return SDL_SCANCODE_KP_8;
        case VK_NUMPAD9:  return SDL_SCANCODE_KP_9;
        case VK_ADD:      return SDL_SCANCODE_KP_PLUS;
        case VK_SUBTRACT: return SDL_SCANCODE_KP_MINUS;
        default:          return SDL_SCANCODE_UNKNOWN;
    }
}

#if !defined(_WIN32)
SHORT GetAsyncKeyState(int vk) {
    int numKeys = 0;
    const bool* keys = SDL_GetKeyboardState(&numKeys);
    if (!keys) return 0;

    if (vk == VK_SHIFT) {
        bool down = (SDL_SCANCODE_LSHIFT < numKeys && keys[SDL_SCANCODE_LSHIFT]) ||
                    (SDL_SCANCODE_RSHIFT < numKeys && keys[SDL_SCANCODE_RSHIFT]);
        return down ? static_cast<SHORT>(0x8000) : 0;
    }
    if (vk == VK_CONTROL) {
        bool down = (SDL_SCANCODE_LCTRL < numKeys && keys[SDL_SCANCODE_LCTRL]) ||
                    (SDL_SCANCODE_RCTRL < numKeys && keys[SDL_SCANCODE_RCTRL]);
        return down ? static_cast<SHORT>(0x8000) : 0;
    }
    if (vk == VK_MENU) {
        bool down = (SDL_SCANCODE_LALT < numKeys && keys[SDL_SCANCODE_LALT]) ||
                    (SDL_SCANCODE_RALT < numKeys && keys[SDL_SCANCODE_RALT]);
        return down ? static_cast<SHORT>(0x8000) : 0;
    }
    if (vk == VK_ESCAPE && noah::input::backActive()) {
        return static_cast<SHORT>(0x8000);
    }
    SDL_Scancode sc = vkToScancode(vk);
    if (sc != SDL_SCANCODE_UNKNOWN && static_cast<int>(sc) < numKeys && keys[sc]) {
        return static_cast<SHORT>(0x8000);
    }
    return 0;
}
#endif

int __fastcall AcquireMouse(int /*acquire*/) {
    return 1;
}

void CMouse::Create() {
    m_di = nullptr;
    m_device = nullptr;
    m_event = nullptr;
    Reset();
}

void CMouse::Release() {
    m_device = nullptr;
    m_di = nullptr;
}

void CMouse::Reset() {
    m_dx = 0;
    m_dy = 0;
    m_x = 320;
    m_y = 240;
    m_wheel = 0;
    m_down[0] = m_down[1] = 0;
    m_edge[0] = m_edge[1] = KEY_IDLE;
    noah::input::s_wheelDelta = 0;
}

void CMouse::Poll() {
    ApplyPadMouse();
    float fx = 0.0f, fy = 0.0f;
    SDL_MouseButtonFlags buttons = SDL_GetMouseState(&fx, &fy);

    // Map window coordinates through the active aspect viewport into 640x480.
    int winW = 640, winH = 480;
    SDL_Window* win = SDL_GetMouseFocus();
    if (!win) win = SDL_GL_GetCurrentWindow();
    if (win) {
        SDL_GetWindowSize(win, &winW, &winH);
    }
    int vx = 0, vy = 0, vw = winW, vh = winH;
    noah::settings::computeViewport(winW, winH, vx, vy, vw, vh);
    int lw = g_h.m_dwRenderWidth  ? static_cast<int>(g_h.m_dwRenderWidth)  : 640;
    int lh = g_h.m_dwRenderHeight ? static_cast<int>(g_h.m_dwRenderHeight) : 480;
    int nx = (vw > 0) ? static_cast<int>((fx - static_cast<float>(vx)) * static_cast<float>(lw) / static_cast<float>(vw)) : static_cast<int>(fx);
    int ny = (vh > 0) ? static_cast<int>((fy - static_cast<float>(vy)) * static_cast<float>(lh) / static_cast<float>(vh)) : static_cast<int>(fy);
    nx = std::clamp(nx, 0, lw - 1);
    ny = std::clamp(ny, 0, lh - 1);
    NoteOsPointer(nx, ny, (buttons & (SDL_BUTTON_LMASK | SDL_BUTTON_RMASK)) ? 1 : 0);
    if (PadCursorVirtual())
        PadCursorPosition(&nx, &ny);

    m_dx = nx - m_x;
    m_dy = ny - m_y;
    m_x = nx;
    m_y = ny;

    m_wheel = noah::input::s_wheelDelta;
    noah::input::s_wheelDelta = 0;

    int cur[2];
    cur[0] = ((buttons & SDL_BUTTON_LMASK) || PadMouseLeft()) ? 1 : 0;
    cur[1] = ((buttons & SDL_BUTTON_RMASK) || PadMouseRight()) ? 1 : 0;
    if (noah::input::s_backFrames > 0 && noah::input::s_backFrames != noah::input::kHeld)
        --noah::input::s_backFrames;

    for (int i = 0; i < 2; ++i) {
        if (cur[i] && !m_down[i]) m_edge[i] = KEY_PRESSED;
        else if (cur[i] && m_down[i]) m_edge[i] = KEY_HELD;
        else if (!cur[i] && m_down[i]) m_edge[i] = KEY_RELEASED;
        else m_edge[i] = KEY_IDLE;
        m_down[i] = cur[i];
    }
}

// --- CController ---
CController::CController() {
    m_doubleTime = 15;
    Clear();
}

void CController::Clear() {
    m_direction = 0;
    for (int i = 0; i < 10; ++i) {
        m_button[i] = KEY_IDLE;
        m_raw[i] = 0;
        m_last[i] = 0;
        m_timer[i] = 0;
    }
}

void CController::Load(CInputRecord* rec) {
    if (!rec) return;
    m_direction = rec->direction;
    for (int i = 0; i < 10; ++i) m_button[i] = rec->button[i];
}

void CController::Save(CInputRecord* rec) {
    if (!rec) return;
    rec->direction = m_direction;
    for (int i = 0; i < 10; ++i) rec->button[i] = m_button[i];
}

void CController::Update() {
    for (int i = 0; i < 10; ++i) {
        if (m_timer[i] > 0) m_timer[i]--;
        if (m_raw[i] && !m_last[i]) {
            if (m_timer[i] > 0) {
                m_button[i] = KEY_DOUBLE;
                m_timer[i] = 0;
            } else {
                m_button[i] = KEY_PRESSED;
                m_timer[i] = m_doubleTime;
            }
        } else if (m_raw[i] && m_last[i]) {
            m_button[i] = KEY_HELD;
        } else if (!m_raw[i] && m_last[i]) {
            m_button[i] = KEY_RELEASED;
        } else {
            m_button[i] = KEY_IDLE;
        }
        m_last[i] = m_raw[i];
    }

    int up = m_raw[BUTTON_UP];
    int dn = m_raw[BUTTON_DOWN];
    int lt = m_raw[BUTTON_LEFT];
    int rt = m_raw[BUTTON_RIGHT];
    if (up && !dn) {
        if (lt && !rt) m_direction = 8;
        else if (rt && !lt) m_direction = 2;
        else m_direction = 1;
    } else if (dn && !up) {
        if (lt && !rt) m_direction = 6;
        else if (rt && !lt) m_direction = 4;
        else m_direction = 5;
    } else {
        if (lt && !rt) m_direction = 7;
        else if (rt && !lt) m_direction = 3;
        else m_direction = 0;
    }
}


// --- action list ---
static int s_actionKeys[ACTION_COUNT] = {
    VK_UP, VK_LEFT, VK_RIGHT, VK_DOWN,
    VK_SPACE, VK_RETURN,
    'Q', 'E', 'A', 'S',
    VK_ESCAPE,
    VK_F1, VK_F2, VK_F3, VK_F4, VK_F5, VK_F6, VK_F9,
    VK_TAB,
    VK_SHIFT,
    'A', 'D', 'T', 'I', 'E', 'U', 'M', 'F',
    VK_RETURN, VK_SPACE,
    '1', '2', '3', '4', '5'
};

// --- CKeyPad ---
CKeyPad::CKeyPad() {
    m_keys[BUTTON_UP]       = VK_UP;
    m_keys[BUTTON_DOWN]     = VK_DOWN;
    m_keys[BUTTON_LEFT]     = VK_LEFT;
    m_keys[BUTTON_RIGHT]    = VK_RIGHT;
    m_keys[BUTTON_ACTION0]  = VK_SPACE;
    m_keys[BUTTON_ACTION1]  = VK_RETURN;
    m_keys[BUTTON_TURN_CCW] = 'Q';
    m_keys[BUTTON_TURN_CW]  = 'E';
    m_keys[BUTTON_ZOOM_OUT] = 'A';
    m_keys[BUTTON_ZOOM_IN]  = 'S';
}

CKeyPad::~CKeyPad() = default;

void CKeyPad::Poll() {
    for (int i = 0; i < 10; ++i) {
        m_raw[i] = IsActionDown(i) ? 1 : 0;
    }
}

void CKeyPad::Bind(int button, int vk) {
    m_keys[button] = vk;
    if (button >= 0 && button < 10)
        s_actionKeys[button] = vk;
}

int CKeyPad::GetBinding(int button) {
    if (button >= 0 && button < 10)
        return ActionKey(button);
    auto it = m_keys.find(button);
    return (it != m_keys.end()) ? it->second : 0;
}

// --- CJoyPad ---
CJoyPad::CJoyPad() : m_joyId(0) {
    std::memset(&m_info, 0, sizeof(m_info));
}
CJoyPad::~CJoyPad() = default;
void CJoyPad::Poll() {}
void CJoyPad::SetJoyId(int id) { m_joyId = static_cast<UINT>(id); }

// --- CControllerList ---
CControllerList::CControllerList() : m_mode(0), m_frame(0), m_buffer(nullptr) {
    std::memset(m_name, 0, sizeof(m_name));
}

CControllerList::~CControllerList() {
    DeleteAll();
}

void CControllerList::DeleteAll() {
    for (CController* c : m_list) delete c;
    m_list.clear();
}

void CControllerList::Update() {
    for (CController* c : m_list) {
        c->Poll();
        c->Update();
    }
}

CController* CControllerList::AddKeyPad() {
    auto* kp = new CKeyPad();
    m_list.push_back(kp);
    return kp;
}

CController* CControllerList::AddJoyPad() {
    auto* jp = new CJoyPad();
    m_list.push_back(jp);
    return jp;
}

void CControllerList::StartRecord(const char*) {}
void CControllerList::LoadRecording(const char*) {}
void CControllerList::StopRecord() {}

int ActionKey(int action) {
    if (action < 0 || action >= ACTION_COUNT) return 0;
    return s_actionKeys[action];
}

void BindAction(int action, int vk) {
    if (action < 0 || action >= ACTION_COUNT) return;
    s_actionKeys[action] = vk;
}

int IsActionDown(int action) {
    int vk = ActionKey(action);
    if (vk && IsKeyDown(vk)) return 1;
    if (action == ACTION_CANCEL && noah::input::backActive()) return 1;
    if (IsPadActionDown(action)) return 1;
    return 0;
}

bool ActionMatchesScancode(int action, int scancode) {
    SDL_Scancode bound = vkToScancode(ActionKey(action));
    return bound != SDL_SCANCODE_UNKNOWN && static_cast<int>(bound) == scancode;
}

int BattleHotkeyAction(int vk) {
    switch (vk) {
        case 'A': return ACTION_BATTLE_ATTACK;
        case 'D': return ACTION_BATTLE_DEFENSE;
        case 'T': return ACTION_BATTLE_SKILL;
        case 'I': return ACTION_BATTLE_ITEM;
        case 'E': return ACTION_BATTLE_EQUIP;
        case 'U': return ACTION_BATTLE_AUTO;
        case 'M': return ACTION_BATTLE_MOVE;
        case 'F': return ACTION_BATTLE_FLEE;
        case '1': return ACTION_BATTLE_TACTIC1;
        case '2': return ACTION_BATTLE_TACTIC2;
        case '3': return ACTION_BATTLE_TACTIC3;
        case '4': return ACTION_BATTLE_TACTIC4;
        case '5': return ACTION_BATTLE_TACTIC5;
        default: return -1;
    }
}
