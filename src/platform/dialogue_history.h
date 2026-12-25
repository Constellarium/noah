#ifndef NOAH_DIALOGUE_HISTORY_H
#define NOAH_DIALOGUE_HISTORY_H

#include <string>

class CRC;

namespace noah {
namespace dialogue {

void remember(const std::string& text, int style, const std::string& portrait, bool newWindow);
void endWindow();
void rememberPlate(const std::string& text, int style, int kind);
void requestToggle();
bool consumeToggle();
bool isHistoryActive();
void runHistory(CRC* rc);
bool hideMessageBox();

} // namespace dialogue
} // namespace noah

#endif
