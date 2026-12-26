// vfs.cpp - the virtual file system.
//
// The virtual file system: mounting PAK archives, opening a file from
// disk or from an archive, and the four cFile stream classes (see File.h).
// The class names come from RTTI.
//


#include "Common.h"
#include <fcntl.h>
#include <stdarg.h>
#include <stdlib.h>
#include "File.h"
#include "GameData.h"
#include "platform/arctools_live.h"

PakArchive* g_archives;                 // DAT_00E0285C
#if defined(ARC_RELEASE_E3)
#include <direct.h>
#include <stdio.h>
// E3 2001 only: the folder given with the "-out" switch (WinMain).
char g_outDir[128];
cFile* __cdecl VfsOpenFile(const char* path, int bufferSize);
#endif

void __fastcall MountArchive(cFile* file);

// Mounts one PAK. The file is opened from disk first; if that fails it is
// looked for in the archives mounted so far, so a PAK can sit inside
// another one.
#if !defined(_WIN32)
#include <dirent.h>
#include <strings.h>
#include <string>

static int OpenCaseInsensitive(const char* rawPath)
{
    std::string p(rawPath);
    for (char& c : p) {
        if (c == '\\') c = '/';
    }
    int fd = open(p.c_str(), _O_BINARY, 0);
    if (fd != -1) return fd;

    // Walk path components case-insensitively.
    std::string cur = (!p.empty() && p[0] == '/') ? "/" : ".";
    size_t pos = (!p.empty() && p[0] == '/') ? 1 : 0;
    while (pos < p.size()) {
        size_t slash = p.find('/', pos);
        std::string comp = (slash == std::string::npos) ? p.substr(pos) : p.substr(pos, slash - pos);
        pos = (slash == std::string::npos) ? p.size() : slash + 1;
        if (comp.empty() || comp == ".") continue;
        if (comp == "..") {
            cur += "/..";
            continue;
        }
        DIR* dir = opendir(cur.c_str());
        if (!dir) return -1;
        std::string matched;
        struct dirent* ent;
        while ((ent = readdir(dir)) != nullptr) {
            if (strcasecmp(ent->d_name, comp.c_str()) == 0) {
                matched = ent->d_name;
                break;
            }
        }
        closedir(dir);
        if (matched.empty()) return -1;
        if (cur == ".") cur = matched;
        else if (cur == "/") cur = "/" + matched;
        else cur += "/" + matched;
    }
    return open(cur.c_str(), _O_BINARY, 0);
}
#endif

void __fastcall MountPak(const char* path)
{
#if defined(_WIN32)
    int fd = open(path, _O_BINARY, 0);
#else
    int fd = OpenCaseInsensitive(path);
#endif
    if (fd != -1) {
        MountArchive(new cFileDefault(fd));
    } else {
        cFile* file = VfsOpen(path, 0x20000);
        if (file)
            MountArchive(file);
    }
}

// Reads the directory at the end of a PAK and puts the archive at the
// head of the list.
void __fastcall MountArchive(cFile* file)
{
    PakArchive* archiveRec;
    int code;
    int nameLength = 0;
    int i;
    int offset;
    if (file == 0)
        return;
    archiveRec = new PakArchive;
    for (i = 0; i < 256; i++)
        archiveRec->bucket[i] = 0xFFFF;
    file->Seek(-9, 2);
    file->Read(&offset, 4);             // the directory offset
    file->Read(&archiveRec->count, 4);
    if (archiveRec->count <= 0) {
        // BUG-RES-017: close and free the stream for an empty PAK archive.
        delete file;
        delete archiveRec;
        archiveRec = 0;
    } else {
        archiveRec->entries = new PakEntry*[archiveRec->count];
        // Each record grows by 6 bytes in memory (the 0x10-byte header
        // against 10 bytes on disk).
        archiveRec->entries[0] = (PakEntry*)new char[file->Tell() - 8 - offset
                                                     + archiveRec->count * 6];
        file->Seek(offset, 0);
        for (i = 0, offset = 0; i < archiveRec->count; i++) {
            archiveRec->entries[i] = (PakEntry*)((char*)archiveRec->entries[0] + offset);
            file->Read(&nameLength, 1);
            file->Read(&archiveRec->entries[i]->type, 1);
            file->Read(&archiveRec->entries[i]->offset, 4);
            file->Read(&archiveRec->entries[i]->stored, 4);
            file->Read(&archiveRec->entries[i]->size, 4);
            file->Read(archiveRec->entries[i]->name, nameLength + 1);
            code = (strlen(archiveRec->entries[i]->name) & 0xF) * 16
                 + (archiveRec->entries[i]->name[0] & 0xF);
            archiveRec->entries[i]->next = archiveRec->bucket[code];
            archiveRec->bucket[code] = i;
            offset += 0x15 + nameLength;
        }
        archiveRec->pos = file->Tell();
        archiveRec->next = g_archives;
        archiveRec->file = file;
        g_archives = archiveRec;
    }
}

