#include "platform/arctools_live.h"

#include "Common.h"
#include "File.h"
#include "DataFile.h"
#include "App.h"
#include "Texture.h"
#include "Ground.h"
#include "Attr.h"
#include "3dContext.h"
#include "WorldRes.h"
#include "ArcturusFrame.h"
#include "TextRes.h"
#include "ArcturusActor.h"
#include "Arcturus3dActor.h"
#include "Villager.h"
#include "FieldEnemy.h"
#include "TriggerZone.h"
#include "ParticleMaker.h"
#include "3dFieldModel.h"
#include "platform/settings.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <sys/stat.h>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#else
#include <errno.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <pwd.h>
#endif

namespace noah::arctools {
namespace {

struct Blob {
    std::vector<unsigned char> bytes;
};

std::map<std::string, Blob> s_project;
struct LiveBlob {
    Blob blob;
    unsigned seq = 0;
};
std::map<std::string, std::map<std::string, LiveBlob>> s_live;
unsigned s_seq = 0;
long long s_projectMtime = -1;
std::vector<std::string> s_changed;
std::string s_projectPath;
std::string s_title;
std::string s_openedDoc;
std::string s_rx;
bool s_enabled = false;
bool s_loadedFlag = false;

#ifdef _WIN32
HANDLE s_pipe = INVALID_HANDLE_VALUE;
#else
int s_fd = -1;
#endif
bool s_connected = false;
unsigned s_retry = 0;

std::string normName(std::string name) {
    for (char& c : name) {
        if (c == '\\') c = '/';
        c = (char)std::tolower((unsigned char)c);
    }
    while (!name.empty() && name[0] == '/') name.erase(name.begin());
    if (name.rfind("data/", 0) != 0) name = "data/" + name;
    return name;
}

std::string latin1FromUtf8(const std::string& in) {
    std::string out;
    size_t i = 0;
    while (i < in.size()) {
        unsigned char c = (unsigned char)in[i];
        if (c < 0x80) { out.push_back((char)c); i++; continue; }
        unsigned cp = 0;
        int n = 0;
        if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; n = 1; }
        else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; n = 2; }
        else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; n = 3; }
        else return in;
        if (i + n >= in.size()) return in;
        for (int k = 1; k <= n; k++) {
            unsigned char t = (unsigned char)in[i + k];
            if ((t & 0xC0) != 0x80) return in;
            cp = (cp << 6) | (t & 0x3F);
        }
        if (cp > 0xFF) return in;
        out.push_back((char)cp);
        i += (size_t)n + 1;
    }
    return out;
}

std::string readFile(const std::string& path) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return {};
    std::string out;
    char buf[4096];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0) out.append(buf, n);
    std::fclose(f);
    return out;
}

std::string homeDir() {
#ifdef _WIN32
    const char* p = std::getenv("USERPROFILE");
    return p ? p : "";
#else
    const char* p = std::getenv("HOME");
    return p ? p : "";
#endif
}

std::string profilePath() {
    if (const char* p = std::getenv("ARCTOOLS_PROFILE")) return p;
    if (const char* home = std::getenv("ARCTOOLS_HOME")) {
        return std::string(home) + "/profile.json";
    }
#ifdef _WIN32
    const char* app = std::getenv("APPDATA");
    std::string base = app ? app : homeDir();
    return base + "\\ArcTools\\profile.json";
#else
    const char* xdg = std::getenv("XDG_CONFIG_HOME");
    std::string base = xdg && *xdg ? xdg : homeDir() + "/.config";
    return base + "/arctools/profile.json";
#endif
}

std::string dirOf(const std::string& path) {
    size_t s = path.find_last_of("/\\");
    return s == std::string::npos ? std::string(".") : path.substr(0, s);
}

std::string trim(std::string s) {
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back();
    size_t i = 0;
    while (i < s.size() && (s[i] == ' ' || s[i] == '\n' || s[i] == '\r')) i++;
    return s.substr(i);
}

