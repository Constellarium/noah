#define NOAH_NO_STDIO_WRAP
#include "platform/bindings.h"
#include "platform/actions.h"
#include "platform/actions.h"
#include "platform/settings.h"
#include "Common.h"
#include "Input.h"
#include "RC.h"
#include "ResMgr.h"
#include "Device.h"
#include "UI.h"
#include "UIWidgets.h"
#include "ActRes.h"
#include "Sprite.h"
#include "render/gl_loader.h"
#include <SDL3/SDL.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

extern int g_uiLeft;
extern int g_uiTop;
extern void DrawDialogFrame(CRC* rc, int x, int y, int width, int height, int style,
                            DWORD color, int flag);
void WaitFrame();
void DrawControlsBackground(CRC* rc);
void CaptureControlsBackground();
extern bool g_quit;
int WiimoteSideSign();

namespace noah {
std::string resolvePath(const char* rawPath, bool forWrite = false);
}

namespace {

const char* kActionNames[ACTION_COUNT] = {
    "Up", "Left", "Right", "Down",
    "Jump", "Action",
    "Turn Left", "Turn Right", "Zoom Out", "Zoom In",
    "Quit", "Close Menu", "Diary", "Compass Next", "Compass Prev",
    "Overview", "History", "Screenshot", "Options", "Run",
    "Attack", "Defense", "Skill", "Item", "Equip", "Auto", "Move", "Flee",
    "Confirm", "Cancel Target",
    "Tactic 1", "Tactic 2", "Tactic 3", "Tactic 4", "Tactic 5"
};

int s_custom[ACTION_COUNT];
bool s_hasCustom[ACTION_COUNT];
int s_wiimoteMode = 0;
bool s_keyboardZoomHold = false;
bool s_swapCamera = false;
bool s_loaded = false;
int s_defaultKeys[ACTION_COUNT];
bool s_haveDefaults = false;
int s_padOverride[noah::bindings::LAYOUT_COUNT][3][noah::bindings::PAD_COUNT];
int s_pendingCustom[ACTION_COUNT];
bool s_pendingHasCustom[ACTION_COUNT];
int s_pendingPad[noah::bindings::LAYOUT_COUNT][3][noah::bindings::PAD_COUNT];
int s_pendingWiimote = 0;
bool s_editing = false;

std::string controlsPath(bool forWrite) {
    std::string p = noah::resolvePath("noah_controls.ini", forWrite);
    return p.empty() ? std::string("noah_controls.ini") : p;
}

int scancodeToVk(SDL_Scancode sc) {
    if (sc >= SDL_SCANCODE_A && sc <= SDL_SCANCODE_Z)
        return 'A' + (sc - SDL_SCANCODE_A);
    if (sc >= SDL_SCANCODE_1 && sc <= SDL_SCANCODE_9)
        return '1' + (sc - SDL_SCANCODE_1);
    if (sc == SDL_SCANCODE_0) return '0';
    if (sc >= SDL_SCANCODE_F1 && sc <= SDL_SCANCODE_F12)
        return 0x70 + (sc - SDL_SCANCODE_F1);
    switch (sc) {
    case SDL_SCANCODE_BACKSPACE: return VK_BACK;
    case SDL_SCANCODE_TAB: return VK_TAB;
    case SDL_SCANCODE_RETURN: return VK_RETURN;
    case SDL_SCANCODE_LSHIFT:
    case SDL_SCANCODE_RSHIFT: return VK_SHIFT;
    case SDL_SCANCODE_LCTRL:
    case SDL_SCANCODE_RCTRL: return VK_CONTROL;
    case SDL_SCANCODE_LALT:
    case SDL_SCANCODE_RALT: return VK_MENU;
    case SDL_SCANCODE_ESCAPE: return VK_ESCAPE;
    case SDL_SCANCODE_SPACE: return VK_SPACE;
    case SDL_SCANCODE_PAGEUP: return VK_PRIOR;
    case SDL_SCANCODE_PAGEDOWN: return VK_NEXT;
    case SDL_SCANCODE_END: return VK_END;
    case SDL_SCANCODE_HOME: return VK_HOME;
    case SDL_SCANCODE_LEFT: return VK_LEFT;
    case SDL_SCANCODE_UP: return VK_UP;
    case SDL_SCANCODE_RIGHT: return VK_RIGHT;
    case SDL_SCANCODE_DOWN: return VK_DOWN;
    case SDL_SCANCODE_PRINTSCREEN: return VK_SNAPSHOT;
    case SDL_SCANCODE_INSERT: return VK_INSERT;
    case SDL_SCANCODE_DELETE: return VK_DELETE;
    default: return 0;
    }
}

const char* vkName(int vk) {
    static char buf[16];
    if (vk >= 'A' && vk <= 'Z') {
        buf[0] = static_cast<char>(vk);
        buf[1] = 0;
        return buf;
    }
    if (vk >= '0' && vk <= '9') {
        buf[0] = static_cast<char>(vk);
        buf[1] = 0;
        return buf;
    }
    if (vk >= 0x70 && vk <= 0x7B) {
        std::snprintf(buf, sizeof(buf), "F%d", vk - 0x70 + 1);
        return buf;
    }
    switch (vk) {
    case VK_BACK: return "Backspace";
    case VK_TAB: return "Tab";
    case VK_RETURN: return "Enter";
    case VK_SHIFT: return "Shift";
    case VK_CONTROL: return "Ctrl";
    case VK_MENU: return "Alt";
    case VK_ESCAPE: return "Esc";
    case VK_SPACE: return "Space";
    case VK_PRIOR: return "Page Up";
    case VK_NEXT: return "Page Down";
    case VK_END: return "End";
    case VK_HOME: return "Home";
    case VK_LEFT: return "Left";
    case VK_UP: return "Up";
    case VK_RIGHT: return "Right";
    case VK_DOWN: return "Down";
    case VK_INSERT: return "Insert";
    case VK_DELETE: return "Delete";
    case 0: return "-";
    default:
        std::snprintf(buf, sizeof(buf), "%d", vk);
        return buf;
    }
}

void writeControls() {
    FILE* f = std::fopen(controlsPath(true).c_str(), "wb");
    if (!f) return;
    std::fprintf(f, "wiimote = %d\n", s_wiimoteMode);
    std::fprintf(f, "keyboard_zoom_hold = %s\n", s_keyboardZoomHold ? "true" : "false");
    std::fprintf(f, "swap_camera = %s\n", s_swapCamera ? "true" : "false");
    for (int i = 0; i < ACTION_COUNT; i++) {
        if (s_hasCustom[i])
            std::fprintf(f, "key_%d = %d\n", i, s_custom[i]);
    }
    for (int l = 0; l < noah::bindings::LAYOUT_COUNT; l++) {
        for (int c = 0; c < 3; c++) {
            for (int i = 0; i < noah::bindings::PAD_COUNT; i++) {
                if (s_padOverride[l][c][i] != -1)
                    std::fprintf(f, "pad_%d_%d_%d = %d\n", l, c, i, s_padOverride[l][c][i]);
            }
        }
    }
    std::fclose(f);
}

int pressedVk(bool* prev) {
    int count = 0;
    const bool* keys = SDL_GetKeyboardState(&count);
    if (!keys) return 0;
    int found = 0;
    for (int sc = 0; sc < count; sc++) {
        bool down = keys[sc];
        if (down && !prev[sc]) {
            int vk = scancodeToVk(static_cast<SDL_Scancode>(sc));
            if (vk) found = vk;
        }
        prev[sc] = down;
    }
    return found;
}

void snapshotKeys(bool* prev) {
    int count = 0;
    const bool* keys = SDL_GetKeyboardState(&count);
    for (int sc = 0; sc < SDL_SCANCODE_COUNT; sc++)
        prev[sc] = keys && sc < count && keys[sc];
}


struct LayoutButton {
    int button;
    const char* name;
    int action; // built-in field action, -1 if unbound
};

int layoutButtons(int layout, LayoutButton* out) {
    int n = 0;
    auto add = [&](int button, const char* name, int action) {
        out[n++] = {button, name, action};
    };
    using namespace noah::bindings;
    if (layout == LAYOUT_SWITCH) {
        add(PAD_SOUTH, "B", ACTION_ACTION0);
        add(PAD_EAST, "A", ACTION_ACTION1);
        add(PAD_WEST, "Y", ACTION_HISTORY);
        add(PAD_NORTH, "X", ACTION_DIARY);
        add(PAD_LEFT_SHOULDER, "L", ACTION_TURN_CCW);
        add(PAD_RIGHT_SHOULDER, "R", ACTION_TURN_CW);
        add(PAD_LEFT_TRIGGER, "ZL", ACTION_ZOOM_OUT);
        add(PAD_RIGHT_TRIGGER, "ZR", ACTION_ZOOM_IN);
        add(PAD_LEFT_STICK, "Left Stick", ACTION_RUN);
        add(PAD_RIGHT_STICK, "Right Stick", ACTION_OVERVIEW);
        add(PAD_START, "+", ACTION_DIARY);
        add(PAD_BACK, "-",  -2 );
        add(PAD_GUIDE, "Home", ACTION_CANCEL);
        add(PAD_MISC1, "Capture", -1);
        add(PAD_LEFT_PADDLE1, "GL", -1);
        add(PAD_RIGHT_PADDLE1, "GR", -1);
    } else if (layout == LAYOUT_PLAYSTATION) {
        add(PAD_SOUTH, "Cross", ACTION_ACTION1);
        add(PAD_EAST, "Circle", ACTION_ACTION0);
        add(PAD_WEST, "Square", ACTION_HISTORY);
        add(PAD_NORTH, "Triangle", ACTION_DIARY);
        add(PAD_LEFT_SHOULDER, "L1", ACTION_TURN_CCW);
        add(PAD_RIGHT_SHOULDER, "R1", ACTION_TURN_CW);
        add(PAD_LEFT_TRIGGER, "L2", ACTION_ZOOM_OUT);
        add(PAD_RIGHT_TRIGGER, "R2", ACTION_ZOOM_IN);
        add(PAD_LEFT_STICK, "L3", ACTION_RUN);
        add(PAD_RIGHT_STICK, "R3", ACTION_OVERVIEW);
        add(PAD_START, "Options", ACTION_DIARY);
        add(PAD_BACK, "Share",  -2 );
        add(PAD_GUIDE, "PS", ACTION_CANCEL);
    } else if (layout == LAYOUT_CLASSIC) {
        add(PAD_SOUTH, "b", ACTION_ACTION0);
        add(PAD_EAST, "a", ACTION_ACTION1);
        add(PAD_WEST, "y", ACTION_HISTORY);
        add(PAD_NORTH, "x", ACTION_DIARY);
        add(PAD_LEFT_SHOULDER, "L", ACTION_TURN_CCW);
        add(PAD_RIGHT_SHOULDER, "R", ACTION_TURN_CW);
        add(PAD_LEFT_TRIGGER, "ZL", ACTION_ZOOM_OUT);
        add(PAD_RIGHT_TRIGGER, "ZR", ACTION_ZOOM_IN);
        add(PAD_START, "+", ACTION_DIARY);
        add(PAD_BACK, "-",  -2 );
        add(PAD_GUIDE, "Home", ACTION_CANCEL);
    } else if (layout == LAYOUT_WIIMOTE_NUNCHUK) {
        add(PAD_SOUTH, "B", ACTION_ACTION0);
        add(PAD_EAST, "A", ACTION_ACTION1);
        add(PAD_WEST, "1", ACTION_ACTION1);
        add(PAD_NORTH, "2", ACTION_HISTORY);
        add(PAD_LEFT_SHOULDER, "C", ACTION_LEAVE_TARGET);
        add(PAD_LEFT_TRIGGER, "Z", ACTION_ACTION1);
        add(PAD_START, "+", ACTION_DIARY);
        add(PAD_BACK, "-",  -2 );
        add(PAD_GUIDE, "Home", ACTION_CANCEL);
    } else if (layout == LAYOUT_WIIMOTE_SIDEWAYS) {
        add(PAD_WEST, "1", ACTION_ACTION0);
        add(PAD_NORTH, "2", ACTION_ACTION1);
        add(PAD_EAST, "A", ACTION_ZOOM_OUT);
        add(PAD_SOUTH, "B", ACTION_ZOOM_IN);
        add(PAD_START, "+", ACTION_DIARY);
        add(PAD_BACK, "-",  -2 );
        add(PAD_GUIDE, "Home", ACTION_CANCEL);
    } else if (layout == LAYOUT_WIIMOTE_POINTER || layout == LAYOUT_WIIMOTE_AUTO) {
        add(PAD_SOUTH, "B", ACTION_ACTION0);
        add(PAD_EAST, "A", ACTION_ACTION1);
        add(PAD_WEST, "1", ACTION_ACTION1);
        add(PAD_NORTH, "2", ACTION_HISTORY);
        add(PAD_START, "+", ACTION_DIARY);
        add(PAD_BACK, "-",  -2 );
        add(PAD_GUIDE, "Home", ACTION_CANCEL);
    } else {
        add(PAD_SOUTH, "A", ACTION_ACTION1);
        add(PAD_EAST, "B", ACTION_ACTION0);
        add(PAD_WEST, "X", ACTION_HISTORY);
        add(PAD_NORTH, "Y", ACTION_DIARY);
        add(PAD_LEFT_SHOULDER, "LB", ACTION_TURN_CCW);
        add(PAD_RIGHT_SHOULDER, "RB", ACTION_TURN_CW);
        add(PAD_LEFT_TRIGGER, "LT", ACTION_ZOOM_OUT);
        add(PAD_RIGHT_TRIGGER, "RT", ACTION_ZOOM_IN);
        add(PAD_LEFT_STICK, "Left Stick", ACTION_RUN);
        add(PAD_RIGHT_STICK, "Right Stick", ACTION_OVERVIEW);
        add(PAD_START, "Menu", ACTION_DIARY);
        add(PAD_BACK, "View",  -2 );
        add(PAD_GUIDE, "Xbox", ACTION_CANCEL);
        add(PAD_MISC1, "Share", -1);
        add(PAD_RIGHT_PADDLE1, "P1", -1);
        add(PAD_LEFT_PADDLE1, "P3", -1);
        add(PAD_RIGHT_PADDLE2, "P2", -1);
        add(PAD_LEFT_PADDLE2, "P4", -1);
    }
    return n;
}

const char* layoutTitle(int layout) {
    using namespace noah::bindings;
    switch (layout) {
    case LAYOUT_SWITCH: return "Switch";
    case LAYOUT_PLAYSTATION: return "PlayStation";
    case LAYOUT_XBOX: return "Xbox";
    case LAYOUT_WIIMOTE_NUNCHUK: return "Wiimote + Nunchuk";
    case LAYOUT_WIIMOTE_POINTER: return "Wiimote";
    case LAYOUT_WIIMOTE_AUTO: return "Wiimote Auto";
    case LAYOUT_WIIMOTE_SIDEWAYS: return "Wiimote Sideways";
    case LAYOUT_CLASSIC: return "Classic Controller";
    default: return "Controller";
    }
}

int detectedLayouts(int* layouts) {
    int count = 0;
    int pads = PadConnectedCount();
    bool classic = PadClassicAttached();
    bool sawClassic = false;
    for (int i = 0; i < pads; i++) {
        int layout = 0;
        if (!PadLayoutOfConnected(i, &layout)) continue;
        if (classic && (layout == noah::bindings::LAYOUT_WIIMOTE_POINTER ||
                        layout == noah::bindings::LAYOUT_WIIMOTE_AUTO ||
                        layout == noah::bindings::LAYOUT_WIIMOTE_SIDEWAYS))
            continue;
        if (layout == noah::bindings::LAYOUT_CLASSIC) sawClassic = true;
        bool seen = false;
        for (int j = 0; j < count; j++)
            if (layouts[j] == layout) seen = true;
        if (!seen) layouts[count++] = layout;
    }
    if (classic && !sawClassic)
        layouts[count++] = noah::bindings::LAYOUT_CLASSIC;
    return count;
}

} // namespace

