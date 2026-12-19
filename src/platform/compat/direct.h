#ifndef NOAH_COMPAT_DIRECT_H
#define NOAH_COMPAT_DIRECT_H
#include <unistd.h>
#include <sys/stat.h>
inline int _mkdir(const char* path) { return mkdir(path, 0755); }
#endif