// Minimal JSON string reader at s[i] == '"'.
bool readJsonString(const std::string& s, size_t& i, std::string& out) {
    if (i >= s.size() || s[i] != '"') return false;
    i++;
    out.clear();
    while (i < s.size()) {
        char c = s[i++];
        if (c == '"') return true;
        if (c != '\\') {
            out.push_back(c);
            continue;
        }
        if (i >= s.size()) return false;
        char e = s[i++];
        switch (e) {
        case '"': case '\\': case '/': out.push_back(e); break;
        case 'b': out.push_back('\b'); break;
        case 'f': out.push_back('\f'); break;
        case 'n': out.push_back('\n'); break;
        case 'r': out.push_back('\r'); break;
        case 't': out.push_back('\t'); break;
        case 'u': {
            if (i + 4 > s.size()) return false;
            unsigned v = 0;
            for (int k = 0; k < 4; k++) {
                char h = s[i++];
                v <<= 4;
                if (h >= '0' && h <= '9') v |= h - '0';
                else if (h >= 'a' && h <= 'f') v |= h - 'a' + 10;
                else if (h >= 'A' && h <= 'F') v |= h - 'A' + 10;
            }
            if (v < 0x80) out.push_back((char)v);
            else if (v < 0x800) {
                out.push_back((char)(0xC0 | (v >> 6)));
                out.push_back((char)(0x80 | (v & 0x3F)));
            } else {
                out.push_back((char)(0xE0 | (v >> 12)));
                out.push_back((char)(0x80 | ((v >> 6) & 0x3F)));
                out.push_back((char)(0x80 | (v & 0x3F)));
            }
            break;
        }
        default: out.push_back(e); break;
        }
    }
    return false;
}

void skipWs(const std::string& s, size_t& i) {
    while (i < s.size() && (s[i] == ' ' || s[i] == '\n' || s[i] == '\r' || s[i] == '\t')) i++;
}

bool jsonFieldString(const std::string& obj, const char* key, std::string& out) {
    std::string pat = std::string("\"") + key + "\"";
    size_t p = 0;
    while ((p = obj.find(pat, p)) != std::string::npos) {
        size_t i = p + pat.size();
        skipWs(obj, i);
        if (i < obj.size() && obj[i] == ':') {
            i++;
            skipWs(obj, i);
            return readJsonString(obj, i, out);
        }
        p += pat.size();
    }
    return false;
}

bool jsonFieldBool(const std::string& obj, const char* key, bool fallback) {
    std::string pat = std::string("\"") + key + "\"";
    size_t p = obj.find(pat);
    if (p == std::string::npos) return fallback;
    size_t i = p + pat.size();
    skipWs(obj, i);
    if (i >= obj.size() || obj[i] != ':') return fallback;
    i++;
    skipWs(obj, i);
    if (obj.compare(i, 4, "true") == 0) return true;
    if (obj.compare(i, 5, "false") == 0) return false;
    return fallback;
}

long long fileMtime(const std::string& path) {
    struct stat st;
    if (stat(path.c_str(), &st) != 0) return -1;
    return (long long)st.st_mtime;
}

