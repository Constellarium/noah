#if !defined(_WIN32)
#define NOAH_NO_STDIO_WRAP

#include "Common.h"
#include <SDL3/SDL.h>
#include <dirent.h>
#include <cctype>
#include <sys/stat.h>
#include <unistd.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static bool matchWildcardCI(const char* pat, const char* str) {
    while (*pat) {
        if (*pat == '*') {
            while (*pat == '*') ++pat;
            if (!*pat) return true;
            while (*str) {
                if (matchWildcardCI(pat, str)) return true;
                ++str;
            }
            return false;
        }
        if (!*str) return false;
        if (*pat != '?' && std::tolower(static_cast<unsigned char>(*pat)) != std::tolower(static_cast<unsigned char>(*str)))
            return false;
        ++pat;
        ++str;
    }
    return *str == '\0';
}

struct PosixFindHandle {
    std::string dirPath;
    std::string pattern;
    std::vector<std::string> entries;
    size_t index = 0;
};

static void fillFindData(const std::string& dirPath, const std::string& name, WIN32_FIND_DATAA* out) {
    std::memset(out, 0, sizeof(*out));
    std::strncpy(out->cFileName, name.c_str(), MAX_PATH - 1);
    std::string full = dirPath + "/" + name;
    struct stat st {};
    if (stat(full.c_str(), &st) == 0) {
        if (S_ISDIR(st.st_mode))
            out->dwFileAttributes |= FILE_ATTRIBUTE_DIRECTORY;
        out->nFileSizeLow = static_cast<DWORD>(st.st_size & 0xFFFFFFFFu);
        out->nFileSizeHigh = static_cast<DWORD>((static_cast<uint64_t>(st.st_size) >> 32) & 0xFFFFFFFFu);
    }
}

HANDLE FindFirstFileA(const char* pattern, WIN32_FIND_DATAA* data) {
    if (!pattern || !data) return INVALID_HANDLE_VALUE;

    std::string p(pattern);
    for (char& c : p) {
        if (c == '\\') c = '/';
    }

    std::string dir = ".";
    std::string pat = p;
    size_t slash = p.rfind('/');
    if (slash != std::string::npos) {
        dir = (slash == 0) ? "/" : p.substr(0, slash);
        pat = p.substr(slash + 1);
    }
    if (pat == "*.*") pat = "*";

    DIR* d = opendir(dir.c_str());
    if (!d) return INVALID_HANDLE_VALUE;

    auto* h = new PosixFindHandle();
    h->dirPath = dir;
    h->pattern = pat;

    struct dirent* ent;
    while ((ent = readdir(d)) != nullptr) {
        if (matchWildcardCI(pat.c_str(), ent->d_name)) {
            h->entries.emplace_back(ent->d_name);
        }
    }
    closedir(d);

    if (h->entries.empty()) {
        delete h;
        return INVALID_HANDLE_VALUE;
    }

    fillFindData(h->dirPath, h->entries[0], data);
    h->index = 1;
    return static_cast<HANDLE>(h);
}

BOOL FindNextFileA(HANDLE handle, WIN32_FIND_DATAA* data) {
    if (!handle || handle == INVALID_HANDLE_VALUE || !data) return FALSE;
    auto* h = static_cast<PosixFindHandle*>(handle);
    if (h->index >= h->entries.size()) return FALSE;
    fillFindData(h->dirPath, h->entries[h->index++], data);
    return TRUE;
}

BOOL FindClose(HANDLE handle) {
    if (!handle || handle == INVALID_HANDLE_VALUE) return FALSE;
    delete static_cast<PosixFindHandle*>(handle);
    return TRUE;
}

extern "C" char* _getcwd(char* buf, int size) {
    return getcwd(buf, static_cast<size_t>(size));
}

int MessageBoxA(HWND /*hWnd*/, const char* text, const char* caption, UINT /*type*/) {
    std::fprintf(stderr, "[NOAH MessageBox] %s: %s\n", caption ? caption : "NOAH", text ? text : "");
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, caption ? caption : "NOAH", text ? text : "", nullptr);
    return 1;
}

bool __fastcall AssertFailed(const char* expr, const char* msg, const char* file, int line, bool* ignoreAlways) {
    std::fprintf(stderr, "[NOAH Assert] %s(%d): (%s) %s\n", file ? file : "?", line, expr ? expr : "?", msg ? msg : "");
    if (ignoreAlways) *ignoreAlways = true;
    return false;
}


DWORD timeGetTime() {
    return static_cast<DWORD>(SDL_GetTicks());
}

#include <filesystem>