namespace noah::bindings {

void load() {
    std::memset(s_hasCustom, 0, sizeof(s_hasCustom));
    for (int l = 0; l < noah::bindings::LAYOUT_COUNT; l++)
        for (int c = 0; c < 3; c++)
            for (int i = 0; i < noah::bindings::PAD_COUNT; i++)
                s_padOverride[l][c][i] = -1;
    FILE* f = std::fopen(controlsPath(false).c_str(), "rb");
    s_loaded = true;
    if (!f) return;
    char line[128];
    while (std::fgets(line, sizeof(line), f)) {
        int n = 0;
        char val[32] {};
        if (std::sscanf(line, "wiimote = %d", &n) == 1) {
            if (n >= 0 && n <= 2) s_wiimoteMode = n;
        } else if (std::sscanf(line, "keyboard_zoom_hold = %31s", val) == 1) {
            s_keyboardZoomHold = std::strcmp(val, "true") == 0 || std::strcmp(val, "1") == 0;
        } else if (std::sscanf(line, "swap_camera = %31s", val) == 1) {
            s_swapCamera = std::strcmp(val, "true") == 0 || std::strcmp(val, "1") == 0;
        } else if (std::strncmp(line, "pad_", 4) == 0) {
            int layout = -1, context = -1, button = -1, action = -1;
            if (std::sscanf(line, "pad_%d_%d_%d = %d", &layout, &context, &button, &action) == 4 &&
                layout >= 0 && layout < noah::bindings::LAYOUT_COUNT &&
                context >= 0 && context < 3 &&
                button >= 0 && button < noah::bindings::PAD_COUNT && action >= -3 && action < ACTION_COUNT) {
                s_padOverride[layout][context][button] = action;
            } else if (std::sscanf(line, "pad_%d_%d = %d", &layout, &button, &action) == 3 &&
                layout >= 0 && layout < noah::bindings::LAYOUT_COUNT &&
                button >= 0 && button < noah::bindings::PAD_COUNT && action >= -3 && action < ACTION_COUNT) {
                for (int c = 0; c < 3; c++)
                    s_padOverride[layout][c][button] = action;
            }
        } else if (std::sscanf(line, "key_%d = %d", &n, &n) == 2) {
            int action = -1, vk = 0;
            if (std::sscanf(line, "key_%d = %d", &action, &vk) == 2 &&
                action >= 0 && action < ACTION_COUNT) {
                s_custom[action] = vk;
                s_hasCustom[action] = true;
            }
        }
    }
    std::fclose(f);
    applyKeyboard();
}

void save() {
    writeControls();
}

void captureKeyboardDefaults() {
    for (int i = 0; i < ACTION_COUNT; i++)
        s_defaultKeys[i] = ActionKey(i);
    s_haveDefaults = true;
}

void applyKeyboard() {
    if (!s_loaded) return;
    for (int i = 0; i < ACTION_COUNT; i++) {
        if (s_hasCustom[i])
            BindAction(i, s_custom[i]);
    }
}

void noteSchemeChanged() {
    for (int i = 0; i < 10; i++)
        s_hasCustom[i] = false;
    writeControls();
    if (s_editing) {
        for (int i = 0; i < 10; i++)
            s_pendingHasCustom[i] = false;
        for (int i = 0; i < ACTION_COUNT; i++) {
            if (!s_pendingHasCustom[i])
                s_pendingCustom[i] = s_haveDefaults ? s_defaultKeys[i] : ActionKey(i);
        }
    }
}

int bindContext() {
    using noah::settings::BackgroundScreen;
    BackgroundScreen screen = noah::settings::backgroundScreen();
    if (screen == BackgroundScreen::Battle) return 2;
    if (noah::settings::isOverlayActive()) return 1;
    switch (screen) {
    case BackgroundScreen::Menu:
    case BackgroundScreen::System:
    case BackgroundScreen::Shop:
    case BackgroundScreen::Quit:
    case BackgroundScreen::TitleMenu:
    case BackgroundScreen::TitleLoad:
    case BackgroundScreen::TitleOptions:
    case BackgroundScreen::TitleQuit:
    case BackgroundScreen::TitleDisc:
    case BackgroundScreen::Logo:
        return 1;
    default:
        return 0;
    }
}

int padOverrideIn(int layout, int context, int button) {
    if (layout < 0 || layout >= LAYOUT_COUNT) return -1;
    if (context < 0 || context >= 3) return -1;
    if (button < 0 || button >= PAD_COUNT) return -1;
    return s_padOverride[layout][context][button];
}

int menuPadOverride(int layout, int context, int button) {
    if (layout < 0 || layout >= noah::bindings::LAYOUT_COUNT) return -1;
    if (context < 0 || context >= 3) return -1;
    if (button < 0 || button >= noah::bindings::PAD_COUNT) return -1;
    if (s_editing) return s_pendingPad[layout][context][button];
    return s_padOverride[layout][context][button];
}

void setPadOverrideIn(int layout, int context, int button, int action) {
    if (layout < 0 || layout >= LAYOUT_COUNT) return;
    if (context < 0 || context >= 3) return;
    if (button < 0 || button >= PAD_COUNT) return;
    if (s_editing) {
        s_pendingPad[layout][context][button] = action;
        return;
    }
    s_padOverride[layout][context][button] = action;
    writeControls();
}

int padOverride(int layout, int button) {
    return padOverrideIn(layout, bindContext(), button);
}

void setPadOverride(int layout, int button, int action) {
    setPadOverrideIn(layout, bindContext(), button, action);
}

const char* padButtonName(int button) {
    static const char* names[noah::bindings::PAD_COUNT] = {
        "Bottom", "Right", "Left", "Top",
        "L", "R", "ZL", "ZR",
        "Left Stick", "Right Stick",
        "Start", "Select", "Home",
        "C", "GL", "GR", "Paddle 4", "Paddle 3"
    };
    if (button < 0 || button >= noah::bindings::PAD_COUNT) return "";
    return names[button];
}

int wiimoteMode() { return s_wiimoteMode; }
void setWiimoteMode(int mode) {
    if (mode < 0 || mode > 2) return;
    s_wiimoteMode = mode;
    writeControls();
}
bool keyboardZoomHold() { return s_keyboardZoomHold; }
bool swapCameraControls() { return s_swapCamera; }

bool dpadCameraLayout(int layout) {
    return layout == noah::bindings::LAYOUT_WIIMOTE_NUNCHUK ||
           layout == noah::bindings::LAYOUT_WIIMOTE_POINTER;
}

int contextualDefault(int layout, int context, const LayoutButton& button) {
    int action = button.action;
    bool dpad = button.button == noah::bindings::PAD_DPAD_UP ||
                button.button == noah::bindings::PAD_DPAD_DOWN ||
                button.button == noah::bindings::PAD_DPAD_LEFT ||
                button.button == noah::bindings::PAD_DPAD_RIGHT;
    if (dpad && context != 1 && dpadCameraLayout(layout)) {
        if (button.button == noah::bindings::PAD_DPAD_UP) return ACTION_ZOOM_IN;
        if (button.button == noah::bindings::PAD_DPAD_DOWN) return ACTION_ZOOM_OUT;
        if (button.button == noah::bindings::PAD_DPAD_LEFT) return ACTION_TURN_CCW;
        if (button.button == noah::bindings::PAD_DPAD_RIGHT) return ACTION_TURN_CW;
    }
    if (context == 2) {
        if (action == ACTION_ACTION1) return ACTION_CONFIRM;
        if (action == ACTION_ACTION0 &&
            layout != noah::bindings::LAYOUT_WIIMOTE_NUNCHUK &&
            layout != noah::bindings::LAYOUT_WIIMOTE_POINTER &&
            layout != noah::bindings::LAYOUT_WIIMOTE_AUTO)
            return ACTION_LEAVE_TARGET;
    } else if (context == 1) {
        if (action == ACTION_ACTION1) return ACTION_CONFIRM;
    }
    return action;
}

int effectivePadAction(int layout, int context, const LayoutButton& button) {
    int ov = menuPadOverride(layout, context, button.button);
    if (ov != -1) return ov;
    return contextualDefault(layout, context, button);
}

int livePadAction(int layout, int context, const LayoutButton& button) {
    int ov = noah::bindings::padOverrideIn(layout, context, button.button);
    if (ov != -1) return ov;
    return contextualDefault(layout, context, button);
}

int acceptAction(int context) {
    return context == 0 ? ACTION_ACTION1 : ACTION_CONFIRM;
}

bool bareWiimoteLayout(int layout) {
    return layout == noah::bindings::LAYOUT_WIIMOTE_POINTER ||
           layout == noah::bindings::LAYOUT_WIIMOTE_AUTO ||
           layout == noah::bindings::LAYOUT_WIIMOTE_SIDEWAYS;
}

const char* wiimoteModeName(int mode) {
    if (mode == 1) return "Upright";
    if (mode == 2) return "Sideways";
    return "Pointer";
}

void bindActionToButton(int layout, int context, int action, int button, const LayoutButton* buttons, int buttonCount) {
    int accept = acceptAction(context);
    int pressedIndex = -1;
    int acceptCount = 0;
    int old = -1;
    for (int i = 0; i < buttonCount; i++) {
        int current = effectivePadAction(layout, context, buttons[i]);
        if (current == accept) acceptCount++;
        if (buttons[i].button == button) {
            pressedIndex = i;
            old = current;
        }
    }
    bool losesAccept = pressedIndex >= 0 && old == accept && action != accept && acceptCount == 1;
    int replacement = -1;
    if (losesAccept) {
        for (int i = 0; i < buttonCount; i++) {
            if (buttons[i].button == button) continue;
            if (effectivePadAction(layout, context, buttons[i]) == action) {
                replacement = buttons[i].button;
                break;
            }
        }
        if (replacement < 0) return;
    }
    for (int i = 0; i < buttonCount; i++) {
        if (buttons[i].button == button) continue;
        if (effectivePadAction(layout, context, buttons[i]) == action)
            noah::bindings::setPadOverrideIn(layout, context, buttons[i].button, -3);
    }
    noah::bindings::setPadOverrideIn(layout, context, button, action);
    if (losesAccept)
        noah::bindings::setPadOverrideIn(layout, context, replacement, accept);
}

void boundButtonNames(int layout, int context, int action, const LayoutButton* buttons, int buttonCount, char* out, int outSize) {
    out[0] = 0;
    int used = 0;
    for (int i = 0; i < buttonCount; i++) {
        if (effectivePadAction(layout, context, buttons[i]) != action) continue;
        const char* name = buttons[i].name;
        int len = (int)std::strlen(name);
        int extra = used ? 2 : 0;
        if (used + extra + len >= outSize) break;
        if (used) {
            out[used++] = ',';
            out[used++] = ' ';
        }
        std::memcpy(out + used, name, len);
        used += len;
        out[used] = 0;
    }
    if (!used) {
        out[0] = '-';
        out[1] = 0;
    }
}

enum RowKind { ROW_ACTION, ROW_MOUSE, ROW_WIIMOTE, ROW_RESET };

struct PageRow {
    int kind;
    int action;
};

int buildRows(int tab, int context, bool wiimoteOptions, PageRow* rows) {
    int n = 0;
    static const int field[] = {
        ACTION_UP, ACTION_LEFT, ACTION_RIGHT, ACTION_DOWN,
        ACTION_ACTION0, ACTION_ACTION1,
        ACTION_TURN_CCW, ACTION_TURN_CW, ACTION_ZOOM_OUT, ACTION_ZOOM_IN,
        ACTION_DIARY, ACTION_COMPASS_NEXT, ACTION_COMPASS_PREV,
        ACTION_OVERVIEW, ACTION_HISTORY, ACTION_SCREENSHOT, ACTION_RUN
    };
    static const int menu[] = {
        ACTION_UP, ACTION_LEFT, ACTION_RIGHT, ACTION_DOWN,
        ACTION_CONFIRM, ACTION_DIARY, ACTION_GAME_MODE,
        ACTION_HISTORY, ACTION_SETTINGS
    };
    static const int battle[] = {
        ACTION_UP, ACTION_LEFT, ACTION_RIGHT, ACTION_DOWN,
        ACTION_CONFIRM, ACTION_LEAVE_TARGET,
        ACTION_TURN_CCW, ACTION_TURN_CW, ACTION_ZOOM_OUT, ACTION_ZOOM_IN,
        ACTION_HISTORY,
        ACTION_BATTLE_ATTACK, ACTION_BATTLE_DEFENSE, ACTION_BATTLE_SKILL, ACTION_BATTLE_ITEM,
        ACTION_BATTLE_EQUIP, ACTION_BATTLE_AUTO, ACTION_BATTLE_MOVE, ACTION_BATTLE_FLEE,
        ACTION_BATTLE_TACTIC1, ACTION_BATTLE_TACTIC2, ACTION_BATTLE_TACTIC3,
        ACTION_BATTLE_TACTIC4, ACTION_BATTLE_TACTIC5
    };
    const int* list = field;
    int count = (int)(sizeof(field) / sizeof(field[0]));
    if (context == 1) {
        list = menu;
        count = (int)(sizeof(menu) / sizeof(menu[0]));
    } else if (context == 2) {
        list = battle;
        count = (int)(sizeof(battle) / sizeof(battle[0]));
    }
    for (int i = 0; i < count; i++)
        rows[n++] = {ROW_ACTION, list[i]};
    if (tab > 0) rows[n++] = {ROW_MOUSE, -2};
    (void)wiimoteOptions;
    return n;
}

struct ControlsUi {
    bool shown = false;
    int tab = 0;
    int context = 0;
    int selected = 0;
    int scroll = 0;
    bool capture = false;
    bool barDrag = false;
    int barGrab = 0;
    int followedSelected = -1;
    int footer = -1;
    bool captureWait = false;
    bool captureKeyHeld[SDL_SCANCODE_COUNT] {};
    bool capturePadHeld[noah::bindings::PAD_COUNT] {};
    bool prev[SDL_SCANCODE_COUNT] {};
    bool padPrev[noah::bindings::PAD_COUNT] {};
    bool guidePrev = false;
    bool navPrev[6] {};
};

ControlsUi s_ui;

const char* shortLayoutTitle(int layout) {
    using namespace noah::bindings;
    switch (layout) {
    case LAYOUT_SWITCH: return "Switch";
    case LAYOUT_PLAYSTATION: return "PlayStation";
    case LAYOUT_XBOX: return "Xbox";
    case LAYOUT_WIIMOTE_NUNCHUK: return "Nunchuk";
    case LAYOUT_WIIMOTE_POINTER: return "Wiimote";
    case LAYOUT_WIIMOTE_AUTO: return "Wiimote";
    case LAYOUT_WIIMOTE_SIDEWAYS: return "Wiimote";
    case LAYOUT_CLASSIC: return "Classic";
    default: return "Controller";
    }
}

int deviceTextY() { return g_uiTop + 0x32; }
int sectionTextY() { return g_uiTop + 0x4a; }

int listTop() {
    return g_uiTop + 0x64;
}

void layoutTextTabs(const char* const* labels, int count, int rightLimit, int* xs, int* ws) {
    int widths[LAYOUT_COUNT + 1];
    int total = 0;
    for (int i = 0; i < count; i++) {
        widths[i] = GetStringWidth(labels[i]);
        total += widths[i];
    }
    int gap = 18;
    int start = g_uiLeft + 0xa0;
    if (count > 1 && total + gap * (count - 1) > rightLimit - start)
        gap = (rightLimit - start - total) / (count - 1);
    if (gap < 6) gap = 6;
    int x = start;
    for (int i = 0; i < count; i++) {
        xs[i] = x;
        ws[i] = widths[i];
        x += widths[i] + gap;
    }
}

int textTabAt(int mx, int my, int y, const int* xs, const int* ws, int count) {
    if (my < y - 3 || my > y + 15) return -1;
    for (int i = 0; i < count; i++) {
        if (mx >= xs[i] - 4 && mx < xs[i] + ws[i] + 4) return i;
    }
    return -1;
}

void drawTextTabs(CRC* rc, int y, const char* const* labels, const int* xs, const int* ws,
                  int count, int selected) {
    for (int i = 0; i < count; i++) {
        bool sel = i == selected;
        if (sel) {
            RECT hi{xs[i] - 3, y - 1, xs[i] + ws[i] + 3, y + 15};
            rc->FillRect(&hi, 0x2E956D36u, 0x1E956D36u);
        }
        rc->DrawString(xs[i], y, labels[i], 0, sel ? 0x4A : 0x95, sel ? 0x22 : 0x6D, sel ? 0x0A : 0x36);
    }
}

int visibleRows() {
    int bottom = g_uiTop + 0x1c4;
    int n = (bottom - listTop()) / 18 - 8;
    return n < 4 ? 4 : n;
}

int listBottom() { return listTop() + visibleRows() * 18; }

int controlsSectionRowY() { return sectionTextY(); }

int controlsSectionTabsRight() {
    const char* sectionLabels[3] = {"Field", "Menu", "Battle"};
    int sectionX[3];
    int sectionW[3];
    layoutTextTabs(sectionLabels, 3, g_uiLeft + 0xa0 + 230, sectionX, sectionW);
    return sectionX[2] + sectionW[2];
}

int wiimoteLayoutForMode(int mode) {
    if (mode == 1) return noah::bindings::LAYOUT_WIIMOTE_AUTO;
    if (mode == 2) return noah::bindings::LAYOUT_WIIMOTE_SIDEWAYS;
    return noah::bindings::LAYOUT_WIIMOTE_POINTER;
}

int editLayoutOf(int liveLayout) {
    if (!s_editing || !bareWiimoteLayout(liveLayout)) return liveLayout;
    return wiimoteLayoutForMode(s_pendingWiimote);
}

void beginEdit() {
    for (int i = 0; i < ACTION_COUNT; i++) {
        s_pendingHasCustom[i] = s_hasCustom[i];
        s_pendingCustom[i] = s_hasCustom[i] ? s_custom[i] : (s_haveDefaults ? s_defaultKeys[i] : ActionKey(i));
    }
    for (int l = 0; l < noah::bindings::LAYOUT_COUNT; l++)
        for (int c = 0; c < 3; c++)
            for (int i = 0; i < noah::bindings::PAD_COUNT; i++)
                s_pendingPad[l][c][i] = s_padOverride[l][c][i];
    s_pendingWiimote = s_wiimoteMode;
    s_editing = true;
    s_ui.footer = -1;
}

void applyEdit() {
    if (!s_editing) return;
    for (int i = 0; i < ACTION_COUNT; i++) {
        s_hasCustom[i] = s_pendingHasCustom[i];
        s_custom[i] = s_pendingCustom[i];
        if (s_hasCustom[i]) BindAction(i, s_custom[i]);
        else if (s_haveDefaults) BindAction(i, s_defaultKeys[i]);
    }
    for (int l = 0; l < noah::bindings::LAYOUT_COUNT; l++)
        for (int c = 0; c < 3; c++)
            for (int i = 0; i < noah::bindings::PAD_COUNT; i++)
                s_padOverride[l][c][i] = s_pendingPad[l][c][i];
    s_wiimoteMode = s_pendingWiimote;
    writeControls();
}

void resetEdit() {
    if (!s_editing) return;
    beginEdit();
}

void resetEditDefaults(int tab, int context, int editLayout) {
    if (!s_editing) return;
    if (tab == 0) {
        for (int i = 0; i < ACTION_COUNT; i++) {
            s_pendingHasCustom[i] = false;
            if (s_haveDefaults) s_pendingCustom[i] = s_defaultKeys[i];
        }
        return;
    }
    if (editLayout < 0) return;
    for (int i = 0; i < noah::bindings::PAD_COUNT; i++)
        s_pendingPad[editLayout][context][i] = -1;
    if (bareWiimoteLayout(editLayout))
        s_pendingWiimote = 0;
}

int shownKeyboardKey(int action) {
    if (s_editing) {
        if (s_pendingHasCustom[action]) return s_pendingCustom[action];
        if (s_haveDefaults) return s_defaultKeys[action];
    }
    return ActionKey(action);
}

enum { FOOT_SCHEME = 0, FOOT_RESET = 1, FOOT_DEFAULT = 2, FOOT_APPLY = 3 };

int footerItems(bool wiimoteOptions, int* items) {
    int n = 0;
    items[n++] = FOOT_RESET;
    items[n++] = FOOT_DEFAULT;
    items[n++] = FOOT_APPLY;
    if (wiimoteOptions) items[n++] = FOOT_SCHEME;
    return n;
}

int footerButtonY() {
    return listBottom() + 6;
}
int footerSchemeY() { return footerButtonY() + 22; }

int deskBoxLeft() { return g_uiLeft + 0x9a + 287; }

int footerButtonX(int item) {
    int px = g_uiLeft + 0xa0;
    if (item == FOOT_RESET) return px + 8;
    if (item == FOOT_DEFAULT) return px + 90;
    return px + 250;
}

const char* footerLabel(int item) {
    if (item == FOOT_RESET) return "Reset";
    if (item == FOOT_DEFAULT) return "Reset to Default";
    if (item == FOOT_APPLY) return "Apply";
    return "Wiimote Orientation";
}

int currentRowCount() {
    int layouts[LAYOUT_COUNT];
    int layoutCount = detectedLayouts(layouts);
    int layout = -1;
    if (s_ui.tab > 0 && s_ui.tab - 1 < layoutCount) layout = layouts[s_ui.tab - 1];
    PageRow pageRows[ACTION_COUNT + 8];
    return buildRows(s_ui.tab, s_ui.context, s_ui.tab > 0 && bareWiimoteLayout(layout), pageRows);
}

int maxScroll(int rows) {
    int extra = rows - visibleRows();
    return extra > 0 ? extra : 0;
}

int barX() { return g_uiLeft + 600; }

void barGeometry(int& trackTop, int& trackBottom, int& thumbY, int rows) {
    int top = listTop();
    int height = visibleRows() * 18;
    trackTop = top + 20;
    trackBottom = top + height - 20;
    int travel = trackBottom - trackTop - 20;
    if (travel < 1) travel = 1;
    int limit = maxScroll(rows);
    thumbY = trackTop;
    if (limit > 0) thumbY = trackTop + travel * s_ui.scroll / limit;
}

bool onScrollBar(int mx, int my, int rows) {
    if (maxScroll(rows) <= 0) return false;
    int trackTop, trackBottom, thumbY;
    barGeometry(trackTop, trackBottom, thumbY, rows);
    int x = barX();
    return mx >= x - 10 && mx <= x + 10 && my >= trackTop - 20 && my <= trackBottom + 20;
}

void scrollByBar(int mx, int my, int rows, bool pressed) {
    int limit = maxScroll(rows);
    if (limit <= 0) {
        s_ui.barDrag = false;
        s_ui.scroll = 0;
        return;
    }
    int trackTop, trackBottom, thumbY;
    barGeometry(trackTop, trackBottom, thumbY, rows);
    int travel = trackBottom - trackTop - 20;
    if (travel < 1) travel = 1;
    if (!g_mouse.m_down[0]) s_ui.barDrag = false;
    if (pressed && onScrollBar(mx, my, rows)) {
        if (my < trackTop) s_ui.scroll--;
        else if (my > trackBottom) s_ui.scroll++;
        else if (my >= thumbY && my <= thumbY + 20) {
            s_ui.barDrag = true;
            s_ui.barGrab = my - thumbY;
        } else if (my >= trackTop && my <= trackBottom) {
            s_ui.barDrag = true;
            s_ui.barGrab = 10;
        }
    }
    if (s_ui.barDrag) {
        int pos = my - s_ui.barGrab - trackTop;
        if (pos < 0) pos = 0;
        if (pos > travel) pos = travel;
        s_ui.scroll = pos * limit / travel;
    }
    if (s_ui.scroll < 0) s_ui.scroll = 0;
    if (s_ui.scroll > limit) s_ui.scroll = limit;
}

void drawScrollBar(CRC* rc, int rows) {
    int limit = maxScroll(rows);
    if (limit <= 0) return;
    int trackTop, trackBottom, thumbY;
    barGeometry(trackTop, trackBottom, thumbY, rows);
    int x = barX();
    int mx = g_mouse.GetX();
    int my = g_mouse.GetY();
    int upMotion = 0, downMotion = 0, thumbMotion = 0;
    bool onX = mx >= x - 10 && mx <= x + 10;
    if (s_ui.barDrag) {
        upMotion = downMotion = thumbMotion = 2;
    } else if (onX) {
        if (my >= trackTop - 20 && my < trackTop) upMotion = 1;
        else if (my > trackBottom && my <= trackBottom + 20) downMotion = 1;
        else if (my >= thumbY && my <= thumbY + 20) thumbMotion = 1;
    }
    CActRes* act = (CActRes*)GetResMgr()->Get("system\\widget.act");
    CSprRes* spr = (CSprRes*)GetResMgr()->Get("system\\widget.spr");
    for (int ty = trackTop; ty < trackBottom; ty += 20)
        rc->DrawAct(x, ty, act, spr, 1, 0, 1.0f, 0, -1, 1);
    rc->DrawAct(x, trackTop, act, spr, 2, upMotion, 1.0f, 0, -1, 1);
    rc->DrawAct(x, trackBottom, act, spr, 0, downMotion, 1.0f, 0, -1, 1);
    rc->DrawAct(x, thumbY, act, spr, 3, thumbMotion, 1.0f, 0, -1, 1);
}

void collectButtons(int layout, int presentLayout, LayoutButton* buttons, int& buttonCount) {
    buttonCount = 0;
    if (layout < 0) return;
    if (presentLayout < 0) presentLayout = layout;
    LayoutButton all[PAD_COUNT];
    int allCount = layoutButtons(layout, all);
    for (int i = 0; i < allCount; i++) {
        if (all[i].button == PAD_GUIDE) continue;
        if (PadLayoutHasButton(presentLayout, all[i].button) ||
            all[i].button == PAD_LEFT_TRIGGER || all[i].button == PAD_RIGHT_TRIGGER)
            buttons[buttonCount++] = all[i];
    }
    const int dpad[4] = {PAD_DPAD_UP, PAD_DPAD_LEFT, PAD_DPAD_RIGHT, PAD_DPAD_DOWN};
    const char* dpadName[4] = {"D-Pad Up", "D-Pad Left", "D-Pad Right", "D-Pad Down"};
    const int dpadAction[4] = {ACTION_UP, ACTION_LEFT, ACTION_RIGHT, ACTION_DOWN};
    for (int i = 0; i < 4; i++) {
        if (!PadLayoutHasButton(presentLayout, dpad[i])) continue;
        buttons[buttonCount++] = {dpad[i], dpadName[i], dpadAction[i]};
    }
}

void beginCapture(int liveLayout) {
    s_ui.capture = true;
    s_ui.captureWait = true;
    snapshotKeys(s_ui.captureKeyHeld);
    for (int i = 0; i < noah::bindings::PAD_COUNT; i++)
        s_ui.capturePadHeld[i] = liveLayout >= 0 && PadLayoutButtonDown(liveLayout, i);
    snapshotKeys(s_ui.prev);
    for (int i = 0; i < noah::bindings::PAD_COUNT; i++)
        s_ui.padPrev[i] = s_ui.capturePadHeld[i];
}

void activateRow(PageRow current, int layout, LayoutButton* buttons, int buttonCount) {
    if (current.kind == ROW_ACTION || current.kind == ROW_MOUSE)
        beginCapture(layout);
    (void)buttons;
    (void)buttonCount;
}

bool captureStillHeld(int liveLayout) {
    int count = 0;
    const bool* keys = SDL_GetKeyboardState(&count);
    for (int sc = 0; keys && sc < count && sc < SDL_SCANCODE_COUNT; sc++) {
        if (s_ui.captureKeyHeld[sc] && keys[sc]) return true;
    }
    if (liveLayout >= 0) {
        for (int i = 0; i < noah::bindings::PAD_COUNT; i++) {
            if (s_ui.capturePadHeld[i] && PadLayoutButtonDown(liveLayout, i)) return true;
        }
    }
    return false;
}

void clearCapturedBind(PageRow current, int layout, const LayoutButton* buttons, int buttonCount) {
    int action = current.kind == ROW_MOUSE ? -2 : current.action;
    if (s_ui.tab == 0) {
        if (current.kind == ROW_ACTION) {
            s_pendingCustom[current.action] = 0;
            s_pendingHasCustom[current.action] = true;
        }
    } else if (layout >= 0) {
        int accept = acceptAction(s_ui.context);
        int acceptCount = 0;
        for (int i = 0; i < buttonCount; i++) {
            if (effectivePadAction(layout, s_ui.context, buttons[i]) == accept) acceptCount++;
        }
        if (action == accept && acceptCount <= 1) return;
        for (int i = 0; i < buttonCount; i++) {
            if (effectivePadAction(layout, s_ui.context, buttons[i]) == action)
                noah::bindings::setPadOverrideIn(layout, s_ui.context, buttons[i].button, -3);
        }
    }
    s_ui.capture = false;
    s_ui.captureWait = false;
}

void bindPopupRect(int& x, int& y, int& w, int& h) {
    // Drawn frame: left x-21, right x+181, top y-20, bottom y+62.
    w = 202;
    h = 82;
    x = g_uiLeft + 0x9a + (476 - 200) / 2;
    y = g_uiTop + 0x26 + 140;
}

int bindPopupButtonAt(int mx, int my) {
    int x, y, w, h;
    bindPopupRect(x, y, w, h);
    int by = y + 30;
    if (my < by - 2 || my > by + 16) return -1;
    int clearW = GetStringWidth("Clear");
    int cancelW = GetStringWidth("Cancel");
    int center = x + 80;
    int shift = (cancelW - clearW) / 2;
    int clearX = center - 16 - clearW - shift;
    int cancelX = center + 16 - shift;
    if (mx >= clearX - 4 && mx <= clearX + clearW + 4) return 0;
    if (mx >= cancelX - 4 && mx <= cancelX + cancelW + 4) return 1;
    return -1;
}

int translateDpad(int pressed, int liveLayout, int editLayout) {
    using namespace noah::bindings;
    bool dpad = pressed == PAD_DPAD_UP || pressed == PAD_DPAD_DOWN ||
                pressed == PAD_DPAD_LEFT || pressed == PAD_DPAD_RIGHT;
    if (!dpad || liveLayout == editLayout) return pressed;
    bool liveSide = liveLayout == LAYOUT_WIIMOTE_SIDEWAYS;
    bool editSide = editLayout == LAYOUT_WIIMOTE_SIDEWAYS;
    if (liveSide == editSide) return pressed;
    int up = PAD_DPAD_UP, down = PAD_DPAD_DOWN, left = PAD_DPAD_LEFT, right = PAD_DPAD_RIGHT;
    int physical = pressed;
    if (liveSide) {
        if (WiimoteSideSign() > 0) {
            if (pressed == up) physical = left;
            else if (pressed == right) physical = up;
            else if (pressed == down) physical = right;
            else physical = down;
        } else {
            if (pressed == up) physical = right;
            else if (pressed == right) physical = down;
            else if (pressed == down) physical = left;
            else physical = up;
        }
    }
    if (!editSide) return physical;
    if (WiimoteSideSign() > 0) {
        if (physical == left) return up;
        if (physical == up) return right;
        if (physical == right) return down;
        return left;
    }
    if (physical == right) return up;
    if (physical == down) return right;
    if (physical == left) return down;
    return left;
}

void clampScroll(int rows, bool followSelection) {
    int visible = visibleRows();
    if (s_ui.selected < 0) s_ui.selected = 0;
    if (s_ui.selected >= rows) s_ui.selected = rows - 1;
    if (followSelection) {
        if (s_ui.selected < s_ui.scroll) s_ui.scroll = s_ui.selected;
        if (s_ui.selected >= s_ui.scroll + visible) s_ui.scroll = s_ui.selected - visible + 1;
    }
    int limit = rows - visible;
    if (limit < 0) limit = 0;
    if (s_ui.scroll > limit) s_ui.scroll = limit;
    if (s_ui.scroll < 0) s_ui.scroll = 0;
}

} // namespace