void loadProjectFiles() {
    for (auto& kv : s_project) noteChanged(kv.first);
    s_project.clear();
    s_title.clear();
    if (s_projectPath.empty()) return;
    std::string json = readFile(s_projectPath + "/project.json");
    if (json.empty()) return;
    jsonFieldString(json, "title", s_title);
    size_t files = json.find("\"files\"");
    if (files == std::string::npos) return;
    size_t i = json.find('[', files);
    if (i == std::string::npos) return;
    i++;
    while (i < json.size()) {
        skipWs(json, i);
        if (json[i] == ']') break;
        if (json[i] != '{') break;
        int depth = 0;
        size_t start = i;
        do {
            if (json[i] == '{') depth++;
            else if (json[i] == '}') depth--;
            i++;
        } while (i < json.size() && depth > 0);
        std::string obj = json.substr(start, i - start);
        std::string name, id;
        if (jsonFieldBool(obj, "ticked", true) &&
            jsonFieldString(obj, "name", name) &&
            jsonFieldString(obj, "id", id)) {
            name = latin1FromUtf8(name);
            std::string data = readFile(s_projectPath + "/files/" + id + ".bin");
            Blob b;
            b.bytes.assign(data.begin(), data.end());
            std::string key = normName(name);
            if (!s_project.count(key)) noteChanged(key);
            s_project[key] = std::move(b);
        }
        skipWs(json, i);
        if (i < json.size() && json[i] == ',') i++;
    }
}

void refreshProject() {
    std::string cur = trim(readFile(dirOf(profilePath()) + "/pak-projects/current"));
    long long mt = cur.empty() ? -1 : fileMtime(cur + "/project.json");
    if (cur == s_projectPath && mt == s_projectMtime) return;
    bool pathChanged = cur != s_projectPath;
    s_projectPath = cur;
    s_projectMtime = mt;
    if (pathChanged) {
        s_openedDoc.clear();
        for (auto& tool : s_live) {
            for (auto& kv : tool.second) noteChanged(kv.first);
        }
        s_live.clear();
    }
    loadProjectFiles();
}

std::string userName() {
#ifdef _WIN32
    const char* u = std::getenv("USERNAME");
    return u ? u : "user";
#else
    const char* u = std::getenv("USER");
    if (u && *u) return u;
    if (passwd* pw = getpwuid(getuid())) return pw->pw_name;
    return "user";
#endif
}

// SHA-1 of the absolute profile path, first 12 hex digits, matching ArcTools.
std::string sha1hex12(const std::string& input) {
    uint32_t h0 = 0x67452301, h1 = 0xEFCDAB89, h2 = 0x98BADCFE, h3 = 0x10325476, h4 = 0xC3D2E1F0;
    std::vector<unsigned char> msg(input.begin(), input.end());
    uint64_t bits = (uint64_t)msg.size() * 8;
    msg.push_back(0x80);
    while (msg.size() % 64 != 56) msg.push_back(0);
    for (int i = 7; i >= 0; i--) msg.push_back((unsigned char)((bits >> (i * 8)) & 0xff));
    for (size_t off = 0; off < msg.size(); off += 64) {
        uint32_t w[80];
        for (int i = 0; i < 16; i++) {
            w[i] = (msg[off + i * 4] << 24) | (msg[off + i * 4 + 1] << 16) |
                   (msg[off + i * 4 + 2] << 8) | msg[off + i * 4 + 3];
        }
        for (int i = 16; i < 80; i++) {
            uint32_t v = w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16];
            w[i] = (v << 1) | (v >> 31);
        }
        uint32_t a = h0, b = h1, c = h2, d = h3, e = h4;
        for (int i = 0; i < 80; i++) {
            uint32_t f, k;
            if (i < 20) { f = (b & c) | ((~b) & d); k = 0x5A827999; }
            else if (i < 40) { f = b ^ c ^ d; k = 0x6ED9EBA1; }
            else if (i < 60) { f = (b & c) | (b & d) | (c & d); k = 0x8F1BBCDC; }
            else { f = b ^ c ^ d; k = 0xCA62C1D6; }
            uint32_t t = ((a << 5) | (a >> 27)) + f + e + k + w[i];
            e = d; d = c; c = (b << 30) | (b >> 2); b = a; a = t;
        }
        h0 += a; h1 += b; h2 += c; h3 += d; h4 += e;
    }
    char out[41];
    std::snprintf(out, sizeof(out), "%08x%08x%08x%08x%08x", h0, h1, h2, h3, h4);
    return std::string(out, 12);
}