static std::string resolveCaseInsensitivePosix(const char* rawPath, bool forWrite) {
    if (!rawPath || !*rawPath) return {};
    std::string norm(rawPath);
    for (char& ch : norm) {
        if (ch == '\\') ch = '/';
    }
    namespace fs = std::filesystem;
    fs::path p = fs::path(norm).lexically_normal();

    std::error_code ec;
    if (fs::exists(p, ec)) {
        return p.string();
    }

    fs::path cur = p.is_absolute() ? p.root_path() : fs::path(".");
    auto it = p.begin();
    if (p.is_absolute() && it != p.end()) ++it; // skip root

    std::vector<fs::path> parts;
    for (; it != p.end(); ++it) {
        if (*it == ".") continue;
        parts.push_back(*it);
    }

    for (size_t i = 0; i < parts.size(); ++i) {
        const std::string want = parts[i].string();
        fs::path direct = cur / want;
        if (fs::exists(direct, ec)) {
            cur = direct;
            continue;
        }
        bool matched = false;
        if (fs::is_directory(cur, ec)) {
            for (const auto& entry : fs::directory_iterator(cur, ec)) {
                std::string name = entry.path().filename().string();
                if (name.size() == want.size() &&
                    std::equal(name.begin(), name.end(), want.begin(), [](char a, char b) {
                        return std::tolower(static_cast<unsigned char>(a)) ==
                               std::tolower(static_cast<unsigned char>(b));
                    })) {
                    cur = entry.path();
                    matched = true;
                    break;
                }
            }
        }
        if (!matched) {
            // Append remaining components verbatim.
            for (size_t j = i; j < parts.size(); ++j) {
                cur /= parts[j];
            }
            break;
        }
    }

    if (forWrite && cur.has_parent_path()) {
        fs::create_directories(cur.parent_path(), ec);
    }
    return cur.string();
}

extern "C" FILE* noah_fopen(const char* path, const char* mode) {
    bool forWrite = mode && (std::strchr(mode, 'w') || std::strchr(mode, 'a') || std::strchr(mode, '+'));
    std::string resolved = resolveCaseInsensitivePosix(path, forWrite);
    if (resolved.empty()) return nullptr;
    return std::fopen(resolved.c_str(), mode);
}

extern "C" int noah_remove(const char* path) {
    std::string resolved = resolveCaseInsensitivePosix(path, false);
    if (resolved.empty()) return -1;
    return std::remove(resolved.c_str());
}

extern "C" int noah_access(const char* path, int mode) {
    std::string resolved = resolveCaseInsensitivePosix(path, false);
    if (resolved.empty()) return -1;
    return ::access(resolved.c_str(), mode);
}

extern "C" int noah_mkdir(const char* path) {
    std::string resolved = resolveCaseInsensitivePosix(path, false);
    if (resolved.empty()) return -1;
    std::error_code ec;
    if (std::filesystem::is_directory(resolved, ec)) return 0;
    return std::filesystem::create_directories(resolved, ec) ? 0 : -1;
}

namespace noah {
static std::string s_dataDir;

void setDataDir(const std::string& dir) {
    s_dataDir = dir;
}

std::string resolvePath(const char* rawPath, bool forWrite) {
    std::string p = resolveCaseInsensitivePosix(rawPath, forWrite);
    std::error_code ec;
    if (!p.empty() && std::filesystem::exists(p, ec)) {
        return p;
    }
    if (!forWrite && !s_dataDir.empty() && rawPath && rawPath[0] != '/' && rawPath[0] != '\\') {
        std::string combined = s_dataDir + rawPath;
        std::string alt = resolveCaseInsensitivePosix(combined.c_str(), false);
        if (!alt.empty() && std::filesystem::exists(alt, ec)) {
            return alt;
        }
    }
    return p;
}
} // namespace noah

#else
#include <string>
#include <direct.h>

namespace noah {
static std::string s_dataDir;

void setDataDir(const std::string& dir) {
    s_dataDir = dir;
    if (!dir.empty()) {
        _chdir(dir.c_str());
    }
}

std::string resolvePath(const char* rawPath, bool /*forWrite*/) {
    if (!rawPath || !*rawPath) return "";
    std::string p(rawPath);
    if (!s_dataDir.empty() && p.size() >= 2 && p[1] != ':' && p[0] != '\\' && p[0] != '/') {
        std::string sep = (s_dataDir.back() == '\\' || s_dataDir.back() == '/') ? "" : "\\";
        return s_dataDir + sep + p;
    }
    return p;
}
} // namespace noah
#endif
