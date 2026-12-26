#include "Common.h"
#include "platform/actions.h"
#include "platform/settings.h"
#include "Device.h"
#include "platform/dialogue_history.h"
#include <SDL3/SDL.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>
#include <cmath>

#if defined(__linux__) && !defined(__ANDROID__)
#include <cerrno>
#include <fcntl.h>
#include <linux/input.h>
#include <sys/ioctl.h>
#include <unistd.h>
#endif

namespace {

struct OpenPad {
    SDL_JoystickID id;
    SDL_Gamepad* pad;
};

struct OpenJoy {
    SDL_JoystickID id;
    SDL_Joystick* joy;
};

std::vector<OpenPad> s_pads;
std::vector<OpenJoy> s_joys;
int s_down[ACTION_COUNT];
bool s_settingsWas = false;
bool s_historyWas = false;
bool s_inited = false;

const int kStick = 16000;
const int kTrigger = 8000;

bool contains(const char* name, const char* part) {
    return name && std::strstr(name, part);
}

bool playstationFace(SDL_Gamepad* pad) {
    SDL_GamepadType type = SDL_GetGamepadType(pad);
    if (type == SDL_GAMEPAD_TYPE_PS3 || type == SDL_GAMEPAD_TYPE_PS4 || type == SDL_GAMEPAD_TYPE_PS5)
        return true;
    const char* name = SDL_GetGamepadName(pad);
    return contains(name, "DualShock") || contains(name, "DualSense") ||
           contains(name, "PlayStation") || contains(name, "PS4") || contains(name, "PS5") ||
           (contains(name, "Sony") && contains(name, "Wireless Controller"));
}

bool nintendoFace(SDL_Gamepad* pad) {
    SDL_GamepadType type = SDL_GetGamepadType(pad);
    if (type == SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO ||
        type == SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT ||
        type == SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT ||
        type == SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR)
        return true;
    const char* name = SDL_GetGamepadName(pad);
    if (contains(name, "Classic Controller") || contains(name, "Wii Remote Pro"))
        return true;
    if (contains(name, "Wii Remote"))
        return false;
    return contains(name, "Nintendo") || contains(name, "Switch");
}

void press(int action) {
    if (action >= 0 && action < ACTION_COUNT)
        s_down[action] = 1;
}

void confirm() {
    press(ACTION_ACTION0);
    press(ACTION_CONFIRM);
}

bool s_mouseMode = false;
bool s_cursorHidden = false;
bool s_virtualCursor = false;
int s_virtX = 320;
int s_virtY = 240;
int s_osX = 0;
int s_osY = 0;
int s_osButtons = 0;
bool s_osSeen = false;
bool s_mouseToggleWas = false;
bool s_pauseWas = false;
bool s_pauseDown = false;
int s_pauseAction = -1;
bool s_clickLeft = false;
bool s_pointerClick = false;
bool s_pointerMode = false;
bool s_pointerSeen = false;
bool s_pointerClaim = false;
bool s_osCursor = false;
int s_pointerX = 320;
int s_pointerY = 240;
bool s_pointerPlaced = false;
bool s_clickRight = false;
int s_cursorX = 0;
int s_cursorY = 0;
float s_cursorAccX = 0.0f;
float s_cursorAccY = 0.0f;

bool nunchukAttached();
bool wiimoteSideways();
int wiimoteSideSign();

int s_rightX = 0;
int s_rightY = 0;
int s_leftX = 0;
int s_leftY = 0;
const int kAnalogDead = 6000;

void noteLeft(int x, int y) {
    if (x * x + y * y > s_leftX * s_leftX + s_leftY * s_leftY) {
        s_leftX = x;
        s_leftY = y;
    }
}

void noteRight(int x, int y) {
    if (std::abs(x) > std::abs(s_rightX)) s_rightX = x;
    if (std::abs(y) > std::abs(s_rightY)) s_rightY = y;
}

float stickAxis(int v) {
    if (v > -kStick && v < kStick) return 0.0f;
    float mag = (std::abs(v) - kStick) / float(32767 - kStick);
    if (mag > 1.0f) mag = 1.0f;
    return v < 0 ? -mag : mag;
}

void noteCursor(int x, int y) {
    if (std::abs(x) > std::abs(s_cursorX)) s_cursorX = x;
    if (std::abs(y) > std::abs(s_cursorY)) s_cursorY = y;
}


bool fieldCamera() {
    if (noah::settings::isOverlayActive() || noah::dialogue::isHistoryActive())
        return false;
    switch (noah::settings::backgroundScreen()) {
    case noah::settings::BackgroundScreen::Field:
    case noah::settings::BackgroundScreen::FieldFade:
    case noah::settings::BackgroundScreen::FieldWhite:
    case noah::settings::BackgroundScreen::Overview:
        return true;
    default:
        return false;
    }
}

void applyStandard(SDL_Gamepad* pad) {
    bool nin = nintendoFace(pad);
    bool ps = playstationFace(pad);
    const char* name = SDL_GetGamepadName(pad);
    bool nunchuk = contains(name, "with Nunchuk") || contains(name, "with Nunchuck");
    bool wiimote = contains(name, "Wii Remote") && !contains(name, "Classic") && !contains(name, "Wii Remote Pro");
    bool bareWiimote = wiimote && !nunchuk && !nunchukAttached();
    // Sideways Auto and upright Auto stay off until the rebinding menu can choose them.
    bool sideways = false;
    bool uprightAuto = false;
    bool pointerMode = bareWiimote && !sideways && !uprightAuto;
    bool autoMode = bareWiimote && (sideways || uprightAuto);
    bool dpadCamera = nunchuk || (wiimote && nunchukAttached()) || pointerMode;
    if (pointerMode) s_pointerMode = true;
    bool start = SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_START);
    bool back = SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_BACK);
    bool south = SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_SOUTH);
    bool east = SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_EAST);
    bool west = SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_WEST);
    bool north = SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_NORTH);

    bool dUp = SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_UP);
    bool dDown = SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_DOWN);
    bool dLeft = SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_LEFT);
    bool dRight = SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
    if (sideways) {
        bool pUp = dUp, pDown = dDown, pLeft = dLeft, pRight = dRight;
        if (wiimoteSideSign() > 0) {
            // D-pad on the left: physical up points right.
            dUp = pLeft;
            dRight = pUp;
            dDown = pRight;
            dLeft = pDown;
        } else {
            dUp = pRight;
            dRight = pDown;
            dDown = pLeft;
            dLeft = pUp;
        }
    }
    bool battleScreen = noah::settings::backgroundScreen() == noah::settings::BackgroundScreen::Battle;
    bool battleCamera = dpadCamera && battleScreen &&
        !noah::settings::isOverlayActive() && !noah::dialogue::isHistoryActive();
    // In battle the Nunchuk d-pad turns the camera unless Wiimote B is held.
    bool menuNav = dpadCamera && !fieldCamera() && !(battleCamera && (!south || pointerMode));
    if (s_mouseMode) {
        if (dLeft) noteCursor(-32767, 0);
        if (dRight) noteCursor(32767, 0);
        if (dUp) noteCursor(0, -32767);
        if (dDown) noteCursor(0, 32767);
    } else if (dpadCamera && !menuNav) {
        if (dLeft) press(ACTION_TURN_CCW);
        if (dRight) press(ACTION_TURN_CW);
        if (dUp) press(ACTION_ZOOM_IN);
        if (dDown) press(ACTION_ZOOM_OUT);
    } else {
        if (dUp) press(ACTION_UP);
        if (dDown) press(ACTION_DOWN);
        if (dLeft) press(ACTION_LEFT);
        if (dRight) press(ACTION_RIGHT);
        if (autoMode && (fieldCamera() || (battleScreen &&
            !noah::settings::isOverlayActive() && !noah::dialogue::isHistoryActive()))) {
            if (dLeft) press(ACTION_TURN_CCW);
            if (dRight) press(ACTION_TURN_CW);
            if (dUp) press(ACTION_ZOOM_IN);
            if (dDown) press(ACTION_ZOOM_OUT);
        }
    }

    Sint16 lx = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTX);
    Sint16 ly = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTY);
    if (s_mouseMode) {
        noteCursor(lx, ly);
    } else {
        noteLeft(lx, ly);
        if (ly < -kStick) press(ACTION_UP);
        if (ly > kStick) press(ACTION_DOWN);
        if (lx < -kStick) press(ACTION_LEFT);
        if (lx > kStick) press(ACTION_RIGHT);
    }

    Sint16 rx = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHTX);
    Sint16 ry = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHTY);
    noteRight(rx, ry);

    bool jumpBtn;
    bool interactBtn;
    bool leaveBtn;
    if (nin) {
        // Switch: B jumps, A interacts.
        jumpBtn = south;
        interactBtn = east;
        leaveBtn = false;
        if (north) s_pauseDown = true; // X opens and closes the pause menu
        if (west) press(ACTION_HISTORY); // Y
    } else if (ps) {
        // DualShock: Circle jumps, Cross interacts.
        jumpBtn = east;
        interactBtn = south;
        leaveBtn = false;
        if (west) press(ACTION_HISTORY); // Square
        if (north) s_pauseDown = true; // Triangle
    } else if (wiimote) {
        // SDL south is Wiimote B, east is Wiimote A.
        jumpBtn = south;
        interactBtn = east;
        leaveBtn = false;
        if (sideways) {
            // Sideways: 1 jumps or cancels, 2 talks or confirms, A zooms out, B zooms in.
            jumpBtn = west;
            interactBtn = north;
            if (east) press(ACTION_ZOOM_OUT);
            if (south) press(ACTION_ZOOM_IN);
        } else {
            if (west) press(ACTION_ACTION1);
            if (north) press(ACTION_HISTORY);
        }
    } else {
        // Same placement as DualShock: right face jumps, bottom interacts.
        jumpBtn = east;
        interactBtn = south;
        leaveBtn = false;
        if (west) press(ACTION_HISTORY);
        if (north) s_pauseDown = true;
    }
    bool battle = noah::settings::backgroundScreen() == noah::settings::BackgroundScreen::Battle;
    bool battleSwap = battle;
    using noah::settings::BackgroundScreen;
    BackgroundScreen screen = noah::settings::backgroundScreen();
    bool menuConfirm = noah::settings::isOverlayActive() ||
        screen == BackgroundScreen::TitleMenu || screen == BackgroundScreen::TitleLoad ||
        screen == BackgroundScreen::TitleOptions || screen == BackgroundScreen::TitleQuit ||
        screen == BackgroundScreen::TitleDisc || screen == BackgroundScreen::Logo;
    if (s_mouseMode) {
        if (interactBtn) s_clickLeft = true;
        if (jumpBtn) s_clickRight = true;
    } else if (pointerMode) {
        // A is the left mouse button: a click interacts, a hold walks toward the pointer.
        if (interactBtn) {
            s_pointerClick = true;
            confirm();
        }
        if (!battle && !menuConfirm && jumpBtn) confirm();
    } else if (battleSwap) {
        if (interactBtn) confirm();
        // Switch B, Xbox B and DualShock Circle cancel the target pick, like Space.
        if (jumpBtn && (!wiimote || sideways)) press(ACTION_LEAVE_TARGET);
    } else if (menuConfirm) {
        if (interactBtn) confirm();
    } else {
        if (jumpBtn) confirm();
        if (interactBtn) press(ACTION_ACTION1);
    }
    if (leaveBtn) press(ACTION_LEAVE_TARGET);

    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_GUIDE)) press(ACTION_CANCEL);
    if (start) s_pauseDown = true;
    if (back && !s_mouseToggleWas) s_mouseMode = !s_mouseMode;
    if (nunchuk) {
        // SDL reports Nunchuk C as the left shoulder and Z as the left trigger.
        if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER)) press(ACTION_LEAVE_TARGET);
        if (SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > kTrigger) {
            if (s_mouseMode) s_clickRight = true;
            else if (battle) confirm();
            else press(ACTION_ACTION1);
        }
    } else if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER)) {
        press(ACTION_TURN_CCW);
    }
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER)) press(ACTION_TURN_CW);
    if (!nunchuk && SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > kTrigger) press(ACTION_ZOOM_OUT);
    if (SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > kTrigger) press(ACTION_ZOOM_IN);
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_LEFT_STICK)) press(ACTION_RUN);
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_RIGHT_STICK)) press(ACTION_OVERVIEW);
}