std::string serverName() {
    std::string path = profilePath();
#ifdef _WIN32
    char full[MAX_PATH];
    if (GetFullPathNameA(path.c_str(), MAX_PATH, full, nullptr)) path = full;
#else
    if (!path.empty() && path[0] != '/') {
        char cwd[4096];
        if (getcwd(cwd, sizeof(cwd))) path = std::string(cwd) + "/" + path;
    }
#endif
    return "arctools-" + userName() + "-" + sha1hex12(path);
}

void closeSocket() {
#ifdef _WIN32
    if (s_pipe != INVALID_HANDLE_VALUE) CloseHandle(s_pipe);
    s_pipe = INVALID_HANDLE_VALUE;
#else
    if (s_fd >= 0) close(s_fd);
    s_fd = -1;
#endif
    s_connected = false;
    s_rx.clear();
    s_openedDoc.clear();
}

bool sendAll(const std::string& data) {
    if (!s_connected) return false;
#ifdef _WIN32
    DWORD wrote = 0;
    return WriteFile(s_pipe, data.data(), (DWORD)data.size(), &wrote, nullptr) && wrote == data.size();
#else
    size_t off = 0;
    while (off < data.size()) {
        ssize_t n = send(s_fd, data.data() + off, data.size() - off, MSG_NOSIGNAL);
        if (n <= 0) return false;
        off += (size_t)n;
    }
    return true;
#endif
}

bool connectHub() {
#if defined(__ANDROID__)
    return false;
#else
    std::string name = serverName();
#ifdef _WIN32
    std::string pipe = "\\\\.\\pipe\\" + name;
    s_pipe = CreateFileA(pipe.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    if (s_pipe == INVALID_HANDLE_VALUE) return false;
    DWORD mode = PIPE_READMODE_BYTE | PIPE_NOWAIT;
    SetNamedPipeHandleState(s_pipe, &mode, nullptr, nullptr);
#else
    s_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (s_fd < 0) return false;
    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    std::string path = "/tmp/" + name;
    if (path.size() >= sizeof(addr.sun_path)) { closeSocket(); return false; }
    std::strcpy(addr.sun_path, path.c_str());
    if (connect(s_fd, (sockaddr*)&addr, sizeof(addr)) != 0) {
        closeSocket();
        return false;
    }
    int flags = fcntl(s_fd, F_GETFL, 0);
    fcntl(s_fd, F_SETFL, flags | O_NONBLOCK);
#endif
    s_connected = true;
    sendAll("{\"op\":\"hello\",\"tool\":\"noah\",\"pid\":0}\n");
    return true;
#endif
}

int recvSome(char* buf, int cap) {
#ifdef _WIN32
    DWORD n = 0;
    if (!ReadFile(s_pipe, buf, (DWORD)cap, &n, nullptr)) {
        DWORD err = GetLastError();
        if (err == ERROR_NO_DATA || err == ERROR_PIPE_LISTENING) return 0;
        return -1;
    }
    return (int)n;
#else
    ssize_t n = recv(s_fd, buf, (size_t)cap, 0);
    if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) return 0;
    return (int)n;
#endif
}

std::vector<unsigned char> b64decode(const std::string& in) {
    static int T[256];
    static bool init = false;
    if (!init) {
        std::fill(std::begin(T), std::end(T), -1);
        const char* a = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        for (int i = 0; a[i]; i++) T[(unsigned char)a[i]] = i;
        init = true;
    }
    std::vector<unsigned char> out;
    int val = 0, bits = -8;
    for (unsigned char c : in) {
        if (c == '=' || T[c] < 0) continue;
        val = (val << 6) + T[c];
        bits += 6;
        if (bits >= 0) {
            out.push_back((unsigned char)((val >> bits) & 0xFF));
            bits -= 8;
        }
    }
    return out;
}

