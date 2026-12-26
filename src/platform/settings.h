#ifndef NOAH_SETTINGS_H
#define NOAH_SETTINGS_H

#include <string>

class CRC;

namespace noah {

enum class AspectRatio : int {
    Ratio4x3  = 0,
    Ratio16x9 = 1,
};

enum class FilterMode : int {
    Nearest = 0,
    Linear  = 1,
};

struct Settings {
    bool        fullscreen   = false;
    int         monitor      = 0;
    AspectRatio aspect       = AspectRatio::Ratio4x3;
    int         windowWidth  = 800;
    int         windowHeight = 600;
    int         uiScale      = 1; // Whole integer only: 1, 2, 3, or 4
    FilterMode  textureFilter = FilterMode::Nearest;
    FilterMode  spriteFilter  = FilterMode::Nearest;
    bool        vsync        = true;
    bool        showFps      = false;
    int         fps          = 60;
    bool        soundEnabled = true;
    bool        musicEnabled = true;
    int         sfxVolume    = 100;
    int         musicVolume  = 100;
    bool        fogEnabled   = true;
    bool        fieldCursor  = false;
    bool        scriptUppercase = true;
    bool        wordWrapLookahead = true;
    bool        autoRun = true;
    bool        arctoolsLive = false;
};

namespace strings {
void load();
const char* get(const char* key, const char* fallback);
} // namespace strings

namespace settings {

Settings& current();
void load();
void save();
void applyLive();

// Compute the active OpenGL viewport inside a framebuffer of (fbW, fbH).
// In windowed mode, the window itself is resized to match the chosen aspect ratio,
// so the viewport fills the window; in fullscreen, 4:3 pillarboxes cleanly.
void computeViewport(int fbW, int fbH, int& vx, int& vy, int& vw, int& vh);

// Compute the logical game/UI resolution (lw, lh) using whole-integer UI scaling
// (1x, 2x, 3x, 4x), choosing the largest integer k <= current().uiScale such that
// vw/k >= 640 and vh/k >= 480. Never uses fractional scaling.
void computeLogicalResolution(int vw, int vh, int& lw, int& lh);

struct PanelState {
    int selected = 0;
    int keyCooldown = 0;
    int dragRow = -1;
};

enum class PanelTheme : int {
    TitleDialog    = 0, // Black text on cream dialog box
    DiaryParchment = 1, // Warm brown (#956D36) text on Diary option_desk.bmp
};

bool updatePanel(PanelState& state, int x, int y, int w, int h, bool allowBack, bool handleKeyboard,
                 bool includeAudio = false, bool hideAutoRun = false);
void drawPanel2d(CRC* rc, const PanelState& state, int x, int y, int w, int h,
                 bool showBack, PanelTheme theme = PanelTheme::TitleDialog, bool includeAudio = false, bool hideAutoRun = false);
void drawPanel3d(CRC* rc, const PanelState& state, int x, int y, int w, int h,
                 bool showBack, PanelTheme theme = PanelTheme::TitleDialog, bool includeAudio = false, bool hideAutoRun = false);

void requestOverlayToggle();
bool consumeOverlayToggle();
bool isOverlayActive();
void setOverlayActive(bool active);

enum class BackgroundScreen : int {
    None = 0,
    Field,
    Menu,
    Battle,
    Results,
    Shop,
    System,
    Scenario,
    GameOver,
    Macro,
    Overview,
    FieldFade,
    FieldWhite,
    Quit,
    Disc,
    TitleMenu,
    TitleLoad,
    TitleOptions,
    TitleQuit,
    TitleDisc,
    Logo,
    WorldMap,
    WorldMapQuit,
};

extern bool redrawingBackground;
void noteBackgroundScreen(BackgroundScreen screen);
BackgroundScreen backgroundScreen();
bool redrawNotedBackground();

} // namespace settings

} // namespace noah

#endif // NOAH_SETTINGS_H