namespace noah::bindings {

void showControlsPanel(bool show) {
    if (show && !s_ui.shown) {
        s_ui.capture = false;
        snapshotKeys(s_ui.prev);
        beginEdit();
    }
    if (!show) {
        s_ui.capture = false;
        s_editing = false;
        s_ui.footer = -1;
    }
    s_ui.shown = show;
}

bool controlsPanelShown() { return s_ui.shown; }

int controlsDeviceTab() { return s_ui.tab; }

void updateControlsPanel() {
    if (!s_ui.shown) return;

    int layouts[LAYOUT_COUNT];
    int layoutCount = detectedLayouts(layouts);
    int tabs = 1 + layoutCount;
    if (s_ui.tab >= tabs) s_ui.tab = 0;

    LayoutButton buttons[PAD_COUNT];
    int buttonCount = 0;
    int liveLayout = -1;
    if (s_ui.tab > 0) liveLayout = layouts[s_ui.tab - 1];
    int layout = editLayoutOf(liveLayout);
    if (s_ui.tab > 0) collectButtons(layout, liveLayout, buttons, buttonCount);
    bool wiimoteOptions = s_ui.tab > 0 && bareWiimoteLayout(liveLayout);
    PageRow pageRows[ACTION_COUNT + 8];
    int rows = buildRows(s_ui.tab, s_ui.context, wiimoteOptions, pageRows);
    if (s_ui.selected >= rows) s_ui.selected = rows - 1;

    int key = pressedVk(s_ui.prev);
    bool keyboardKey = key != 0;
    bool navNow[6] = {};
    int pads = 0;
    SDL_JoystickID* ids = SDL_GetGamepads(&pads);
    if (ids) {
        for (int i = 0; i < pads; i++) {
            SDL_Gamepad* pad = SDL_GetGamepadFromID(ids[i]);
            if (!pad) continue;
            navNow[0] |= SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_UP);
            navNow[1] |= SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_DOWN);
            navNow[2] |= SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_LEFT);
            navNow[3] |= SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
            navNow[4] |= SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_SOUTH) ||
                         SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_EAST);
            navNow[5] |= SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_START);
            Sint16 ly = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTY);
            Sint16 lx = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTX);
            if (ly < -16000) navNow[0] = true;
            if (ly > 16000) navNow[1] = true;
            if (lx < -16000) navNow[2] = true;
            if (lx > 16000) navNow[3] = true;
        }
        SDL_free(ids);
    }
    auto edge = [&](int i) {
        bool hit = navNow[i] && !s_ui.navPrev[i];
        s_ui.navPrev[i] = navNow[i];
        return hit;
    };

    bool padDown[PAD_COUNT] {};
    if (layout >= 0) {
        for (int i = 0; i < buttonCount; i++)
            padDown[buttons[i].button] = PadLayoutButtonDown(liveLayout, buttons[i].button);
    }
    bool guideDown = liveLayout >= 0 && PadLayoutButtonDown(liveLayout, PAD_GUIDE);
    bool guideEdge = guideDown && !s_ui.guidePrev;
    s_ui.guidePrev = guideDown;

    bool layoutAccept = false;
    if (layout >= 0) {
        int accept = acceptAction(s_ui.context);
        for (int i = 0; i < buttonCount; i++) {
            int b = buttons[i].button;
            if (!(padDown[b] && !s_ui.padPrev[b])) continue;
            if (livePadAction(liveLayout, s_ui.context, buttons[i]) == accept)
                layoutAccept = true;
        }
    }

    PageRow current = pageRows[s_ui.selected];
    if (s_ui.capture) {
        if (s_ui.captureWait && !captureStillHeld(liveLayout))
            s_ui.captureWait = false;
        bool clearKey = key == VK_BACK || key == VK_DELETE;
        if (key == VK_ESCAPE || guideEdge) {
            s_ui.capture = false;
            s_ui.captureWait = false;
        } else if (clearKey) {
            clearCapturedBind(current, layout, buttons, buttonCount);
        } else if (!s_ui.captureWait && s_ui.tab > 0) {
            int pressed = -1;
            for (int i = 0; i < buttonCount; i++) {
                int b = buttons[i].button;
                if (padDown[b] && !s_ui.padPrev[b]) pressed = b;
            }
            if (pressed >= 0) {
                pressed = translateDpad(pressed, liveLayout, layout);
                int action = current.kind == ROW_MOUSE ? -2 : current.action;
                bindActionToButton(layout, s_ui.context, action, pressed, buttons, buttonCount);
                s_ui.capture = false;
            }
        } else if (!s_ui.captureWait && key && current.kind == ROW_ACTION) {
            s_pendingCustom[current.action] = key;
            s_pendingHasCustom[current.action] = true;
            s_ui.capture = false;
        }
        for (int i = 0; i < 6; i++) s_ui.navPrev[i] = navNow[i];
    } else {
        if (!key) {
            if (edge(0)) key = VK_UP;
            else if (edge(1)) key = VK_DOWN;
            else if (edge(2)) key = VK_LEFT;
            else if (edge(3)) key = VK_RIGHT;
            else if (edge(4)) key = VK_RETURN;
        } else {
            for (int i = 0; i < 6; i++) s_ui.navPrev[i] = navNow[i];
        }
        bool keyboardConfirm = keyboardKey && (key == VK_RETURN || key == VK_SPACE);
        bool activate = s_ui.tab == 0 ? keyboardConfirm : layoutAccept;
        int foot[4];
        int footCount = footerItems(wiimoteOptions, foot);
        if (s_ui.footer == -2) {
            if (key == VK_LEFT) {
                s_ui.context = (s_ui.context + 2) % 3;
                s_ui.selected = 0;
                s_ui.scroll = 0;
            } else if (key == VK_RIGHT) {
                s_ui.context = (s_ui.context + 1) % 3;
                s_ui.selected = 0;
                s_ui.scroll = 0;
            } else if (key == VK_DOWN) {
                s_ui.footer = -1;
                s_ui.selected = 0;
            } else if (key == VK_UP) {
                s_ui.footer = footCount - 1;
            }
        } else if (s_ui.footer >= 0) {
            if (s_ui.footer >= footCount) s_ui.footer = footCount - 1;
            int item = foot[s_ui.footer];
            if (item == FOOT_SCHEME && (key == VK_LEFT || key == VK_RIGHT)) {
                int mode = s_pendingWiimote;
                s_pendingWiimote = key == VK_RIGHT ? (mode + 1) % 3 : (mode + 2) % 3;
            } else if (key == VK_LEFT) {
                s_ui.footer = (s_ui.footer + footCount - 1) % footCount;
            } else if (key == VK_RIGHT) {
                s_ui.footer = (s_ui.footer + 1) % footCount;
            } else if (key == VK_UP) {
                if (item == FOOT_SCHEME) {
                    s_ui.footer = s_ui.footer > 0 ? s_ui.footer - 1 : 0;
                } else {
                    s_ui.footer = -1;
                    s_ui.selected = rows - 1;
                }
            } else if (key == VK_DOWN) {
                if (item != FOOT_SCHEME && wiimoteOptions) {
                    s_ui.footer = footCount - 1;
                } else {
                    s_ui.footer = -2;
                }
            } else if (activate || keyboardConfirm) {
                if (item == FOOT_SCHEME) s_pendingWiimote = (s_pendingWiimote + 1) % 3;
                else if (item == FOOT_RESET) resetEdit();
                else if (item == FOOT_DEFAULT) resetEditDefaults(s_ui.tab, s_ui.context, layout);
                else if (item == FOOT_APPLY) applyEdit();
            }
        } else if (key == VK_UP) {
            if (s_ui.selected == 0) s_ui.footer = -2;
            else s_ui.selected--;
        } else if (key == VK_DOWN) {
            if (s_ui.selected >= rows - 1) s_ui.footer = 0;
            else s_ui.selected++;
        } else if (activate) {
            activateRow(current, liveLayout, buttons, buttonCount);
        }
    }
    for (int i = 0; i < PAD_COUNT; i++)
        s_ui.padPrev[i] = padDown[i];
    clampScroll(rows, s_ui.selected != s_ui.followedSelected);
    s_ui.followedSelected = s_ui.selected;
}