const Blob* liveBlob(const std::string& key) {
    const Blob* best = nullptr;
    unsigned bestSeq = 0;
    for (auto& tool : s_live) {
        auto it = tool.second.find(key);
        if (it == tool.second.end()) continue;
        if (!best || it->second.seq >= bestSeq) {
            best = &it->second.blob;
            bestSeq = it->second.seq;
        }
    }
    return best;
}

void applyLiveEntry(const std::string& entry, const std::string* value, bool isNull) {
    std::string tool;
    std::string name = entry;
    size_t sep = entry.find('\x1f');
    if (sep != std::string::npos) {
        tool = entry.substr(0, sep);
        name = entry.substr(sep + 1);
        if (name.find('\x1f') != std::string::npos) return;
    } else if (entry.find('.') == std::string::npos) {
        return;
    }
    name = latin1FromUtf8(name);
    std::string key = normName(name);
    if (key.find('.') == std::string::npos) return;
    if (isNull) {
        auto toolIt = s_live.find(tool);
        if (toolIt != s_live.end()) toolIt->second.erase(key);
        noteChanged(key);
        return;
    }
    if (!value) return;
    LiveBlob b;
    b.blob.bytes = b64decode(*value);
    b.seq = ++s_seq;
    s_live[tool][key] = std::move(b);
    noteChanged(key);
}

void handleLine(const std::string& line) {
    std::string op;
    if (!jsonFieldString(line, "op", op)) return;
    if (op == "saved") {
        std::string doc;
        jsonFieldString(line, "doc", doc);
        if (!s_projectPath.empty() && !doc.empty() && doc != s_projectPath) return;
        for (auto& tool : s_live) {
            for (auto& kv : tool.second) noteChanged(kv.first);
        }
        s_live.clear();
        s_projectMtime = -2;
        loadProjectFiles();
        s_projectMtime = fileMtime(s_projectPath + "/project.json");
        return;
    }
    if (op == "changed") {
        std::string entry;
        if (!jsonFieldString(line, "entry", entry)) return;
        size_t p = line.find("\"value\"");
        bool isNull = false;
        std::string value;
        if (p != std::string::npos) {
            size_t i = line.find(':', p);
            if (i != std::string::npos) {
                i++;
                skipWs(line, i);
                if (line.compare(i, 4, "null") == 0) isNull = true;
                else readJsonString(line, i, value);
            }
        }
        applyLiveEntry(entry, &value, isNull);
        return;
    }
    if (op == "state") {
        size_t ent = line.find("\"entries\"");
        if (ent == std::string::npos) return;
        size_t i = line.find('{', ent);
        if (i == std::string::npos) return;
        i++;
        while (i < line.size()) {
            skipWs(line, i);
            if (line[i] == '}') break;
            std::string key;
            if (!readJsonString(line, i, key)) break;
            skipWs(line, i);
            if (i < line.size() && line[i] == ':') i++;
            skipWs(line, i);
            if (i < line.size() && line[i] == '{') {
                int depth = 0;
                size_t start = i;
                do {
                    if (line[i] == '{') depth++;
                    else if (line[i] == '}') depth--;
                    i++;
                } while (i < line.size() && depth > 0);
                std::string obj = line.substr(start, i - start);
                size_t vp = obj.find("\"value\"");
                bool isNull = false;
                std::string value;
                if (vp != std::string::npos) {
                    size_t c = obj.find(':', vp);
                    if (c != std::string::npos) {
                        c++;
                        skipWs(obj, c);
                        if (obj.compare(c, 4, "null") == 0) isNull = true;
                        else readJsonString(obj, c, value);
                    }
                }
                applyLiveEntry(key, &value, isNull);
            }
            skipWs(line, i);
            if (i < line.size() && line[i] == ',') i++;
        }
    }
}