void applyRaw(SDL_Joystick* joy) {
    const char* name = SDL_GetJoystickName(joy);
    int axes = SDL_GetNumJoystickAxes(joy);
    int buttons = SDL_GetNumJoystickButtons(joy);
    int hats = SDL_GetNumJoystickHats(joy);

    if (hats > 0) {
        Uint8 hat = SDL_GetJoystickHat(joy, 0);
        if (hat & SDL_HAT_UP) press(ACTION_UP);
        if (hat & SDL_HAT_DOWN) press(ACTION_DOWN);
        if (hat & SDL_HAT_LEFT) press(ACTION_LEFT);
        if (hat & SDL_HAT_RIGHT) press(ACTION_RIGHT);
    }
    if (axes >= 2) {
        Sint16 x = SDL_GetJoystickAxis(joy, 0);
        Sint16 y = SDL_GetJoystickAxis(joy, 1);
        if (!s_mouseMode) noteLeft(x, y);
        if (y < -kStick) press(ACTION_UP);
        if (y > kStick) press(ACTION_DOWN);
        if (x < -kStick) press(ACTION_LEFT);
        if (x > kStick) press(ACTION_RIGHT);
    }

    auto down = [&](int i) {
        return i >= 0 && i < buttons && SDL_GetJoystickButton(joy, i);
    };

    if (contains(name, "Nunchuk")) {
        // C and Z are the usual extra buttons on a separate Nunchuk device.
        if (down(0)) press(ACTION_LEAVE_TARGET);
        if (down(1)) {
            if (s_mouseMode) s_clickRight = true;
            else if (noah::settings::backgroundScreen() == noah::settings::BackgroundScreen::Battle) confirm();
            else press(ACTION_ACTION1);
        }
        return;
    }

    if (down(0)) confirm();
    if (down(1)) press(ACTION_ACTION1);
    if (down(2)) press(ACTION_LEAVE_TARGET);
}

