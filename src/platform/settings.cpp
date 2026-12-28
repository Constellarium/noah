#define NOAH_NO_STDIO_WRAP
#include "platform/settings.h"
#include "platform/bindings.h"

#include "Common.h"
#include "App.h"
#include "Controller.h"
#include "DataFile.h"
#include "Input.h"
#include "RC.h"
#include "ResMgr.h"
#include "Wave.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#if defined(__linux__)
#include <dirent.h>
#endif
#include <unordered_map>

namespace noah {
std::string resolvePath(const char* rawPath, bool forWrite = false);
namespace audio {
void setMusicEnabled(bool en);
void setSfxVolume(float v);
void setMusicVolume(float v);
} // namespace audio
} // namespace noah

namespace {

struct ResPreset {
    int w;
    int h;
};

constexpr ResPreset kRes4x3[] = {
    { 640,  480  },
    { 800,  600  },
    { 1024, 768  },
    { 1280, 960  },
    { 1600, 1200 },
};
constexpr int kNumRes4x3 = static_cast<int>(sizeof(kRes4x3) / sizeof(kRes4x3[0]));

constexpr ResPreset kRes16x9[] = {
    { 960,  540  },
    { 1280, 720  },
    { 1600, 900  },
    { 1920, 1080 },
    { 2560, 1440 },
    { 3840, 2160 },
};
constexpr int kNumRes16x9 = static_cast<int>(sizeof(kRes16x9) / sizeof(kRes16x9[0]));

void getPresets(noah::AspectRatio ar, const ResPreset*& list, int& count) {
    if (ar == noah::AspectRatio::Ratio16x9) {
        list = kRes16x9;
        count = kNumRes16x9;
    } else {
        list = kRes4x3;
        count = kNumRes4x3;
    }
}

int findClosestPreset(const ResPreset* list, int count, int w, int h) {
    int best = 0;
    int bestDist = 1 << 30;
    for (int i = 0; i < count; ++i) {
        if (list[i].w == w && list[i].h == h) return i;
        int d = std::abs(list[i].h - h);
        if (d < bestDist) {
            bestDist = d;
            best = i;
        }
    }
    return best;
}

std::string trim(const std::string& s) {
    size_t a = 0;
    while (a < s.size() && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    size_t b = s.size();
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

std::string toLower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

bool parseBool(const std::string& v, bool fallback) {
    std::string l = toLower(trim(v));
    if (l == "1" || l == "true" || l == "on" || l == "yes") return true;
    if (l == "0" || l == "false" || l == "off" || l == "no") return false;
    return fallback;
}

std::unordered_map<std::string, std::string> s_strings;
noah::Settings s_settings;

void parseStringsBuffer(const char* data, size_t size) {
    size_t pos = 0;
    while (pos < size) {
        size_t eol = pos;
        while (eol < size && data[eol] != '\n' && data[eol] != '\r') ++eol;
        std::string line = trim(std::string(data + pos, eol - pos));
        pos = eol;
        while (pos < size && (data[pos] == '\n' || data[pos] == '\r')) ++pos;

        if (line.empty() || line[0] == '#' || line[0] == ';') continue;
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string k = trim(line.substr(0, eq));
        std::string v = trim(line.substr(eq + 1));
        if (!k.empty() && !v.empty()) {
            s_strings[k] = v;
        }
    }
}

std::string configFilePath(bool forWrite) {
    std::string p = noah::resolvePath("noah.ini", forWrite);
    return p.empty() ? std::string("noah.ini") : p;
}

} // namespace

namespace noah::strings {

void load() {
    s_strings.clear();

    CDataFile df;
    if (df.Open("noah_strings.txt", 0)) {
        int sz = df.Size();
        if (sz > 0 && sz < 1024 * 1024) {
            std::string buf(static_cast<size_t>(sz), '\0');
            df.Read(buf.data(), sz);
            parseStringsBuffer(buf.data(), buf.size());
        }
        df.Close();
    }

    std::string p = noah::resolvePath("noah_strings.txt", false);
    if (!p.empty()) {
        if (FILE* f = std::fopen(p.c_str(), "rb")) {
            std::fseek(f, 0, SEEK_END);
            long sz = std::ftell(f);
            std::fseek(f, 0, SEEK_SET);
            if (sz > 0 && sz < 1024 * 1024) {
                std::string buf(static_cast<size_t>(sz), '\0');
                size_t got = std::fread(buf.data(), 1, buf.size(), f);
                parseStringsBuffer(buf.data(), got);
            }
            std::fclose(f);
        }
    }
}

const char* get(const char* key, const char* fallback) {
    if (key) {
        auto it = s_strings.find(key);
        if (it != s_strings.end()) {
            return it->second.c_str();
        }
    }
    return fallback ? fallback : "";
}

} // namespace noah::strings

namespace noah::settings {

Settings& current() {
    return s_settings;
}

void load() {
    std::string p = configFilePath(false);
    FILE* f = std::fopen(p.c_str(), "rb");
    if (!f) {
        noah::bindings::load();
        return;
    }

    bool explicitAspect = false;
    char lineBuf[512];
    while (std::fgets(lineBuf, sizeof(lineBuf), f)) {
        std::string line = trim(lineBuf);
        if (line.empty() || line[0] == '#' || line[0] == ';' || line[0] == '[') continue;
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string k = toLower(trim(line.substr(0, eq)));
        std::string v = trim(line.substr(eq + 1));

        if (k == "fullscreen") {
            s_settings.fullscreen = parseBool(v, s_settings.fullscreen);
        } else if (k == "width") {
            s_settings.windowWidth = std::max(640, std::atoi(v.c_str()));
        } else if (k == "height") {
            s_settings.windowHeight = std::max(480, std::atoi(v.c_str()));
        } else if (k == "aspect") {
            std::string l = toLower(v);
            if (l == "16:9" || l == "16x9" || l == "widescreen") {
                s_settings.aspect = AspectRatio::Ratio16x9;
                explicitAspect = true;
            } else if (l == "4:3" || l == "4x3") {
                s_settings.aspect = AspectRatio::Ratio4x3;
                explicitAspect = true;
            }
        } else if (k == "ui_scale") {
            int sc = std::atoi(v.c_str());
            s_settings.uiScale = std::clamp(sc > 0 ? sc : 1, 1, 4);
        } else if (k == "filter") {
            std::string l = toLower(v);
            FilterMode fm = (l == "linear" || l == "1") ? FilterMode::Linear : FilterMode::Nearest;
            s_settings.textureFilter = fm;
            s_settings.spriteFilter  = fm;
        } else if (k == "texture_filter") {
            std::string l = toLower(v);
            s_settings.textureFilter = (l == "linear" || l == "1") ? FilterMode::Linear : FilterMode::Nearest;
        } else if (k == "sprite_filter") {
            std::string l = toLower(v);
            s_settings.spriteFilter = (l == "linear" || l == "1") ? FilterMode::Linear : FilterMode::Nearest;
        } else if (k == "monitor") {
            s_settings.monitor = std::max(0, std::atoi(v.c_str()));
        } else if (k == "vsync") {
            s_settings.vsync = parseBool(v, s_settings.vsync);
        } else if (k == "show_fps") {
            s_settings.showFps = parseBool(v, s_settings.showFps);
        } else if (k == "fps") {
            s_settings.fps = std::clamp(std::atoi(v.c_str()), 15, 240);
        } else if (k == "sound") {
            s_settings.soundEnabled = parseBool(v, s_settings.soundEnabled);
        } else if (k == "music") {
            s_settings.musicEnabled = parseBool(v, s_settings.musicEnabled);
        } else if (k == "sfx_volume") {
            s_settings.sfxVolume = std::clamp(std::atoi(v.c_str()), 0, 100);
        } else if (k == "music_volume") {
            s_settings.musicVolume = std::clamp(std::atoi(v.c_str()), 0, 100);
        } else if (k == "fog") {
            s_settings.fogEnabled = parseBool(v, s_settings.fogEnabled);
        } else if (k == "field_cursor") {
            s_settings.fieldCursor = parseBool(v, s_settings.fieldCursor);
        } else if (k == "uppercase") {
            s_settings.scriptUppercase = parseBool(v, s_settings.scriptUppercase);
        } else if (k == "word_wrap") {
            s_settings.wordWrapLookahead = parseBool(v, s_settings.wordWrapLookahead);
        } else if (k == "auto_run") {
            s_settings.autoRun = parseBool(v, s_settings.autoRun);
        } else if (k == "arctools_live") {
            s_settings.arctoolsLive = parseBool(v, s_settings.arctoolsLive);
        }
    }
    std::fclose(f);
    noah::bindings::load();
    if (!explicitAspect) {
        s_settings.aspect = (s_settings.windowWidth * 3 == s_settings.windowHeight * 4)
                                ? AspectRatio::Ratio4x3
                                : AspectRatio::Ratio16x9;
    }
}

void save() {
    std::string p = configFilePath(true);
    FILE* f = std::fopen(p.c_str(), "wb");
    if (!f) return;

    const char* aspectStr    = (s_settings.aspect == AspectRatio::Ratio16x9) ? "16:9" : "4:3";
    const char* texFilterStr = (s_settings.textureFilter == FilterMode::Linear) ? "linear" : "nearest";
    const char* sprFilterStr = (s_settings.spriteFilter  == FilterMode::Linear) ? "linear" : "nearest";

    std::fprintf(f,
        "# NOAH configuration\n"
        "[display]\n"
        "fullscreen = %s\n"
        "monitor = %d\n"
        "aspect = %s\n"
        "width = %d\n"
        "height = %d\n"
        "ui_scale = %d\n"
        "texture_filter = %s\n"
        "sprite_filter = %s\n"
        "vsync = %s\n"
        "show_fps = %s\n"
        "fps = %d\n"
        "fog = %s\n"
        "field_cursor = %s\n"
        "uppercase = %s\n"
        "word_wrap = %s\n"
        "auto_run = %s\n"
        "\n"
        "[audio]\n"
        "sound = %s\n"
        "music = %s\n"
        "sfx_volume = %d\n"
        "music_volume = %d\n"
        "\n"
        "[arctools]\n"
        "arctools_live = %s\n",
        s_settings.fullscreen ? "true" : "false",
        s_settings.monitor,
        aspectStr,
        s_settings.windowWidth,
        s_settings.windowHeight,
        s_settings.uiScale,
        texFilterStr,
        sprFilterStr,
        s_settings.vsync ? "true" : "false",
        s_settings.showFps ? "true" : "false",
        s_settings.fps,
        s_settings.fogEnabled ? "true" : "false",
        s_settings.fieldCursor ? "true" : "false",
        s_settings.scriptUppercase ? "true" : "false",
        s_settings.wordWrapLookahead ? "true" : "false",
        s_settings.autoRun ? "true" : "false",
        s_settings.soundEnabled ? "true" : "false",
        s_settings.musicEnabled ? "true" : "false",
        s_settings.sfxVolume,
        s_settings.musicVolume,
        s_settings.arctoolsLive ? "true" : "false");
    std::fclose(f);
}

namespace {

int getDisplayCount() {
    int count = 0;
    SDL_DisplayID* ids = SDL_GetDisplays(&count);
    SDL_free(ids);
    return count > 0 ? count : 1;
}

// Left to right, then top to bottom, so the number matches the desktop order.
void orderDisplays(SDL_DisplayID* ids, int count) {
    std::sort(ids, ids + count, [](SDL_DisplayID a, SDL_DisplayID b) {
        SDL_Rect ba{}, bb{};
        SDL_GetDisplayBounds(a, &ba);
        SDL_GetDisplayBounds(b, &bb);
        if (ba.x != bb.x) return ba.x < bb.x;
        return ba.y < bb.y;
    });
}

SDL_DisplayID getDisplayIdAt(int index) {
    int count = 0;
    SDL_DisplayID* ids = SDL_GetDisplays(&count);
    SDL_DisplayID res = 0;
    if (ids && count > 0) {
        int clamped = std::clamp(index, 0, count - 1);
        res = ids[clamped];
    }
    SDL_free(ids);
    return res;
}

int desktopNumber(SDL_DisplayID* ids, int count, int index) {
    SDL_DisplayID id = ids[index];
    orderDisplays(ids, count);
    for (int i = 0; i < count; i++) {
        if (ids[i] == id) return i + 1;
    }
    return index + 1;
}

std::string trimDisplayName(std::string s) {
    while (!s.empty() && (s.back() == ' ' || s.back() == '\n' || s.back() == '\r')) s.pop_back();
    size_t i = 0;
    while (i < s.size() && s[i] == ' ') i++;
    return s.substr(i);
}

#if defined(__linux__)
void collectEdidModels(std::vector<std::string>& models) {
    DIR* dir = opendir("/sys/class/drm");
    if (!dir) return;
    while (dirent* ent = readdir(dir)) {
        if (ent->d_name[0] == '.') continue;
        std::string path = std::string("/sys/class/drm/") + ent->d_name + "/edid";
        FILE* f = std::fopen(path.c_str(), "rb");
        if (!f) continue;
        unsigned char edid[128];
        size_t n = std::fread(edid, 1, sizeof(edid), f);
        std::fclose(f);
        if (n < sizeof(edid)) continue;
        for (int d = 0; d < 4; d++) {
            const unsigned char* b = edid + 54 + d * 18;
            if (b[0] || b[1] || b[3] != 0xfc) continue;
            std::string model(reinterpret_cast<const char*>(b + 5), 13);
            size_t cut = model.find('\n');
            if (cut != std::string::npos) model.resize(cut);
            model = trimDisplayName(model);
            if (!model.empty()) models.push_back(model);
        }
    }
    closedir(dir);
}
#endif

std::string displayModel(const char* name) {
    std::string full = trimDisplayName(name);
    // SDL on X11 appends the diagonal size, as in 28".
    if (full.size() > 2 && full.back() == '"') {
        size_t q = full.size() - 1;
        size_t d = q;
        while (d > 0 && full[d - 1] >= '0' && full[d - 1] <= '9') d--;
        if (d < q && d > 0 && full[d - 1] == ' ') full = trimDisplayName(full.substr(0, d - 1));
    }
#if defined(__linux__)
    std::vector<std::string> models;
    collectEdidModels(models);
    std::string best;
    for (const std::string& model : models) {
        if (model.size() > full.size() || model.size() <= best.size()) continue;
        if (full.compare(full.size() - model.size(), model.size(), model) != 0) continue;
        if (full.size() != model.size() && full[full.size() - model.size() - 1] != ' ') continue;
        best = model;
    }
    if (!best.empty()) return best;
#endif
    return full;
}

std::string formatDisplayLabel(int index) {
    int count = 0;
    SDL_DisplayID* ids = SDL_GetDisplays(&count);
    if (!ids || count <= 0) {
        SDL_free(ids);
        return "1";
    }
    int clamped = std::clamp(index, 0, count - 1);
    SDL_DisplayID id = ids[clamped];
    int number = desktopNumber(ids, count, clamped);
    SDL_free(ids);
    char buf[128];
    const char* name = SDL_GetDisplayName(id);
    std::string model = (name && name[0]) ? displayModel(name) : std::string();
    if (!model.empty())
        std::snprintf(buf, sizeof(buf), "%d: %s", number, model.c_str());
    else
        std::snprintf(buf, sizeof(buf), "%d", number);
    return buf;
}

} // namespace

void applyLive() {
    if (SDL_Window* win = SDL_GL_GetCurrentWindow()) {
        bool isFs = (SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN) != 0;
        SDL_DisplayID targetDisp = getDisplayIdAt(s_settings.monitor);
        SDL_DisplayID curDisp = SDL_GetDisplayForWindow(win);
        if (targetDisp != 0 && curDisp != 0 && targetDisp != curDisp) {
            SDL_Rect bounds{};
            if (SDL_GetDisplayBounds(targetDisp, &bounds)) {
                if (isFs) {
                    SDL_SetWindowFullscreen(win, false);
                    isFs = false;
                }
                int cw = s_settings.windowWidth;
                int ch = s_settings.windowHeight;
                SDL_GetWindowSize(win, &cw, &ch);
                int px = bounds.x + std::max(0, (bounds.w - cw) / 2);
                int py = bounds.y + std::max(0, (bounds.h - ch) / 2);
                SDL_SetWindowPosition(win, px, py);
            }
        }
        if (isFs != s_settings.fullscreen) {
            SDL_SetWindowFullscreen(win, s_settings.fullscreen);
        }
        if (!s_settings.fullscreen) {
            int curW = 0, curH = 0;
            SDL_GetWindowSize(win, &curW, &curH);
            if (curW != s_settings.windowWidth || curH != s_settings.windowHeight) {
                float mx = 0.0f, my = 0.0f;
                SDL_GetMouseState(&mx, &my);
                float offX = mx - static_cast<float>(curW) * 0.5f;
                float offY = my - static_cast<float>(curH) * 0.5f;
                SDL_SetWindowSize(win, s_settings.windowWidth, s_settings.windowHeight);
                float newX = std::clamp(static_cast<float>(s_settings.windowWidth) * 0.5f + offX,
                                        0.0f, static_cast<float>(s_settings.windowWidth - 1));
                float newY = std::clamp(static_cast<float>(s_settings.windowHeight) * 0.5f + offY,
                                        0.0f, static_cast<float>(s_settings.windowHeight - 1));
                SDL_WarpMouseInWindow(win, newX, newY);
            }
        }
        SDL_GL_SetSwapInterval(s_settings.vsync ? 1 : 0);
    }

    SetFrameRate(s_settings.fps);
    g_useSound = s_settings.soundEnabled ? 1 : 0;
    noah::audio::setMusicEnabled(s_settings.musicEnabled);
    noah::audio::setSfxVolume(s_settings.sfxVolume / 100.0f);
    noah::audio::setMusicVolume(s_settings.musicVolume / 100.0f);
}

void computeViewport(int fbW, int fbH, int& vx, int& vy, int& vw, int& vh) {
    if (fbW <= 0) fbW = 640;
    if (fbH <= 0) fbH = 480;

    // 16:9 fills the window/monitor; 4:3 pillarboxes/letterboxes when the
    // framebuffer is not 4:3 (e.g. fullscreen on a 16:9 monitor or maximized).
    if (s_settings.aspect == AspectRatio::Ratio16x9) {
        vx = 0; vy = 0; vw = fbW; vh = fbH;
        return;
    }

    if (fbW * 3 > fbH * 4) {
        vh = fbH;
        vw = (fbH * 4) / 3;
    } else if (fbW * 3 < fbH * 4) {
        vw = fbW;
        vh = (fbW * 3) / 4;
    } else {
        vx = 0; vy = 0; vw = fbW; vh = fbH;
        return;
    }
    vx = (fbW - vw) / 2;
    vy = (fbH - vh) / 2;
}

void computeLogicalResolution(int vw, int vh, int& lw, int& lh) {
    if (vw <= 0) vw = 640;
    if (vh <= 0) vh = 480;

    // Whole-integer UI scale ONLY (1, 2, 3, 4). Pick the highest integer k <= uiScale
    // that keeps logical resolution >= 640x480 so the Diary and HUD always fit.
    int k = std::clamp(s_settings.uiScale, 1, 4);
    while (k > 1 && (vw / k < 640 || vh / k < 480)) {
        --k;
    }
    lw = std::max(640, vw / k);
    lh = std::max(480, vh / k);
}

// --- Shared interactive Display / Audio panel ---

namespace {

constexpr int kDisplayRows = 14;
constexpr int kAudioRows   = 4;
constexpr int kTotalAudioRows = kDisplayRows + kAudioRows;

int maxUiScaleForCurrentViewport() {
    int fbW = s_settings.windowWidth;
    int fbH = s_settings.windowHeight;
    if (SDL_Window* win = SDL_GL_GetCurrentWindow()) {
        if (s_settings.fullscreen) {
            int pw = 0, ph = 0;
            SDL_GetWindowSizeInPixels(win, &pw, &ph);
            if (pw > 0 && ph > 0) {
                fbW = pw;
                fbH = ph;
            }
        } else {
            float dispScale = SDL_GetWindowDisplayScale(win);
            if (dispScale < 1.0f) dispScale = 1.0f;
            fbW = std::max(640, static_cast<int>(std::lround(s_settings.windowWidth * dispScale)));
            fbH = std::max(480, static_cast<int>(std::lround(s_settings.windowHeight * dispScale)));
        }
    }
    int vx = 0, vy = 0, vw = fbW, vh = fbH;
    computeViewport(fbW, fbH, vx, vy, vw, vh);
    return std::clamp(std::min(vw / 640, vh / 480), 1, 4);
}

void stepRow(int row, int delta) {
    Settings& s = s_settings;
    switch (row) {
    case 0: // Display mode
        s.fullscreen = !s.fullscreen;
        break;
    case 1: { // Monitor
        int count = getDisplayCount();
        if (count <= 1) return;
        s.monitor = (s.monitor + (delta >= 0 ? 1 : (count - 1))) % count;
        break;
    }
    case 2: { // Aspect ratio -> also resizes the window to matching aspect!
        s.aspect = (s.aspect == AspectRatio::Ratio4x3) ? AspectRatio::Ratio16x9 : AspectRatio::Ratio4x3;
        const ResPreset* list = nullptr;
        int count = 0;
        getPresets(s.aspect, list, count);
        int idx = findClosestPreset(list, count, s.windowWidth, s.windowHeight);
        s.windowWidth  = list[idx].w;
        s.windowHeight = list[idx].h;
        break;
    }
    case 3: { // Resolution (windowed only)
        if (s.fullscreen) return;
        const ResPreset* list = nullptr;
        int count = 0;
        getPresets(s.aspect, list, count);
        int idx = findClosestPreset(list, count, s.windowWidth, s.windowHeight);
        idx = (idx + (delta >= 0 ? 1 : (count - 1))) % count;
        s.windowWidth  = list[idx].w;
        s.windowHeight = list[idx].h;
        break;
    }
    case 4: { // UI Scale (whole integer only, bounded by current viewport)
        int maxK = maxUiScaleForCurrentViewport();
        if (maxK <= 1) return;
        int cur = std::clamp(s.uiScale, 1, maxK);
        int v = cur + (delta >= 0 ? 1 : -1);
        if (v < 1) v = maxK;
        if (v > maxK) v = 1;
        s.uiScale = v;
        break;
    }
    case 5: // VSync
        s.vsync = !s.vsync;
        break;
    case 6: // Texture Filtering
        s.textureFilter = (s.textureFilter == FilterMode::Nearest) ? FilterMode::Linear : FilterMode::Nearest;
        break;
    case 7: // Sprite Filtering
        s.spriteFilter = (s.spriteFilter == FilterMode::Nearest) ? FilterMode::Linear : FilterMode::Nearest;
        break;
    case 8: // Show FPS
        s.showFps = !s.showFps;
        break;
    case 9: // Fog
        s.fogEnabled = !s.fogEnabled;
        break;
    case 17: // Field cursor squares
        s.fieldCursor = !s.fieldCursor;
        break;
    case 10: // Uppercase
        s.scriptUppercase = !s.scriptUppercase;
        break;
    case 11: // Word Wrap
        s.wordWrapLookahead = !s.wordWrapLookahead;
        break;
    case 12: // Auto-Run
        s.autoRun = !s.autoRun;
        break;
    case 13: // Sound Effects toggle (Title Screen)
        s.soundEnabled = !s.soundEnabled;
        break;
    case 14: // SFX Volume (Title Screen)
        s.sfxVolume = std::clamp(s.sfxVolume + (delta >= 0 ? 5 : -5), 0, 100);
        break;
    case 15: // Music toggle (Title Screen)
        s.musicEnabled = !s.musicEnabled;
        break;
    case 16: // Music Volume (Title Screen)
        s.musicVolume = std::clamp(s.musicVolume + (delta >= 0 ? 5 : -5), 0, 100);
        break;
    default:
        return;
    }
    applyLive();
    save();
}

const char* rowLabel(int row, int optionRows) {
    switch (row) {
    case 0:  return strings::get("opt.display_mode",   "Display Mode");
    case 1:  return strings::get("opt.monitor",        "Monitor");
    case 2:  return strings::get("opt.aspect_ratio",   "Aspect Ratio");
    case 3:  return strings::get("opt.resolution",     "Resolution");
    case 4:  return strings::get("opt.ui_scale",       "UI Scale");
    case 5:  return strings::get("opt.vsync",          "VSync");
    case 6:  return strings::get("opt.tex_filtering",  "Texture Filtering");
    case 7:  return strings::get("opt.spr_filtering",  "Sprite Filtering");
    case 8:  return strings::get("opt.show_fps",       "Show FPS");
    case 9:  return strings::get("opt.fog",            "Fog");
    case 17: return strings::get("opt.field_cursor",   "Cursor Squares");
    case 10: return strings::get("opt.uppercase",      "Uppercase");
    case 11: return strings::get("opt.word_wrap",      "Word Wrap");
    case 12: return strings::get("opt.auto_run",       "Auto-Run");
    case 13: return strings::get("opt.sfx",            "Sound Effects");
    case 14: return strings::get("opt.sfx_volume",     "SFX Volume");
    case 15: return strings::get("opt.music",          "Music");
    case 16: return strings::get("opt.music_volume",   "Music Volume");
    default: return strings::get("opt.back",           "Back");
    }
}

std::string rowValue(int row) {
    const Settings& s = s_settings;
    char buf[64];
    switch (row) {
    case 1:
        return formatDisplayLabel(s.monitor);
    case 3:
        if (s.fullscreen) {
            int fbW = 0, fbH = 0;
            if (SDL_Window* win = SDL_GL_GetCurrentWindow()) {
                SDL_GetWindowSizeInPixels(win, &fbW, &fbH);
            }
            if (fbW > 0 && fbH > 0) {
                std::snprintf(buf, sizeof(buf), "Native %dx%d", fbW, fbH);
                return buf;
            }
            return strings::get("val.native", "Native");
        }
        std::snprintf(buf, sizeof(buf), "%dx%d", s.windowWidth, s.windowHeight);
        return buf;
    default:
        return "";
    }
}

enum class RowKind { Radio2, ScaleMulti, Stepper, RopeSlider };

RowKind rowKind(int row) {
    switch (row) {
    case 0: case 2: case 5: case 6: case 7: case 8: case 9: case 10: case 11: case 12: case 13: case 15: case 17:
        return RowKind::Radio2;
    case 4:
        return RowKind::ScaleMulti;
    case 14: case 16:
        return RowKind::RopeSlider;
    default:
        return RowKind::Stepper;
    }
}

void radio2Labels(int row, const char*& a, const char*& b, int& active) {
    const Settings& s = s_settings;
    switch (row) {
    case 0:
        a = strings::get("val.windowed", "Windowed");
        b = strings::get("val.fullscreen", "Fullscreen");
        active = s.fullscreen ? 1 : 0;
        break;
    case 2:
        a = strings::get("val.aspect_4x3", "4:3");
        b = strings::get("val.aspect_16x9", "16:9");
        active = (s.aspect == AspectRatio::Ratio16x9) ? 1 : 0;
        break;
    case 5:
        a = strings::get("val.on", "On");
        b = strings::get("val.off", "Off");
        active = s.vsync ? 0 : 1;
        break;
    case 6:
        a = strings::get("val.nearest", "Nearest");
        b = strings::get("val.linear", "Linear");
        active = (s.textureFilter == FilterMode::Linear) ? 1 : 0;
        break;
    case 7:
        a = strings::get("val.nearest", "Nearest");
        b = strings::get("val.linear", "Linear");
        active = (s.spriteFilter == FilterMode::Linear) ? 1 : 0;
        break;
    case 8:
        a = strings::get("val.on", "On");
        b = strings::get("val.off", "Off");
        active = s.showFps ? 0 : 1;
        break;
    case 9:
        a = strings::get("val.on", "On");
        b = strings::get("val.off", "Off");
        active = s.fogEnabled ? 0 : 1;
        break;
    case 17:
        a = strings::get("val.on", "On");
        b = strings::get("val.off", "Off");
        active = s.fieldCursor ? 0 : 1;
        break;
    case 10:
        a = strings::get("val.on", "On");
        b = strings::get("val.off", "Off");
        active = s.scriptUppercase ? 0 : 1;
        break;
    case 11:
        a = strings::get("val.on", "On");
        b = strings::get("val.off", "Off");
        active = s.wordWrapLookahead ? 0 : 1;
        break;
    case 12:
        a = strings::get("val.on", "On");
        b = strings::get("val.off", "Off");
        active = s.autoRun ? 0 : 1;
        break;
    case 13:
        a = strings::get("val.on", "On");
        b = strings::get("val.off", "Off");
        active = s.soundEnabled ? 0 : 1;
        break;
    case 15:
        a = strings::get("val.on", "On");
        b = strings::get("val.off", "Off");
        active = s.musicEnabled ? 0 : 1;
        break;
    default:
        a = ""; b = ""; active = 0;
        break;
    }
}

void setRadio2(int row, int choice) {
    Settings& s = s_settings;
    switch (row) {
    case 0:
        if (s.fullscreen == (choice == 1)) return;
        s.fullscreen = (choice == 1);
        break;
    case 2: {
        AspectRatio target = (choice == 1) ? AspectRatio::Ratio16x9 : AspectRatio::Ratio4x3;
        if (s.aspect == target) return;
        s.aspect = target;
        const ResPreset* list = nullptr;
        int count = 0;
        getPresets(s.aspect, list, count);
        int idx = findClosestPreset(list, count, s.windowWidth, s.windowHeight);
        s.windowWidth  = list[idx].w;
        s.windowHeight = list[idx].h;
        break;
    }
    case 5:
        if (s.vsync == (choice == 0)) return;
        s.vsync = (choice == 0);
        break;
    case 6: {
        FilterMode target = (choice == 1) ? FilterMode::Linear : FilterMode::Nearest;
        if (s.textureFilter == target) return;
        s.textureFilter = target;
        break;
    }
    case 7: {
        FilterMode target = (choice == 1) ? FilterMode::Linear : FilterMode::Nearest;
        if (s.spriteFilter == target) return;
        s.spriteFilter = target;
        break;
    }
    case 8:
        if (s.showFps == (choice == 0)) return;
        s.showFps = (choice == 0);
        break;
    case 9:
        if (s.fogEnabled == (choice == 0)) return;
        s.fogEnabled = (choice == 0);
        break;
    case 17:
        if (s.fieldCursor == (choice == 0)) return;
        s.fieldCursor = (choice == 0);
        break;
    case 10:
        if (s.scriptUppercase == (choice == 0)) return;
        s.scriptUppercase = (choice == 0);
        break;
    case 11:
        if (s.wordWrapLookahead == (choice == 0)) return;
        s.wordWrapLookahead = (choice == 0);
        break;
    case 12:
        if (s.autoRun == (choice == 0)) return;
        s.autoRun = (choice == 0);
        break;
    case 13:
        if (s.soundEnabled == (choice == 0)) return;
        s.soundEnabled = (choice == 0);
        break;
    case 15:
        if (s.musicEnabled == (choice == 0)) return;
        s.musicEnabled = (choice == 0);
        break;
    default:
        return;
    }
    applyLive();
    save();
}

int getRopeVolume(int row) {
    return (row == 14) ? s_settings.sfxVolume : s_settings.musicVolume;
}

void setRopeVolume(int row, int vol) {
    vol = std::clamp(vol, 0, 100);
    int& dst = (row == 14) ? s_settings.sfxVolume : s_settings.musicVolume;
    if (dst == vol) return;
    dst = vol;
    applyLive();
    save();
}

bool isRowDisabled(int row) {
    if (row == 1 && getDisplayCount() <= 1) return true;
    if (row == 3 && s_settings.fullscreen) return true;
    if (row == 4 && maxUiScaleForCurrentViewport() <= 1) return true;
    return false;
}

struct PanelLayout {
    int optionRows;
    int totalRows;
    bool hideAutoRun;
    int rowH;
    int startY;
    int labelX;
    int ctrlLeft;
    int ctrlRight;
    int radioCol2Off;
    int ropeLen;
};


int sourceRow(const PanelLayout& L, int visual) {
    // Diary Display: Resolution before Aspect Ratio, Cursor Squares above Fog, Show FPS last.
    static const int diary[] = {0, 1, 3, 2, 4, 5, 6, 7, 17, 9, 8};
    // Tab and title follow the Diary: General rows, then Display, Show FPS last.
    static const int full[] = {16, 14, 15, 13, 12, 10, 11, 0, 1, 3, 2, 4, 5, 6, 7, 17, 9, 8};
    if (visual < 0) return visual;
    if (L.hideAutoRun) {
        if (visual < (int)(sizeof(diary) / sizeof(diary[0]))) return diary[visual];
        return visual;
    }
    if (visual < (int)(sizeof(full) / sizeof(full[0]))) return full[visual];
    return visual;
}

PanelLayout computeLayout(int x, int y, int w, bool showBack, bool includeAudio, bool hideAutoRun = false) {
    PanelLayout L{};
    L.optionRows   = includeAudio ? kTotalAudioRows : kDisplayRows;
    L.hideAutoRun = hideAutoRun;
    if (hideAutoRun) L.optionRows = 11;
    L.totalRows    = showBack ? (L.optionRows + 1) : L.optionRows;
    L.rowH         = 18;
    L.startY       = y + 26;
    L.labelX       = x + 14;
    L.ctrlLeft     = x + 170;
    L.ctrlRight    = x + w - 16;
    L.radioCol2Off = std::max(118, (L.ctrlRight - L.ctrlLeft) / 2);
    // Horizontal rope slider length is a multiple of 20px (0x14), matching UIScrollBar.
    int avail      = std::max(120, (L.ctrlRight - L.ctrlLeft) - 20);
    L.ropeLen      = (avail / 20) * 20;
    if (L.ropeLen > 220) L.ropeLen = 220;
    return L;
}

} // namespace

bool updatePanel(PanelState& state, int x, int y, int w, int /*h*/,
                 bool allowBack, bool handleKeyboard, bool includeAudio, bool hideAutoRun) {
    const PanelLayout L = computeLayout(x, y, w, allowBack, includeAudio, hideAutoRun);
    if (state.selected >= L.totalRows) state.selected = 0;

    int mx = g_mouse.GetX();
    int my = g_mouse.GetY();
    int lb = g_mouse.GetLeftButton();

    // Handle active rope slider drag even if cursor moves slightly outside the row
    if (state.dragRow >= 0) {
        if (lb == KEY_HELD || lb == KEY_PRESSED) {
            int ropeX = L.ctrlLeft + 8;
            int trackW = std::max(1, L.ropeLen - 20);
            int rel = std::clamp(mx - ropeX - 10, 0, trackW);
            int vol = (rel * 100 + trackW / 2) / trackW;
            setRopeVolume(state.dragRow, vol);
            return false;
        } else {
            state.dragRow = -1;
        }
    }

    if (mx >= x && mx <= x + w && my >= L.startY && my < L.startY + L.totalRows * L.rowH) {
        int hit = (my - L.startY) / L.rowH;
        if (hit >= 0 && hit < L.totalRows) {
            state.selected = hit;
            int row = sourceRow(L, hit);
            if (lb == KEY_PRESSED) {
                if (allowBack && hit == L.optionRows) {
                    return true;
                }
                if (hit < L.optionRows && !isRowDisabled(row)) {
                    RowKind kind = rowKind(row);
                    if (kind == RowKind::Radio2) {
                        if (mx >= L.ctrlLeft - 6) {
                            int choice = (mx < L.ctrlLeft + L.radioCol2Off - 6) ? 0 : 1;
                            setRadio2(row, choice);
                        } else {
                            stepRow(row, 1);
                        }
                    } else if (kind == RowKind::ScaleMulti) {
                        int maxK = maxUiScaleForCurrentViewport();
                        if (mx <= L.ctrlLeft + 22) {
                            stepRow(row, -1);
                        } else if (mx >= L.ctrlRight - 22) {
                            stepRow(row, 1);
                        } else if (maxK > 1) {
                            int innerL = L.ctrlLeft + 24;
                            int innerW = std::max(1, (L.ctrlRight - 24) - innerL);
                            int slot = std::clamp((mx - innerL) * maxK / innerW, 0, maxK - 1);
                            s_settings.uiScale = slot + 1;
                            applyLive();
                            save();
                        }
                    } else if (kind == RowKind::RopeSlider) {
                        int ropeX = L.ctrlLeft + 8;
                        int trackW = std::max(1, L.ropeLen - 20);
                        int rel = std::clamp(mx - ropeX - 10, 0, trackW);
                        int vol = (rel * 100 + trackW / 2) / trackW;
                        setRopeVolume(row, vol);
                        state.dragRow = row;
                    } else {
                        int mid = (L.ctrlLeft + L.ctrlRight) / 2;
                        stepRow(row, (mx < mid) ? -1 : 1);
                    }
                }
            } else if (g_mouse.GetRightButton() == KEY_PRESSED && hit < L.optionRows) {
                if (!isRowDisabled(row)) stepRow(row, -1);
            }
        }
    }

    if (handleKeyboard) {
        if (state.keyCooldown > 0) --state.keyCooldown;

        if (IsActionDown(ACTION_CANCEL)) {
            state.dragRow = -1;
            return true;
        }
        if (state.keyCooldown == 0 && g_keyPad) {
            if (g_keyPad->GetButton(BUTTON_UP) == KEY_PRESSED) {
                state.selected = (state.selected + L.totalRows - 1) % L.totalRows;
                state.keyCooldown = 4;
            } else if (g_keyPad->GetButton(BUTTON_DOWN) == KEY_PRESSED) {
                state.selected = (state.selected + 1) % L.totalRows;
                state.keyCooldown = 4;
            } else if (g_keyPad->GetButton(BUTTON_LEFT) == KEY_PRESSED && state.selected < L.optionRows) {
                int row = sourceRow(L, state.selected);
                if (!isRowDisabled(row)) stepRow(row, -1);
                state.keyCooldown = 4;
            } else if (g_keyPad->GetButton(BUTTON_RIGHT) == KEY_PRESSED && state.selected < L.optionRows) {
                int row = sourceRow(L, state.selected);
                if (!isRowDisabled(row)) stepRow(row, 1);
                state.keyCooldown = 4;
            } else if (g_keyPad->GetButton(BUTTON_ACTION0) == KEY_PRESSED || IsActionDown(ACTION_CONFIRM)) {
                if (allowBack && state.selected == L.optionRows) {
                    state.dragRow = -1;
                    return true;
                }
                if (state.selected < L.optionRows && !isRowDisabled(sourceRow(L, state.selected))) {
                    stepRow(sourceRow(L, state.selected), 1);
                    state.keyCooldown = 8;
                }
            }
        }
    }
    return false;
}

void drawPanel2d(CRC* rc, const PanelState& state, int x, int y, int w, int /*h*/,
                 bool showBack, PanelTheme theme, bool includeAudio, bool hideAutoRun) {
    if (!rc) return;
    const PanelLayout L = computeLayout(x, y, w, showBack, includeAudio, hideAutoRun);

    const bool diary = (theme == PanelTheme::DiaryParchment);
    const int hdrR = diary ? 0x68 : 0x10;
    const int hdrG = diary ? 0x45 : 0x10;
    const int hdrB = diary ? 0x18 : 0x10;

    const int lblR = diary ? 0x95 : 0x18;
    const int lblG = diary ? 0x6D : 0x18;
    const int lblB = diary ? 0x36 : 0x18;

    const int valR = diary ? 0x5A : 0x20;
    const int valG = diary ? 0x36 : 0x20;
    const int valB = diary ? 0x14 : 0x20;

    const int dimR = diary ? 0xBC : 0x88;
    const int dimG = diary ? 0xA2 : 0x88;
    const int dimB = diary ? 0x74 : 0x88;

    const int selR = diary ? 0x4A : 0xA8;
    const int selG = diary ? 0x22 : 0x18;
    const int selB = diary ? 0x0A : 0x18;

    const DWORD hiTop = diary ? 0x2E956D36u : 0x30B09850u;
    const DWORD hiBot = diary ? 0x1E956D36u : 0x20907838u;

    const char* title = includeAudio
        ? strings::get("opt.title", "Display / Audio Options")
        : strings::get("opt.display_title", "Display Options");
    if (!hideAutoRun)
        rc->DrawString(L.labelX, y + 4, title, 0, hdrR, hdrG, hdrB);

    for (int i = 0; i < L.totalRows; ++i) {
        int ry = L.startY + i * L.rowH;
        bool sel = (i == state.selected);
        int src = i < L.optionRows ? sourceRow(L, i) : i;
        bool disabled = (i < L.optionRows) && isRowDisabled(src);

        if (sel) {
            RECT hi{x + 6, ry - 1, x + w - 6, ry + L.rowH - 2};
            rc->FillRect(&hi, hiTop, hiBot);
        }

        const char* lbl = rowLabel(src, i >= L.optionRows ? src : L.optionRows + 1);
        int lr = disabled ? dimR : (sel ? selR : lblR);
        int lg = disabled ? dimG : (sel ? selG : lblG);
        int lb = disabled ? dimB : (sel ? selB : lblB);
        rc->DrawString(L.labelX, ry + 1, lbl, 0, lr, lg, lb);

        if (i >= L.optionRows) continue;

        RowKind kind = rowKind(src);
        if (kind == RowKind::Radio2) {
            const char* optA = "";
            const char* optB = "";
            int active = 0;
            radio2Labels(src, optA, optB, active);
            int r0 = (active == 0) ? valR : dimR;
            int g0 = (active == 0) ? valG : dimG;
            int b0 = (active == 0) ? valB : dimB;
            int r1 = (active == 1) ? valR : dimR;
            int g1 = (active == 1) ? valG : dimG;
            int b1 = (active == 1) ? valB : dimB;
            rc->DrawString(L.ctrlLeft + 24, ry + 1, optA, 0, r0, g0, b0);
            rc->DrawString(L.ctrlLeft + L.radioCol2Off + 24, ry + 1, optB, 0, r1, g1, b1);
        } else if (kind == RowKind::ScaleMulti) {
            int maxK = maxUiScaleForCurrentViewport();
            int eff  = std::clamp(s_settings.uiScale, 1, maxK);
            int innerL = L.ctrlLeft + 24;
            int innerW = std::max(1, (L.ctrlRight - 24) - innerL);
            for (int k = 1; k <= maxK; ++k) {
                char buf[8];
                std::snprintf(buf, sizeof(buf), "%dx", k);
                int slotW = innerW / maxK;
                int sx = innerL + (k - 1) * slotW + std::max(0, (slotW - 18) / 2);
                bool on = (k == eff);
                rc->DrawString(sx, ry + 1, buf, 0,
                               on ? valR : dimR, on ? valG : dimG, on ? valB : dimB);
            }
        } else if (kind == RowKind::RopeSlider) {
            // Native rope slider is drawn in drawPanel3d (no text value needed)
        } else {
            std::string val = rowValue(src);
            int vr = disabled ? dimR : valR;
            int vg = disabled ? dimG : valG;
            int vb = disabled ? dimB : valB;
            int innerL = disabled ? L.ctrlLeft : (L.ctrlLeft + 24);
            int innerR = disabled ? L.ctrlRight : (L.ctrlRight - 24);
            int approxW = static_cast<int>(val.size()) * 8;
            int vx = innerL + std::max(0, ((innerR - innerL) - approxW) / 2);
            rc->DrawString(vx, ry + 1, val.c_str(), 0, vr, vg, vb);
        }
    }
}

void drawPanel3d(CRC* rc, const PanelState& state, int x, int y, int w, int /*h*/,
                 bool showBack, PanelTheme /*theme*/, bool includeAudio, bool hideAutoRun) {
    if (!rc) return;
    auto* act = reinterpret_cast<CActRes*>(GetResMgr()->Get("system\\widget.act"));
    auto* spr = reinterpret_cast<CSprRes*>(GetResMgr()->Get("system\\widget.spr"));
    if (!act || !spr) return;

    const PanelLayout L = computeLayout(x, y, w, showBack, includeAudio, hideAutoRun);
    int mx = g_mouse.GetX();
    int my = g_mouse.GetY();

    for (int i = 0; i < L.optionRows; ++i) {
        int ry = L.startY + i * L.rowH;
        int src = sourceRow(L, i);
        bool disabled = isRowDisabled(src);
        RowKind kind = rowKind(src);

        if (kind == RowKind::Radio2) {
            const char* optA = "";
            const char* optB = "";
            int active = 0;
            radio2Labels(src, optA, optB, active);
            rc->DrawAct(L.ctrlLeft + 8, ry + 1, act, spr, 4, active == 0 ? 1 : 0, 1.0f, 0, 0xFFFFFFFF, 1);
            rc->DrawAct(L.ctrlLeft + L.radioCol2Off + 8, ry + 1, act, spr, 4, active == 1 ? 1 : 0, 1.0f, 0, 0xFFFFFFFF, 1);
        } else if (kind == RowKind::RopeSlider) {
            // Exact native horizontal rope slider from UIScrollBar::Draw3d
            int ropeX = L.ctrlLeft + 8;
            int ropeY = ry + 9;
            int vol = getRopeVolume(src);
            int thumbX = static_cast<int>((L.ropeLen - 20) * (vol / 100.0f));
            int j = 0;
            for (; j < thumbX; j += 20)
                rc->DrawAct(ropeX + j, ropeY, act, spr, 6, 1, 1.0f, 0, 0xFFFFFFFF, 1);
            for (; j < L.ropeLen; j += 20)
                rc->DrawAct(ropeX + j, ropeY, act, spr, 6, 0, 1.0f, 0, 0xFFFFFFFF, 1);
            rc->DrawAct(ropeX, ropeY, act, spr, 5, 0, 1.0f, 0, 0xFFFFFFFF, 1);
            rc->DrawAct(ropeX + L.ropeLen, ropeY, act, spr, 7, 0, 1.0f, 0, 0xFFFFFFFF, 1);
            int thumbMotion = (state.dragRow == src) ? 2 : 0;
            rc->DrawAct(ropeX + thumbX, ropeY, act, spr, 8, thumbMotion, 1.0f, 0, 0xFFFFFFFF, 1);
        } else if (!disabled) {
            int cy = ry + 8;
            int lx = L.ctrlLeft + 8;
            int rx = L.ctrlRight - 10;
            bool hovL = (mx >= lx - 10 && mx <= lx + 10 && my >= cy - 9 && my <= cy + 9);
            bool hovR = (mx >= rx - 10 && mx <= rx + 10 && my >= cy - 9 && my <= cy + 9);
            rc->DrawAct(lx, cy, act, spr, hovL ? 10 : 9, 0, 1.0f, 0, 0xFFFFFFFF, 1);
            rc->DrawAct(rx, cy, act, spr, hovR ? 10 : 9, 2, 1.0f, 0, 0xFFFFFFFF, 1);
        }
    }
}

static bool s_overlayToggleRequested = false;
static bool s_overlayActive          = false;

void requestOverlayToggle() {
    s_overlayToggleRequested = true;
}

bool consumeOverlayToggle() {
    bool was = s_overlayToggleRequested;
    s_overlayToggleRequested = false;
    return was;
}

bool isOverlayActive() {
    return s_overlayActive;
}

void setOverlayActive(bool active) {
    s_overlayActive = active;
}

bool redrawingBackground = false;
static BackgroundScreen s_backgroundScreen = BackgroundScreen::None;

void noteBackgroundScreen(BackgroundScreen screen) {
    s_backgroundScreen = screen;
}

BackgroundScreen backgroundScreen() {
    return s_backgroundScreen;
}

} // namespace settings