void readSocket() {
    if (!s_connected) return;
    char buf[8192];
    for (;;) {
        int n = recvSome(buf, sizeof(buf));
        if (n < 0) { closeSocket(); return; }
        if (n == 0) break;
        s_rx.append(buf, (size_t)n);
    }
    size_t nl;
    while ((nl = s_rx.find('\n')) != std::string::npos) {
        std::string line = s_rx.substr(0, nl);
        s_rx.erase(0, nl + 1);
        if (!line.empty()) handleLine(line);
    }
}

class cFileMem : public cFile {
public:
    explicit cFileMem(std::vector<unsigned char> data) : m_data(std::move(data)), m_pos(0) {
        m_size = (int)m_data.size();
    }
    int Read(void* buffer, int count) override {
        if (count < 0) return 0;
        int avail = m_size - m_pos;
        if (count > avail) count = avail;
        if (count > 0) std::memcpy(buffer, m_data.data() + m_pos, (size_t)count);
        m_pos += count;
        return count;
    }
    int GetByte() override {
        if (m_pos >= m_size) return -1;
        return m_data[(size_t)m_pos++];
    }
    void Seek(int offset, int whence) override {
        int pos = m_pos;
        if (whence == 0) pos = offset;
        else if (whence == 1) pos += offset;
        else if (whence == 2) pos = m_size + offset;
        if (pos < 0) pos = 0;
        if (pos > m_size) pos = m_size;
        m_pos = pos;
    }
    int Tell() override { return m_pos; }
private:
    std::vector<unsigned char> m_data;
    int m_pos;
};

bool endsWith(const std::string& s, const char* ext) {
    size_t n = std::strlen(ext);
    return s.size() >= n && s.compare(s.size() - n, n, ext) == 0;
}

void reloadTextures(const std::string& key) {
    if (!endsWith(key, ".bmp") && !endsWith(key, ".tga")) return;
    auto reloadList = [&](CTextureList& list) {
        for (CTextureEntry& e : list) {
            if (!e.texture) continue;
            std::string n = normName(e.texture->m_name);
            std::string tex = normName(std::string("texture/") + e.texture->m_name);
            auto tail = [&](const std::string& name) {
                if (key == name) return true;
                if (key.size() > name.size() && key.compare(key.size() - name.size(), name.size(), name) == 0)
                    return key[key.size() - name.size() - 1] == '/';
                return false;
            };
            if (tail(n) || tail(tex)) {
                if (endsWith(key, ".tga")) e.texture->LoadTGA(e.texture->m_name.c_str());
                else e.texture->LoadTexture(e.texture->m_name.c_str());
            }
        }
    };
    reloadList(g_textures.m_list0);
    reloadList(g_textures.m_list1);
}


bool sameFile(const std::string& key, const std::string& name) {
    std::string n = normName(name);
    if (key == n) return true;
    if (!n.empty() && key.size() > n.size() && key.compare(key.size() - n.size(), n.size(), n) == 0)
        return key[key.size() - n.size() - 1] == '/';
    return false;
}

int boundLabel(CTextRes* script, const std::string& label) {
    int line = script->FindLabel(label);
    if (line != -1) line++;
    return line;
}

std::string labelToken(const std::string& line) {
    size_t at = line.find("::");
    if (at == std::string::npos) return "";
    size_t b = at;
    while (b > 0 && line[b - 1] != ' ' && line[b - 1] != '\t') b--;
    size_t e = at + 2;
    while (e < line.size() && line[e] != ' ' && line[e] != '\t' && line[e] != '\r') e++;
    return line.substr(b, e - b);
}

int remapLine(const std::vector<std::string>& oldLines, CTextRes* script, int line) {
    if (line < 0 || line >= (int)oldLines.size()) return line;
    int labelAt = -1;
    std::string label;
    for (int i = line; i >= 0; i--) {
        label = labelToken(oldLines[i]);
        if (!label.empty()) { labelAt = i; break; }
    }
    int mapped = line;
    if (labelAt >= 0) {
        int found = script->FindLabel(label);
        if (found >= 0) mapped = found + (line - labelAt);
    }
    if (script->m_lines.empty()) return 0;
    if (mapped < 0) mapped = 0;
    if (mapped >= (int)script->m_lines.size()) mapped = (int)script->m_lines.size() - 1;
    return mapped;
}