void syncPads() {
    int count = 0;
    SDL_JoystickID* ids = SDL_GetGamepads(&count);
    for (int i = 0; i < (int)s_pads.size();) {
        bool present = false;
        for (int j = 0; j < count; j++) {
            if (ids[j] == s_pads[i].id) present = true;
        }
        if (!present) {
            SDL_CloseGamepad(s_pads[i].pad);
            s_pads.erase(s_pads.begin() + i);
        } else {
            i++;
        }
    }
    for (int j = 0; j < count; j++) {
        bool open = false;
        for (const OpenPad& p : s_pads) {
            if (p.id == ids[j]) open = true;
        }
        if (open) continue;
        SDL_Gamepad* pad = SDL_OpenGamepad(ids[j]);
        if (pad) s_pads.push_back({ids[j], pad});
    }
    SDL_free(ids);
}

void syncJoys() {
    int count = 0;
    SDL_JoystickID* ids = SDL_GetJoysticks(&count);
    for (int i = 0; i < (int)s_joys.size();) {
        bool present = false;
        for (int j = 0; j < count; j++) {
            if (ids[j] == s_joys[i].id && !SDL_IsGamepad(ids[j])) present = true;
        }
        if (!present) {
            SDL_CloseJoystick(s_joys[i].joy);
            s_joys.erase(s_joys.begin() + i);
        } else {
            i++;
        }
    }
    for (int j = 0; j < count; j++) {
        if (SDL_IsGamepad(ids[j])) continue;
        bool open = false;
        for (const OpenJoy& p : s_joys) {
            if (p.id == ids[j]) open = true;
        }
        if (open) continue;
        SDL_Joystick* joy = SDL_OpenJoystick(ids[j]);
        if (joy) s_joys.push_back({ids[j], joy});
    }
    SDL_free(ids);
}

