#if !defined(_WIN32)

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

#endif

DWORD timeGetTime() {
    return static_cast<DWORD>(SDL_GetTicks());
}
