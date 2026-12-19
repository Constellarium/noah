// Common.h - included first by every game source file of ArcExe.exe.
//
// Addresses in the same-line comments refer to the 1.13 fan build.
//
// Every file that includes <string> ends with the same pair of functions,
// a small initialiser and an atexit stub. The game does not write them.
// They come from the VC6 standard library: <string> pulls in <xlocale>,
// which defines the template static std::ctype<unsigned short>::id, and
// each including file emits the pair for it.

#ifndef ARC_COMMON_H
#define ARC_COMMON_H

// VC6 warns about STL symbol names longer than 255 characters (C4786).
// Projects that used std::map routinely turned this warning off.
#pragma warning(disable : 4786)

#include <windows.h>
#include <string>
#include <map>
// After the STL: <string>'s <xlocale> brings in <typeinfo> first (the two
// share one include guard), so the code throws std::bad_cast as the
// original does, with the message passed by value.
#include <typeinfo>
using std::type_info;

#endif // ARC_COMMON_H