void reloadScript(const std::string& key) {
    if (!endsWith(key, ".scr")) return;
    if (!g_gameFrame) return;
    CArcturusContext* world = g_gameFrame->GetWorld();
    if (!world || !world->m_world || !world->m_script) return;
    if (!sameFile(key, world->m_world->m_scr)) return;

    CTextRes* script = world->m_script;
    std::vector<std::string> oldLines = script->m_lines;
    CDataFile probe;
    if (!probe.Open(world->m_world->m_scr.c_str(), 0)) return;
    probe.Close();

    script->Unload();
    if (!script->Load(world->m_world->m_scr.c_str())) {
        script->m_lines = oldLines;
        return;
    }

    for (C3dActor* model : world->m_models) {
        CArcturus3dActor* ent = dynamic_cast<CArcturus3dActor*>(model);
        if (!ent) continue;
        ent->m_msgLine = boundLabel(script, ent->m_name + "::Msg");
        ent->m_actionLine = boundLabel(script, ent->m_name + "::Action");
        ent->m_initLine = boundLabel(script, ent->m_name + "::Init");
        ent->m_delayLine = remapLine(oldLines, script, ent->m_delayLine);
        ent->m_storedLine = remapLine(oldLines, script, ent->m_storedLine);
    }
    for (CUnkActorPlaceholder* item : world->m_actors) {
        CArcturusActor* actor = (CArcturusActor*)item;
        if (!actor) continue;
        actor->m_initLine = boundLabel(script, actor->m_name + "::Init");
        if (CVillager* v = dynamic_cast<CVillager*>(actor)) {
            v->m_msgLine = boundLabel(script, v->m_name + "::Msg");
            v->m_talkLine = boundLabel(script, v->m_name + "::Talk");
            v->m_walkLine = boundLabel(script, v->m_name + "::Walk");
            v->m_nextLine = remapLine(oldLines, script, v->m_nextLine);
            v->m_msgDLine = remapLine(oldLines, script, v->m_msgDLine);
            v->m_loopLine = remapLine(oldLines, script, v->m_loopLine);
        }
        if (CFieldEnemy* e = dynamic_cast<CFieldEnemy*>(actor)) {
            e->m_enterLine = boundLabel(script, e->m_name + "::Enter");
            e->m_battleLine = boundLabel(script, e->m_name + "::Battle");
            e->m_eventLine = boundLabel(script, e->m_name + "::Event");
        }
        if (C3dFieldEnemy* e = dynamic_cast<C3dFieldEnemy*>(actor)) {
            e->m_battleLine = boundLabel(script, e->m_name + "::Battle");
            e->m_eventLine = boundLabel(script, e->m_name + "::Event");
        }
    }
    for (CArcturusActor* effect : world->m_effects) {
        CParticleMaker* maker = dynamic_cast<CParticleMaker*>(effect);
        if (maker)
            maker->m_initLine = boundLabel(script, maker->m_name + "::Init");
    }
    for (CTriggerZone* zone : world->m_triggers) {
        if (!zone) continue;
        zone->m_enterLine = boundLabel(script, zone->m_name + "::Enter");
        zone->m_leaveLine = boundLabel(script, zone->m_name + "::Leave");
        zone->m_initLine = boundLabel(script, zone->m_name + "::Init");
        zone->m_resumeLine = remapLine(oldLines, script, zone->m_resumeLine);
        zone->m_delayLine = remapLine(oldLines, script, zone->m_delayLine);
    }
}

