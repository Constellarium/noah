#ifndef NOAH_BINDINGS_H
#define NOAH_BINDINGS_H

class CRC;

namespace noah::bindings {

void load();
void save();
void applyKeyboard();
void captureKeyboardDefaults();
void noteSchemeChanged();

// 0 pointer, 1 upright Auto, 2 sideways Auto.
int wiimoteMode();
void setWiimoteMode(int mode);
bool keyboardZoomHold();
bool swapCameraControls();

void showControlsPanel(bool show);
bool controlsPanelShown();
int controlsDeviceTab();
int controlsSectionRowY();
int controlsSectionTabsRight();
void updateControlsPanel();
void clickControlsPanel();
void hoverControlsPanel();
void wheelControlsPanel(int wheel);
void drawControlsPanel2d(CRC* rc);
void drawControlsPanel3d(CRC* rc);

enum PadButton {
    PAD_SOUTH, PAD_EAST, PAD_WEST, PAD_NORTH,
    PAD_LEFT_SHOULDER, PAD_RIGHT_SHOULDER,
    PAD_LEFT_TRIGGER, PAD_RIGHT_TRIGGER,
    PAD_LEFT_STICK, PAD_RIGHT_STICK,
    PAD_START, PAD_BACK, PAD_GUIDE,
    PAD_MISC1, PAD_RIGHT_PADDLE1, PAD_LEFT_PADDLE1,
    PAD_RIGHT_PADDLE2, PAD_LEFT_PADDLE2,
    PAD_DPAD_UP, PAD_DPAD_DOWN, PAD_DPAD_LEFT, PAD_DPAD_RIGHT,
    PAD_COUNT
};

enum PadLayout {
    LAYOUT_SWITCH,
    LAYOUT_PLAYSTATION,
    LAYOUT_XBOX,
    LAYOUT_WIIMOTE_NUNCHUK,
    LAYOUT_WIIMOTE_POINTER,
    LAYOUT_WIIMOTE_AUTO,
    LAYOUT_WIIMOTE_SIDEWAYS,
    LAYOUT_CLASSIC,
    LAYOUT_COUNT
};

// -1 keeps the built-in behavior.
int padOverride(int layout, int button);
void setPadOverride(int layout, int button, int action);
int bindContext();
int padOverrideIn(int layout, int context, int button);
void setPadOverrideIn(int layout, int context, int button, int action);

}

#endif
