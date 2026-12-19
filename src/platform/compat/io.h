#ifndef NOAH_COMPAT_IO_H
#define NOAH_COMPAT_IO_H
#include <unistd.h>
#include <fcntl.h>
#ifndef NOAH_NO_STDIO_WRAP
extern "C" int noah_access(const char* path, int mode);
#define access  noah_access
#define _access noah_access
#else
#ifndef _access
#define _access access
#endif
#endif
inline long tell(int fd) { return static_cast<long>(lseek(fd, 0, SEEK_CUR)); }
inline int _open(const char* p, int f, int m = 0644) { return open(p, f, m); }
inline int _close(int fd) { return close(fd); }
inline int _read(int fd, void* b, unsigned int c) { return static_cast<int>(read(fd, b, c)); }
inline int _write(int fd, const void* b, unsigned int c) { return static_cast<int>(write(fd, b, c)); }
inline long _lseek(int fd, long o, int w) { return static_cast<long>(lseek(fd, o, w)); }
#ifndef _O_RDONLY
#define _O_RDONLY O_RDONLY
#endif
#ifndef _O_WRONLY
#define _O_WRONLY O_WRONLY
#endif
#ifndef _O_RDWR
#define _O_RDWR O_RDWR
#endif
#ifndef _O_CREAT
#define _O_CREAT O_CREAT
#endif
#ifndef _O_TRUNC
#define _O_TRUNC O_TRUNC
#endif
#ifndef _O_BINARY
#define _O_BINARY 0
#endif
#endif