void clickControlsPanel() {
    if (!s_ui.shown) return;
    int mx = g_mouse.GetX();
    int my = g_mouse.GetY();
    float osX = 0, osY = 0;
    bool osLeft = (SDL_GetMouseState(&osX, &osY) & SDL_BUTTON_LMASK) != 0;
    if (s_ui.capture) {
        int hit = bindPopupButtonAt(mx, my);
        if (hit == 1) {
            s_ui.capture = false;
            s_ui.captureWait = false;
        } else if (hit == 0) {
            int layouts[LAYOUT_COUNT];
            int layoutCount = detectedLayouts(layouts);
            int liveLayout = -1;
            if (s_ui.tab > 0 && s_ui.tab - 1 < layoutCount) liveLayout = layouts[s_ui.tab - 1];
            int layout = editLayoutOf(liveLayout);
            LayoutButton buttons[PAD_COUNT];
            int buttonCount = 0;
            if (s_ui.tab > 0 && s_ui.tab - 1 < layoutCount)
                collectButtons(layout, liveLayout, buttons, buttonCount);
            bool wiimoteOptions = s_ui.tab > 0 && bareWiimoteLayout(liveLayout);
            PageRow pageRows[ACTION_COUNT + 8];
            int rows = buildRows(s_ui.tab, s_ui.context, wiimoteOptions, pageRows);
            if (s_ui.selected >= 0 && s_ui.selected < rows)
                clearCapturedBind(pageRows[s_ui.selected], layout, buttons, buttonCount);
        }
        return;
    }
    if (!osLeft && PadMouseLeft()) return;

    int barRows = currentRowCount();
    if (onScrollBar(mx, my, barRows)) {
        scrollByBar(mx, my, barRows, true);
        return;
    }

    int layouts[LAYOUT_COUNT];
    int layoutCount = detectedLayouts(layouts);
    int tabs = 1 + layoutCount;
    const char* deviceLabels[LAYOUT_COUNT + 1];
    deviceLabels[0] = "Keyboard";
    for (int i = 0; i < layoutCount; i++)
        deviceLabels[i + 1] = shortLayoutTitle(layouts[i]);
    int deviceX[LAYOUT_COUNT + 1];
    int deviceW[LAYOUT_COUNT + 1];
    layoutTextTabs(deviceLabels, tabs, g_uiLeft + 0xa0 + 420, deviceX, deviceW);
    int hit = textTabAt(mx, my, deviceTextY(), deviceX, deviceW, tabs);
    if (hit >= 0) {
        s_ui.tab = hit;
        s_ui.selected = 0;
        s_ui.scroll = 0;
        s_ui.footer = -1;
        return;
    }
    const char* sectionLabels[3] = {"Field", "Menu", "Battle"};
    int sectionX[3];
    int sectionW[3];
    layoutTextTabs(sectionLabels, 3, g_uiLeft + 0xa0 + 230, sectionX, sectionW);
    hit = textTabAt(mx, my, sectionTextY(), sectionX, sectionW, 3);
    if (hit >= 0) {
        s_ui.context = hit;
        s_ui.selected = 0;
        s_ui.scroll = 0;
        s_ui.footer = -1;
        return;
    }

    int liveLayout = -1;
    if (s_ui.tab > 0 && s_ui.tab - 1 < layoutCount) liveLayout = layouts[s_ui.tab - 1];
    int layout = editLayoutOf(liveLayout);
    LayoutButton buttons[PAD_COUNT];
    int buttonCount = 0;
    if (s_ui.tab > 0 && s_ui.tab - 1 < layoutCount)
        collectButtons(layout, liveLayout, buttons, buttonCount);
    bool wiimoteOptions = s_ui.tab > 0 && bareWiimoteLayout(liveLayout);
    PageRow pageRows[ACTION_COUNT + 8];
    int rows = buildRows(s_ui.tab, s_ui.context, wiimoteOptions, pageRows);
    int px = g_uiLeft + 0xa0;
    int foot[4];
    int footCount = footerItems(wiimoteOptions, foot);
    if (wiimoteOptions) {
        int sy = footerSchemeY();
        if (my >= sy - 2 && my <= sy + 16 && mx >= px && mx < deskBoxLeft()) {
            for (int i = 0; i < footCount; i++)
                if (foot[i] == FOOT_SCHEME) s_ui.footer = i;
            int mode = s_pendingWiimote;
            char modeText[40];
            std::snprintf(modeText, sizeof(modeText), "< %s >", wiimoteModeName(s_pendingWiimote));
            int valueRight = deskBoxLeft() - 6;
            int valueX = valueRight - GetStringWidth(modeText);
            if (mx < valueX + GetStringWidth(modeText) / 2) s_pendingWiimote = (mode + 2) % 3;
            else s_pendingWiimote = (mode + 1) % 3;
            return;
        }
    }
    int by = footerButtonY();
    if (my >= by - 2 && my <= by + 16) {
        for (int i = 0; i < footCount; i++) {
            if (foot[i] == FOOT_SCHEME) continue;
            int x = footerButtonX(foot[i]);
            int w = GetStringWidth(footerLabel(foot[i]));
            if (mx < x - 4 || mx > x + w + 4) continue;
            s_ui.footer = i;
            if (foot[i] == FOOT_RESET) resetEdit();
            else if (foot[i] == FOOT_DEFAULT) resetEditDefaults(s_ui.tab, s_ui.context, layout);
            else if (foot[i] == FOOT_APPLY) applyEdit();
            return;
        }
    }

    int top = listTop();
    if (mx < px || mx > px + 420) return;
    if (my < top) return;
    int visible = visibleRows();
    int i = (my - top) / 18;
    if (i < 0 || i >= visible) return;
    int row = s_ui.scroll + i;
    if (row < 0 || row >= rows) return;
    s_ui.footer = -1;
    s_ui.selected = row;
    activateRow(pageRows[row], liveLayout, buttons, buttonCount);
}

