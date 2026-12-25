#pragma once

namespace noah {
// Log a backtrace to stderr on a fatal signal (no-op on Windows).
void installCrashHandler();
// Print "NOAH: <tag> abi=<abi> build-id=<hex>" so a crash log can be matched
// with the unstripped library it came from.
void logBuildInfo(const char* tag);
}
