#ifndef NOAH_COMPAT_DIRECT_H
#define NOAH_COMPAT_DIRECT_H
#include <unistd.h>
#include <sys/stat.h>
extern "C" int noah_mkdir(const char* path);
inline int _mkdir(const char* path) { return noah_mkdir(path); }
#ifndef NOAH_NO_STDIO_WRAP
inline int mkdir(const char* path) { return noah_mkdir(path); }
#endif
#endif