void wheelControlsPanel(int wheel) {
    if (!s_ui.shown || s_ui.capture || wheel == 0) return;
    int layouts[LAYOUT_COUNT];
    int layoutCount = detectedLayouts(layouts);
    int layout = -1;
    if (s_ui.tab > 0 && s_ui.tab - 1 < layoutCount) layout = layouts[s_ui.tab - 1];
    PageRow pageRows[ACTION_COUNT + 8];
    int rows = buildRows(s_ui.tab, s_ui.context, s_ui.tab > 0 && bareWiimoteLayout(layout), pageRows);
    s_ui.footer = -1;
    if (wheel > 0) s_ui.selected--;
    else s_ui.selected++;
    if (s_ui.selected < 0) s_ui.selected = 0;
    if (s_ui.selected >= rows) s_ui.selected = rows - 1;
    clampScroll(rows, s_ui.selected != s_ui.followedSelected);
    s_ui.followedSelected = s_ui.selected;
}

void hoverControlsPanel() {
    if (!s_ui.shown) return;
    int rows = currentRowCount();
    if (!g_mouse.m_down[0]) {
        s_ui.barDrag = false;
        return;
    }
    if (s_ui.barDrag)
        scrollByBar(g_mouse.GetX(), g_mouse.GetY(), rows, false);
}