#if defined(__linux__) && !defined(__ANDROID__)
// SDL ignores the kernel's separate Nunchuk device.
int s_nunchukFd = -1;
int s_nunchukX = 0;
int s_nunchukY = 0;
bool s_nunchukC = false;
bool s_nunchukZ = false;
int s_nunchukScan = 0;
const int kNunchukStick = 50;

void closeNunchuk() {
    if (s_nunchukFd >= 0) close(s_nunchukFd);
    s_nunchukFd = -1;
    s_nunchukX = 0;
    s_nunchukY = 0;
    s_nunchukC = false;
    s_nunchukZ = false;
}

void readNunchukState() {
    input_absinfo abs {};
    if (ioctl(s_nunchukFd, EVIOCGABS(ABS_HAT0X), &abs) == 0) s_nunchukX = abs.value;
    if (ioctl(s_nunchukFd, EVIOCGABS(ABS_HAT0Y), &abs) == 0) s_nunchukY = abs.value;
    unsigned char keys[(KEY_MAX + 7) / 8] {};
    if (ioctl(s_nunchukFd, EVIOCGKEY(sizeof(keys)), keys) == 0) {
        s_nunchukC = (keys[BTN_C / 8] & (1 << (BTN_C % 8))) != 0;
        s_nunchukZ = (keys[BTN_Z / 8] & (1 << (BTN_Z % 8))) != 0;
    }
}