// Frees every archive. Nothing calls it.
void UnmountAll()
{
    // BUG-RES-016: unlink each archive from g_archives before freeing it so
    // the last record is not freed twice.
    while (g_archives != 0) {
        PakArchive* archive = g_archives;
        g_archives = archive->next;
        VfsClose(archive->file);
        delete[] (char*)archive->entries[0];
        archive->entries[0] = 0;
        delete[] archive->entries;
        archive->entries = 0;
        delete archive;
    }
}

#if defined(ARC_RELEASE_E3)
// E3 2001 only: three functions between MountArchive and the opener, a
// file dump for the "-out <folder>" switch. Every stream VfsOpen returns
// is first copied to <folder>\<path> unless that file exists.

// Make each folder of path in turn (from the current directory,
// which it changes and restores). Drive parts ("C:") are skipped.
void MakeDirs(const char* path)
{
    char cwd[128];
    char part[128];
    const char* p;
    GetCurrentDirectoryA(sizeof(cwd), cwd);
    p = path;
    while (*p) {
        p = strchr(p + 1, '\\');
        if (p == 0)
            p = path + strlen(path);
        if (p[-1] != ':') {
            memcpy(part, path, p - path);
            part[p - path] = 0;
            _mkdir(part);
            _chdir(part);
        }
    }
    _chdir(cwd);
}

// Keep the dump folder, with a separator at the end.
void SetOutDir(const char* dir)
{
    strcpy(g_outDir, dir);
    // BUG: || instead of &&, so the backslash is always added.
    if (g_outDir[strlen(g_outDir) - 1] != '/'
        || g_outDir[strlen(g_outDir) - 1] != '\\')
        strcat(g_outDir, "\\");
}

// Open the stream; with a dump folder set, write the whole
// file there (once) and rewind the stream. The callers (MountPak,
// CDataFile::Open) call this one.
cFile* __cdecl VfsOpen(const char* path, int bufferSize)
{
    char outPath[256];
    char dir[256];
    FILE* out;
    int i;
    cFile* file = VfsOpenFile(path, bufferSize);
    if (file != 0 && g_outDir[0] != 0) {
        sprintf(outPath, "%s%s", g_outDir, path);
        while (strchr(outPath, '/'))
            *strchr(outPath, '/') = *"\\";
        if (_access(outPath, 0) == -1) {
            strcpy(dir, outPath);
            strcpy(strrchr(dir, '\\'), "");
            MakeDirs(dir);
            out = fopen(outPath, "wb");
            for (i = 0; i < file->m_size; i++)
                fputc(file->GetByte(), out);
            fclose(out);
        }
        file->Seek(0, 0);
    }
    return file;
}
#endif

#if defined(ARC_RELEASE_E3)
// E3 2001: the opener itself, called only by the dump above.
cFile* __cdecl VfsOpenFile(const char* path, int bufferSize)
#else
cFile* __cdecl VfsOpen(const char* path, int bufferSize)
#endif
{
    PakArchive* pak;
    int i;
    int fd;
    char fileName[128];
    // BUG-RES-018: bound the path copy to fileName's 128-byte buffer.
    if (!path || strlen(path) >= sizeof(fileName))
        return 0;
    strcpy(fileName, path);
    if (cFile* over = noah::arctools::openOverride(path))
        return over;
#if defined(_WIN32)
    for (i = 0; fileName[i] != 0; i++)
        if (fileName[i] == '/')
            fileName[i] = '\\';
    fd = open(fileName, _O_BINARY, 0);
#else
    fd = OpenCaseInsensitive(fileName);
#endif
    if (fd != -1)
        return new cFileRaw(fd, bufferSize);
    // The archives keep the names with '/', so the original path is
    // compared.
    char pakPath[128];
    strcpy(pakPath, path);
    for (i = 0; pakPath[i] != 0; i++)
        if (pakPath[i] == '\\')
            pakPath[i] = '/';
    for (pak = g_archives; pak; pak = pak->next) {
        for (i = 0; i < pak->count; i++) {
            if (strcmpi(pakPath, pak->entries[i]->name) == 0) {
                switch (pak->entries[i]->type) {
                case 0:
                    return new cFilePacked(pak, pak->entries[i], bufferSize);
                case 1:
                    return new cFileLZ(pak, pak->entries[i], bufferSize);
                }
            }
        }
    }
    return 0;
}