void reloadMap(const std::string& key) {
    if (!g_gameFrame) return;
    CArcturusContext* world = g_gameFrame->GetWorld();
    if (!world || !world->m_world) return;
    if (endsWith(key, ".gnd") && world->m_ground) {
        std::string gnd = normName(world->m_world->m_gnd);
        auto tail = [&](const std::string& name) {
            if (key == name) return true;
            if (!name.empty() && key.size() > name.size() && key.compare(key.size() - name.size(), name.size(), name) == 0)
                return key[key.size() - name.size() - 1] == '/';
            return false;
        };
        if (tail(gnd)) {
            CDataFile probe;
            if (probe.Open(world->m_world->m_gnd.c_str(), 0)) {
                probe.Close();
                if (world->m_ground->Load(world->m_world->m_gnd.c_str())) {
                    world->m_ground->BuildLighting(world->m_world->m_lightDir, world->m_world->m_diffuse, world->m_world->m_ambient);
                }
            }
        }
    }
    if (endsWith(key, ".gat") && world->m_attr) {
        std::string gat = normName(world->m_world->m_gat);
        if (gat == key || (!gat.empty() && key.size() > gat.size() && key.compare(key.size() - gat.size(), gat.size(), gat) == 0 && key[key.size() - gat.size() - 1] == '/')) {
            CDataFile probe;
            if (probe.Open(world->m_world->m_gat.c_str(), 0)) {
                probe.Close();
                world->m_attr->Load(world->m_world->m_gat.c_str());
            }
        }
    }
}

} // namespace

bool liveEnabled() { return s_enabled; }

void setLiveEnabled(bool on) {
    s_loadedFlag = true;
    s_enabled = on;
    noah::settings::current().arctoolsLive = on;
    noah::settings::save();
    if (!on) {
        closeSocket();
        for (auto& tool : s_live) {
            for (auto& kv : tool.second) noteChanged(kv.first);
        }
        for (auto& kv : s_project) noteChanged(kv.first);
        s_live.clear();
        s_project.clear();
        s_projectPath.clear();
    }
}

const char* projectTitle() {
    return s_title.empty() ? "" : s_title.c_str();
}

void noteChanged(const std::string& gameName) {
    s_changed.push_back(gameName);
}

void ensureLoaded() {
    if (!s_loadedFlag) {
        s_loadedFlag = true;
        s_enabled = noah::settings::current().arctoolsLive;
    }
    refreshProject();
}

cFile* openOverride(const char* path) {
    ensureLoaded();
    if (!s_enabled || !path) return nullptr;
    std::string key = normName(path);
    if (const Blob* live = liveBlob(key)) return new cFileMem(live->bytes);
    auto proj = s_project.find(key);
    if (proj != s_project.end()) return new cFileMem(proj->second.bytes);
    return nullptr;
}

void applyReloads() {
    if (s_changed.empty()) return;
    char previous[80];
    strcpy(previous, g_currentDir);
    std::vector<std::string> changed;
    changed.swap(s_changed);
    for (const std::string& key : changed) {
        SetCurrentDir(g_texturePath);
        reloadTextures(key);
        SetCurrentDir(g_basePath);
        reloadMap(key);
        reloadScript(key);
    }
    SetCurrentDir(previous);
}

void poll() {
    ensureLoaded();
    if (!s_enabled) {
        applyReloads();
        return;
    }
    refreshProject();
    if (!s_connected) {
        if (s_retry++ % 120 == 0) connectHub();
    }
    if (s_connected && !s_projectPath.empty() && s_openedDoc != s_projectPath) {
        std::string doc = s_projectPath;
        std::string msg = "{\"op\":\"open\",\"doc\":\"";
        for (char c : doc) {
            if (c == '\\' || c == '"') msg.push_back('\\');
            msg.push_back(c);
        }
        msg += "\"}\n";
        if (sendAll(msg)) s_openedDoc = s_projectPath;
    }
    readSocket();
    applyReloads();
}

} // namespace noah::arctools