void openNunchuk() {
    if (s_nunchukFd >= 0) return;
    if (s_nunchukScan > 0) {
        --s_nunchukScan;
        return;
    }
    s_nunchukScan = 30;
    for (int i = 0; i < 64; i++) {
        char sys[64];
        std::snprintf(sys, sizeof(sys), "/sys/class/input/event%d/device/name", i);
        int nameFd = open(sys, O_RDONLY);
        if (nameFd < 0) continue;
        char name[128] {};
        ssize_t got = read(nameFd, name, sizeof(name) - 1);
        close(nameFd);
        if (got <= 0) continue;
        size_t len = std::strlen(name);
        while (len && (name[len - 1] == '\n' || name[len - 1] == '\r'))
            name[--len] = 0;
        if (std::strcmp(name, "Nintendo Wii Remote Nunchuk") != 0) continue;
        char path[32];
        std::snprintf(path, sizeof(path), "/dev/input/event%d", i);
        int fd = open(path, O_RDONLY | O_NONBLOCK);
        if (fd < 0) continue;
        s_nunchukFd = fd;
        readNunchukState();
        return;
    }
}

void pollNunchuk() {
    openNunchuk();
    if (s_nunchukFd < 0) return;
    input_event ev;
    while (true) {
        ssize_t n = read(s_nunchukFd, &ev, sizeof(ev));
        if (n == (ssize_t)sizeof(ev)) {
            if (ev.type == EV_ABS && ev.code == ABS_HAT0X) s_nunchukX = ev.value;
            else if (ev.type == EV_ABS && ev.code == ABS_HAT0Y) s_nunchukY = ev.value;
            else if (ev.type == EV_KEY && ev.code == BTN_C) s_nunchukC = ev.value != 0;
            else if (ev.type == EV_KEY && ev.code == BTN_Z) s_nunchukZ = ev.value != 0;
            continue;
        }
        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) break;
        closeNunchuk();
        return;
    }
    // Kernel stick Y grows upward.
    if (s_mouseMode) {
        noteCursor(s_nunchukX * 32767 / 120, -s_nunchukY * 32767 / 120);
    } else {
        noteLeft(s_nunchukX * 32767 / 120, -s_nunchukY * 32767 / 120);
        if (s_nunchukY > kNunchukStick) press(ACTION_UP);
        if (s_nunchukY < -kNunchukStick) press(ACTION_DOWN);
        if (s_nunchukX < -kNunchukStick) press(ACTION_LEFT);
        if (s_nunchukX > kNunchukStick) press(ACTION_RIGHT);
    }
    if (s_nunchukC) press(ACTION_LEAVE_TARGET);
    if (s_nunchukZ) {
        if (s_mouseMode) s_clickRight = true;
        else if (noah::settings::backgroundScreen() == noah::settings::BackgroundScreen::Battle) confirm();
        else press(ACTION_ACTION1);
    }
}
#endif


#if defined(__linux__) && !defined(__ANDROID__)
int s_accelFd = -1;
int s_irFd = -1;
int s_accelX = 0;
int s_accelY = 0;
int s_accelZ = 0;
int s_irX[4] = {1023, 1023, 1023, 1023};
int s_irY[4] = {1023, 1023, 1023, 1023};
int s_wiimoteScan = 0;
bool s_sideways = false;
int s_sideSign = 1;

int openNamedInput(const char* want) {
    for (int i = 0; i < 64; i++) {
        char sys[64];
        std::snprintf(sys, sizeof(sys), "/sys/class/input/event%d/device/name", i);
        int nameFd = open(sys, O_RDONLY);
        if (nameFd < 0) continue;
        char name[128] {};
        ssize_t got = read(nameFd, name, sizeof(name) - 1);
        close(nameFd);
        if (got <= 0) continue;
        size_t len = std::strlen(name);
        while (len && (name[len - 1] == '\n' || name[len - 1] == '\r'))
            name[--len] = 0;
        if (std::strcmp(name, want) != 0) continue;
        char path[32];
        std::snprintf(path, sizeof(path), "/dev/input/event%d", i);
        int fd = open(path, O_RDONLY | O_NONBLOCK);
        if (fd >= 0) return fd;
    }
    return -1;
}

void readAbs(int fd, int code, int* out) {
    input_absinfo abs {};
    if (ioctl(fd, EVIOCGABS(code), &abs) == 0) *out = abs.value;
}