void __cdecl VfsClose(cFile* file)
{
    delete file;
    file = 0;
}

// A small fscanf over a stream: %d and %u, %f and %g, %s and %x (either
// case). Nothing calls it.
void __cdecl VfsScanf(cFile* file, const char* format, ...)
{
    char* dest;
    int c = -1;
    int len = strlen(format);
    va_list arg;
    float f;
    int flag;
    char text[16];                      // BUG-RES-019: not bounded
    int i;
    int j;
    int num;
    va_start(arg, format);
    for (i = 0; i < len; i++) {
        if (format[i] == '%') {
            if (c == -1)
                c = file->GetByte();
            while (c == '\n' || c == '\t' || c == '\r' || c == ' ')
                c = file->GetByte();
            switch (format[i + 1]) {
            case 'X':
            case 'x':
                flag = 0;
                num = 0;
                while ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f')
                       || (c >= 'A' && c <= 'F') || (flag == 0 && c == '-')) {
                    if (c == '-') {
                        flag |= 1;
                    } else {
                        c = c >= 'a' ? c - 0x20 : c;
                        num = num * 16 + (c <= '9' ? c - '0' : c - '7');
                    }
                    c = file->GetByte();
                }
                if (flag)
                    num = -num;
                memcpy(va_arg(arg, int*), &num, 4);
                break;
            case 'F':
            case 'G':
            case 'f':
            case 'g':
                for (j = 0, flag = 0;
                     (c >= '0' && c <= '9') || (j == 0 && c == '-')
                     || (flag == 0 && c == '.');
                     j++) {
                    if (c == '.')
                        flag = 1;
                    text[j] = (char)c;
                    c = file->GetByte();
                }
                text[j] = 0;
                f = (float)atof(text);
                memcpy(va_arg(arg, float*), &f, 4);
                break;
            case 'D':
            case 'U':
            case 'd':
            case 'u':
                for (j = 0; (c >= '0' && c <= '9') || (j == 0 && c == '-'); j++) {
                    text[j] = (char)c;
                    c = file->GetByte();
                }
                text[j] = 0;
                num = atoi(text);
                memcpy(va_arg(arg, int*), &num, 4);
                break;
            case 'S':
            case 's':
                // No length limit either: the caller's buffer must be
                // large enough.
                dest = va_arg(arg, char*);
                for (j = 0; c != '\n' && c != '\t' && c != '\r' && c != ' '
                            && c != -1; j++) {
                    dest[j] = (char)c;
                    c = file->GetByte();
                }
                dest[j] = 0;
                break;
            }
        }
    }
    va_end(arg);
    if (c != -1 && c != '\r')
        file->Seek(-1, 1);
}

cFilePacked::cFilePacked(PakArchive* archive, PakEntry* entry, int bufferSize)
{
    m_archive = archive;
    m_entry = entry;
    m_size = m_entry->size;
    m_bufPos = 0;
    m_bufStart = m_entry->offset;
    m_start = m_entry->offset;
    m_filePos = m_entry->offset;
    m_stored = m_entry->stored;
    m_bufSize = bufferSize;
    m_buffer = new char[m_bufSize];
    Refill();
}

// GetByte and Read are inline functions defined here, after the
// constructor: the original object has them after the class's ??_E, which
// the constructor creates after Refill.
inline int cFilePacked::GetByte()
{
    if (m_bufPos >= m_bufSize) {
        if (m_filePos >= m_start + m_stored)
            return -1;
        Refill();
    }
    return (unsigned char)m_buffer[m_bufPos++];
}

inline int cFilePacked::Read(void* buffer, int count)
{
    count = Min(m_start + m_stored - m_filePos + (m_bufSize - m_bufPos),
                count);
    int amount;
    int done = 0;
    while (done < count) {
        if (m_bufPos >= m_bufSize)
            Refill();
        amount = Min(count - done, m_bufSize - m_bufPos);
        memcpy((char*)buffer + done, m_buffer + m_bufPos, amount);
        m_bufPos += amount;
        done += amount;
    }
    return done;
}

cFilePacked::~cFilePacked()
{
    delete m_buffer;
#if !defined(ARC_FAMILY_2001)
    // The 2001 family does not store NULL after the delete.
    m_buffer = 0;
#endif
}

