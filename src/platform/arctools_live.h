#ifndef NOAH_ARCTOOLS_LIVE_H
#define NOAH_ARCTOOLS_LIVE_H

#include <string>
#include <vector>

class cFile;

namespace noah::arctools {

bool liveEnabled();
void setLiveEnabled(bool on);
const char* projectTitle();

void poll();

cFile* openOverride(const char* path);
void noteChanged(const std::string& gameName);
void applyReloads();

} // namespace noah::arctools

#endif