void openWiimoteSensors() {
    if (s_accelFd >= 0 && s_irFd >= 0) return;
    if (s_wiimoteScan > 0) {
        --s_wiimoteScan;
        return;
    }
    s_wiimoteScan = 30;
    if (s_accelFd < 0) {
        s_accelFd = openNamedInput("Nintendo Wii Remote Accelerometer");
        if (s_accelFd >= 0) {
            readAbs(s_accelFd, ABS_RX, &s_accelX);
            readAbs(s_accelFd, ABS_RY, &s_accelY);
            readAbs(s_accelFd, ABS_RZ, &s_accelZ);
        }
    }
    if (s_irFd < 0) {
        s_irFd = openNamedInput("Nintendo Wii Remote IR");
        if (s_irFd >= 0) {
            readAbs(s_irFd, ABS_HAT0X, &s_irX[0]);
            readAbs(s_irFd, ABS_HAT0Y, &s_irY[0]);
            readAbs(s_irFd, ABS_HAT1X, &s_irX[1]);
            readAbs(s_irFd, ABS_HAT1Y, &s_irY[1]);
            readAbs(s_irFd, ABS_HAT2X, &s_irX[2]);
            readAbs(s_irFd, ABS_HAT2Y, &s_irY[2]);
            readAbs(s_irFd, ABS_HAT3X, &s_irX[3]);
            readAbs(s_irFd, ABS_HAT3Y, &s_irY[3]);
        }
    }
}

void drainFd(int* fd, bool accel) {
    if (*fd < 0) return;
    input_event ev;
    while (true) {
        ssize_t n = read(*fd, &ev, sizeof(ev));
        if (n == (ssize_t)sizeof(ev)) {
            if (ev.type != EV_ABS) continue;
            if (accel) {
                if (ev.code == ABS_RX) s_accelX = ev.value;
                else if (ev.code == ABS_RY) s_accelY = ev.value;
                else if (ev.code == ABS_RZ) s_accelZ = ev.value;
            } else if (ev.code >= ABS_HAT0X && ev.code <= ABS_HAT3Y) {
                int i = (ev.code - ABS_HAT0X) / 2;
                if (((ev.code - ABS_HAT0X) & 1) == 0) s_irX[i] = ev.value;
                else s_irY[i] = ev.value;
            }
            continue;
        }
        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) break;
        close(*fd);
        *fd = -1;
        return;
    }
}

void updateSideways() {
    int ax = std::abs(s_accelX);
    int ay = std::abs(s_accelY);
    int az = std::abs(s_accelZ);
    const int margin = 18;
    if (!s_sideways) {
        if (ax > ay + margin && ax > az + margin) {
            s_sideways = true;
            s_sideSign = s_accelX >= 0 ? 1 : -1;
        }
    } else if (ax + margin < ay || ax + margin < az) {
        s_sideways = false;
    } else if (ax > ay && ax > az) {
        s_sideSign = s_accelX >= 0 ? 1 : -1;
    }
}

void pollWiimoteSensors() {
    openWiimoteSensors();
    drainFd(&s_accelFd, true);
    drainFd(&s_irFd, false);
    if (s_accelFd >= 0) updateSideways();
    else s_sideways = false;

    int sx = 0, sy = 0, n = 0;
    if (s_irFd >= 0) {
        for (int i = 0; i < 4; i++) {
            if (s_irY[i] > 767 || s_irX[i] > 1023) continue;
            sx += 1023 - s_irX[i];
            sy += s_irY[i];
            n++;
        }
    }
    s_pointerSeen = n > 0;
    if (n > 0) {
        int lw = g_h.m_dwRenderWidth ? static_cast<int>(g_h.m_dwRenderWidth) : 640;
        int lh = g_h.m_dwRenderHeight ? static_cast<int>(g_h.m_dwRenderHeight) : 480;
        int px = std::clamp((sx / n) * lw / 1024, 0, lw - 1);
        int py = std::clamp((sy / n) * lh / 768, 0, lh - 1);
        bool moved = s_pointerPlaced && (std::abs(px - s_pointerX) > 3 || std::abs(py - s_pointerY) > 3);
        s_pointerX = px;
        s_pointerY = py;
        s_pointerPlaced = true;
        if (moved) {
            s_pointerClaim = true;
            s_osCursor = false;
        }
        if (s_pointerMode && !s_mouseMode && s_pointerClaim && !s_osCursor) {
            s_virtX = px;
            s_virtY = py;
        }
    }
}
#endif