void cFilePacked::Seek(int offset, int whence)
{
    int pos;
    switch (whence) {
    case 0:
        pos = m_start + offset;
        break;
    case 2:
        pos = m_start + m_stored + offset;
        break;
    case 1:
        pos = m_filePos - (m_bufSize - m_bufPos) + offset;
        break;
    }
    pos = Max(m_start, Min(pos, m_start + m_stored));
    if (pos >= m_bufStart && pos < m_filePos) {
        m_bufPos = m_bufSize - (m_filePos - pos);
    } else {
        m_filePos = pos;
        m_bufStart = pos;
        Refill();
    }
}

int cFilePacked::Tell()
{
    return m_filePos - (m_bufSize - m_bufPos) - m_start;
}

cFileLZ::cFileLZ(PakArchive* archive, PakEntry* entry, int bufferSize)
    : cFilePacked(archive, entry, bufferSize)
{
    m_pos = 0;
    m_end = 0;
    m_prevEnd = 0;
}

int cFileLZ::Read(void* buffer, int count)
{
    count = Min(m_size - m_pos, count);
    int done = 0;
    int amount;
    while (done < count) {
        if (m_pos >= m_end)
            Decode();
        amount = Min(Min(count - done, m_end - m_pos),
                    0x2000 - (m_pos & 0x1FFF));
        memcpy((char*)buffer + done, m_window + (m_pos & 0x1FFF), amount);
        m_pos += amount;
        done += amount;
    }
    return done;
}

int cFileLZ::GetByte()
{
    if (m_pos >= m_end) {
        if (m_pos >= m_size)
            return -1;
        Decode();
    }
    return (unsigned char)m_window[m_pos++ & 0x1FFF];
}

// A target before the window start cannot be reached in the ring, so the
// decoder starts again from the beginning of the entry.
void cFileLZ::Seek(int offset, int whence)
{
    int pos;
    switch (whence) {
    case 0:
        pos = offset;
        break;
    case 2:
        pos = m_size + offset;
        break;
    case 1:
        pos = m_pos + offset;
        break;
    }
    pos = Max(0, Min(pos, m_size));
    if (pos < m_prevEnd) {
        m_pos = 0;
        m_end = 0;
        cFilePacked::Seek(0, 0);
    }
    while (m_end < pos)
        Decode();
    m_pos = pos;
}

int cFileLZ::Tell()
{
    return m_pos;
}

cFileRaw::cFileRaw(int fd, int bufferSize)
{
    m_fd = fd;
    m_size = lseek(m_fd, 0, 2);
    m_bufPos = 0;
    m_filePos = 0;
    m_bufSize = bufferSize;
    m_buffer = new char[m_bufSize];
    lseek(m_fd, 0, 0);
    Refill();
}

cFileRaw::~cFileRaw()
{
    delete m_buffer;
#if !defined(ARC_FAMILY_2001)
    // The 2001 family does not store NULL after the delete.
    m_buffer = 0;
#endif
    close(m_fd);
}

int cFileRaw::GetByte()
{
    if (m_bufPos >= m_bufSize) {
        if (m_filePos >= m_size)
            return -1;
        Refill();
    }
    // Assigns the field to itself.
    if (m_bufPos >= m_bufSize)
        m_bufPos = m_bufPos;
    return (unsigned char)m_buffer[m_bufPos++];
}

int cFileRaw::Read(void* buffer, int count)
{
    count = Min(m_size - m_filePos + (m_bufSize - m_bufPos), count);
    int amount;
    int done = 0;
    while (done < count) {
        if (m_bufPos >= m_bufSize)
            Refill();
        amount = Min(count - done, m_bufSize - m_bufPos);
        memcpy((char*)buffer + done, m_buffer + m_bufPos, amount);
        if (m_bufPos + amount > m_bufSize)
            m_bufSize = m_bufSize;
        m_bufPos += amount;
        done += amount;
    }
    return done;
}

void cFileRaw::Seek(int offset, int whence)
{
    int pos;
    switch (whence) {
    case 0:
        pos = offset;
        break;
    case 2:
        pos = m_size + offset;
        break;
    case 1:
        pos = m_filePos - (m_bufSize - m_bufPos) + offset;
        break;
    }
    pos = Max(0, Min(pos, m_size));
    if (pos >= m_bufStart && pos < m_filePos) {
        m_bufPos = m_bufSize - (m_filePos - pos);
    } else {
        lseek(m_fd, pos, 0);
        m_filePos = tell(m_fd);
        m_bufStart = m_filePos;
        Refill();
    }
}

int cFileRaw::Tell()
{
    return m_filePos - (m_bufSize - m_bufPos);
}