void drawControlsPanel3d(CRC* rc) {
    if (!s_ui.shown) return;
    drawScrollBar(rc, currentRowCount());
}

void drawControlsPanel2d(CRC* rc) {
    if (!s_ui.shown) return;
    int layouts[LAYOUT_COUNT];
    int layoutCount = detectedLayouts(layouts);
    int liveLayout = -1;
    if (s_ui.tab > 0 && s_ui.tab - 1 < layoutCount) liveLayout = layouts[s_ui.tab - 1];
    int layout = editLayoutOf(liveLayout);
    LayoutButton buttons[PAD_COUNT];
    int buttonCount = 0;
    if (s_ui.tab > 0 && s_ui.tab - 1 < layoutCount)
        collectButtons(layout, liveLayout, buttons, buttonCount);
    bool wiimoteOptions = s_ui.tab > 0 && bareWiimoteLayout(liveLayout);
    PageRow pageRows[ACTION_COUNT + 8];
    int rows = buildRows(s_ui.tab, s_ui.context, wiimoteOptions, pageRows);
    int tabs = 1 + layoutCount;
    const char* deviceLabels[LAYOUT_COUNT + 1];
    deviceLabels[0] = "Keyboard";
    for (int i = 0; i < layoutCount; i++)
        deviceLabels[i + 1] = shortLayoutTitle(layouts[i]);
    int deviceX[LAYOUT_COUNT + 1];
    int deviceW[LAYOUT_COUNT + 1];
    layoutTextTabs(deviceLabels, tabs, g_uiLeft + 0xa0 + 420, deviceX, deviceW);
    drawTextTabs(rc, deviceTextY(), deviceLabels, deviceX, deviceW, tabs, s_ui.tab);
    const char* sectionLabels[3] = {"Field", "Menu", "Battle"};
    int sectionX[3];
    int sectionW[3];
    layoutTextTabs(sectionLabels, 3, g_uiLeft + 0xa0 + 230, sectionX, sectionW);
    drawTextTabs(rc, sectionTextY(), sectionLabels, sectionX, sectionW, 3, s_ui.context);

    int top = listTop();
    int px = g_uiLeft + 0xa0;
    int visible = visibleRows();
    for (int i = 0; i < visible; i++) {
        int row = s_ui.scroll + i;
        if (row >= rows) break;
        int ry = top + i * 18;
        bool sel = row == s_ui.selected && s_ui.footer == -1;
        if (sel) {
            RECT hi{px, ry - 1, px + 420, ry + 16};
            rc->FillRect(&hi, 0x2E956D36u, 0x1E956D36u);
        }
        PageRow item = pageRows[row];
        const char* label = "";
        const char* value = "";
        char names[96];
        if (item.kind == ROW_MOUSE) {
            label = "Mouse Mode";
            if (s_ui.tab > 0) {
                boundButtonNames(layout, s_ui.context, -2, buttons, buttonCount, names, sizeof(names));
                value = names;
            }
        } else {
            label = kActionNames[item.action];
            if (s_ui.context == 1 && item.action == ACTION_CONFIRM) label = "Confirm";
            if (s_ui.tab == 0) {
                value = vkName(shownKeyboardKey(item.action));
            } else {
                boundButtonNames(layout, s_ui.context, item.action, buttons, buttonCount, names, sizeof(names));
                value = names;
            }
        }
        if (s_ui.capture && sel && (item.kind == ROW_ACTION || item.kind == ROW_MOUSE))
            value = "...";
        rc->DrawString(px + 8, ry + 1, label, 0, sel ? 0x4A : 0x95, sel ? 0x22 : 0x6D, sel ? 0x0A : 0x36);
        rc->DrawString(px + 250, ry + 1, value, 0, 0x5A, 0x36, 0x14);
    }

    int foot[4];
    int footCount = footerItems(wiimoteOptions, foot);
    if (wiimoteOptions) {
        int sy = footerSchemeY();
        bool sel = s_ui.footer >= 0 && foot[s_ui.footer] == FOOT_SCHEME;
        if (sel) {
            RECT hi{px, sy - 1, deskBoxLeft() - 4, sy + 16};
            rc->FillRect(&hi, 0x2E956D36u, 0x1E956D36u);
        }
        rc->DrawString(px + 8, sy + 1, "Wiimote Orientation", 0, sel ? 0x4A : 0x95, sel ? 0x22 : 0x6D, sel ? 0x0A : 0x36);
        char mode[40];
        std::snprintf(mode, sizeof(mode), "< %s >", wiimoteModeName(s_pendingWiimote));
        int valueX = deskBoxLeft() - 6 - GetStringWidth(mode);
        rc->DrawString(valueX, sy + 1, mode, 0, 0x5A, 0x36, 0x14);
    }
    int by = footerButtonY();
    for (int i = 0; i < footCount; i++) {
        if (foot[i] == FOOT_SCHEME) continue;
        bool sel = s_ui.footer == i;
        int x = footerButtonX(foot[i]);
        const char* label = footerLabel(foot[i]);
        int w = GetStringWidth(label);
        if (sel) {
            RECT hi{x - 4, by - 1, x + w + 4, by + 16};
            rc->FillRect(&hi, 0x2E956D36u, 0x1E956D36u);
        }
        rc->DrawString(x, by + 1, label, 0, sel ? 0x4A : 0x95, sel ? 0x22 : 0x6D, sel ? 0x0A : 0x36);
    }

    if (s_ui.capture) {
        int x, y, w, h;
        bindPopupRect(x, y, w, h);
        // Width and height are 20-pixel cells, not pixels.
        DrawDialogFrame(rc, x, y, 7, 3, 1, 0xffffffff, 0);
        const char* prompt = s_ui.tab == 0 ? "Press a key to bind" : "Press a button to bind";
        int center = x + 80;
        rc->DrawString(center - GetStringWidth(prompt) / 2, y, prompt, 0, 0x95, 0x6D, 0x36);
        int by = y + 30;
        int clearW = GetStringWidth("Clear");
        int cancelW = GetStringWidth("Cancel");
        int shift = (cancelW - clearW) / 2;
        int clearX = center - 16 - clearW - shift;
        int cancelX = center + 16 - shift;
        rc->DrawString(clearX, by, "Clear", 0, 0x5A, 0x36, 0x14);
        rc->DrawString(cancelX, by, "Cancel", 0, 0x5A, 0x36, 0x14);
    }
}

} // namespace noah::bindings