bool wiimoteSideways() {
#if defined(__linux__) && !defined(__ANDROID__)
    return s_sideways;
#else
    return false;
#endif
}

int wiimoteSideSign() {
#if defined(__linux__) && !defined(__ANDROID__)
    return s_sideSign;
#else
    return 1;
#endif
}

bool nunchukAttached() {
#if defined(__linux__) && !defined(__ANDROID__)
    return s_nunchukFd >= 0;
#else
    return false;
#endif
}

} // namespace



static void centerVirtualCursor() {
    int lw = g_h.m_dwRenderWidth ? static_cast<int>(g_h.m_dwRenderWidth) : 640;
    int lh = g_h.m_dwRenderHeight ? static_cast<int>(g_h.m_dwRenderHeight) : 480;
    s_virtX = lw / 2;
    s_virtY = lh / 2;
    s_cursorAccX = 0.0f;
    s_cursorAccY = 0.0f;
}

void RefreshPads() {
    bool mouseModeBefore = s_mouseMode;
    if (!s_inited) {
        SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
        SDL_InitSubSystem(SDL_INIT_GAMEPAD);
        s_inited = true;
    }
    SDL_UpdateGamepads();
    SDL_UpdateJoysticks();
    syncPads();
    syncJoys();

    std::memset(s_down, 0, sizeof(s_down));
    s_clickLeft = false;
    s_clickRight = false;
    s_pointerClick = false;
    s_pointerMode = false;
    s_pauseDown = false;
    s_cursorX = 0;
    s_cursorY = 0;
    s_rightX = 0;
    s_rightY = 0;
    s_leftX = 0;
    s_leftY = 0;
#if defined(__linux__) && !defined(__ANDROID__)
    openNunchuk();
    pollWiimoteSensors();
    if (s_nunchukFd >= 0) {
        input_event ev;
        while (true) {
            ssize_t n = read(s_nunchukFd, &ev, sizeof(ev));
            if (n == (ssize_t)sizeof(ev)) {
                if (ev.type == EV_ABS && ev.code == ABS_HAT0X) s_nunchukX = ev.value;
                else if (ev.type == EV_ABS && ev.code == ABS_HAT0Y) s_nunchukY = ev.value;
                else if (ev.type == EV_KEY && ev.code == BTN_C) s_nunchukC = ev.value != 0;
                else if (ev.type == EV_KEY && ev.code == BTN_Z) s_nunchukZ = ev.value != 0;
                continue;
            }
            if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) break;
            closeNunchuk();
            break;
        }
    }
#endif
    bool mouseToggle = false;
    for (const OpenPad& p : s_pads) {
        if (SDL_GetGamepadButton(p.pad, SDL_GAMEPAD_BUTTON_BACK)) mouseToggle = true;
    }
    if (!mouseToggle) s_mouseToggleWas = false;
    for (const OpenPad& p : s_pads)
        applyStandard(p.pad);
    if (mouseToggle) s_mouseToggleWas = true;
    for (const OpenJoy& j : s_joys)
        applyRaw(j.joy);
#if defined(__linux__) && !defined(__ANDROID__)
    pollNunchuk();
    pollWiimoteSensors();
#endif

    if (s_pauseDown && !s_pauseWas) {
        using noah::settings::BackgroundScreen;
        BackgroundScreen screen = noah::settings::backgroundScreen();
        bool close = screen == BackgroundScreen::Menu || screen == BackgroundScreen::System || screen == BackgroundScreen::Shop;
        s_pauseAction = close ? ACTION_GAME_MODE : ACTION_DIARY;
    }
    if (!s_pauseDown) s_pauseAction = -1;
    s_pauseWas = s_pauseDown;
    if (s_pauseAction >= 0) press(s_pauseAction);

    bool settings = s_down[ACTION_SETTINGS] != 0;
    bool history = s_down[ACTION_HISTORY] != 0;
    if (settings && !s_settingsWas)
        noah::settings::requestOverlayToggle();
    if (history && !s_historyWas)
        noah::dialogue::requestToggle();
    s_settingsWas = settings;
    s_historyWas = history;

    if (s_mouseMode && !mouseModeBefore) {
        centerVirtualCursor();
        s_virtualCursor = true;
        s_cursorHidden = false;
    } else if (!s_mouseMode && mouseModeBefore) {
        s_virtualCursor = false;
        s_cursorHidden = true;
    }

    bool padActive = s_clickLeft || s_clickRight || s_pauseDown || mouseToggle;
    if (s_cursorX != 0 || s_cursorY != 0) padActive = true;
    for (int i = 0; i < ACTION_COUNT; i++) {
        if (s_down[i]) padActive = true;
    }
    if (padActive && !s_mouseMode) {
        s_cursorHidden = true;
        s_virtualCursor = false;
    }
    if (s_pointerMode && !s_mouseMode && s_pointerClaim && !s_osCursor) {
        s_cursorHidden = false;
        s_virtualCursor = true;
        s_virtX = s_pointerX;
        s_virtY = s_pointerY;
    }
}

void ApplyPadMouse() {
    if (s_pointerMode && !s_mouseMode && s_virtualCursor) {
        s_cursorAccX = 0.0f;
        s_cursorAccY = 0.0f;
        return;
    }
    if (!s_mouseMode || !s_virtualCursor) {
        s_cursorAccX = 0.0f;
        s_cursorAccY = 0.0f;
        return;
    }
    const int dead = 4000;
    auto axis = [&](int v) {
        if (v > -dead && v < dead) return 0.0f;
        float mag = (std::abs(v) - dead) / float(32767 - dead);
        if (mag > 1.0f) mag = 1.0f;
        return (v < 0 ? -mag : mag);
    };
    s_cursorAccX += axis(s_cursorX) * 7.0f;
    s_cursorAccY += axis(s_cursorY) * 7.0f;
    int dx = static_cast<int>(s_cursorAccX);
    int dy = static_cast<int>(s_cursorAccY);
    s_cursorAccX -= dx;
    s_cursorAccY -= dy;
    if (dx == 0 && dy == 0) return;
    int lw = g_h.m_dwRenderWidth ? static_cast<int>(g_h.m_dwRenderWidth) : 640;
    int lh = g_h.m_dwRenderHeight ? static_cast<int>(g_h.m_dwRenderHeight) : 480;
    s_virtX = std::clamp(s_virtX + dx, 0, lw - 1);
    s_virtY = std::clamp(s_virtY + dy, 0, lh - 1);
}

int PadCursorHidden() {
    return s_cursorHidden ? 1 : 0;
}

int PadCursorVirtual() {
    return s_virtualCursor ? 1 : 0;
}

void PadCursorPosition(int* x, int* y) {
    if (x) *x = s_virtX;
    if (y) *y = s_virtY;
}

void NoteOsPointer(int x, int y, int buttons) {
    if (!s_osSeen) {
        s_osSeen = true;
        s_osX = x;
        s_osY = y;
        s_osButtons = buttons;
        return;
    }
    bool moved = x != s_osX || y != s_osY;
    bool clicked = buttons != 0 && buttons != s_osButtons;
    s_osX = x;
    s_osY = y;
    s_osButtons = buttons;
    if (!moved && !clicked) return;
    s_cursorHidden = false;
    s_virtualCursor = false;
    s_osCursor = true;
    s_pointerClaim = false;
    if (s_mouseMode) s_mouseMode = false;
}

int PadMouseLeft() {
    return ((s_mouseMode && s_clickLeft) || s_pointerClick) ? 1 : 0;
}

int PadMouseRight() {
    return s_mouseMode && s_clickRight ? 1 : 0;
}

int IsPadActionDown(int action) {
    RefreshPads();
    if (action < 0 || action >= ACTION_COUNT) return 0;
    return s_down[action];
}

float PadRightX() {
    RefreshPads();
    return stickAxis(s_rightX);
}

float PadRightY() {
    RefreshPads();
    return stickAxis(s_rightY);
}

int PadAnalogMove(float* x, float* y) {
    RefreshPads();
    float mag = std::sqrt(float(s_leftX) * float(s_leftX) + float(s_leftY) * float(s_leftY));
    if (mag <= float(kAnalogDead)) {
        if (x) *x = 0.0f;
        if (y) *y = 0.0f;
        return 0;
    }
    float scaled = (mag - float(kAnalogDead)) / (32767.0f - float(kAnalogDead));
    if (scaled > 1.0f) scaled = 1.0f;
    if (x) *x = float(s_leftX) / mag * scaled;
    if (y) *y = float(s_leftY) / mag * scaled;
    return 1;
}
