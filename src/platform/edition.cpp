#define NOAH_NO_STDIO_WRAP
#include "platform/edition.h"

#include "DataFile.h"

#include <cstdio>

namespace noah {
namespace {

Edition g_edition = Edition::Japan;

bool fileOnDisk(const std::string& path) {
    FILE* file = std::fopen(path.c_str(), "rb");
    if (!file)
        return false;
    std::fclose(file);
    return true;
}

bool dataFileExists(const char* name) {
    CDataFile file;
    if (!file.Open(name, 0))
        return false;
    file.Close();
    return true;
}

}

void setEdition(Edition edition) {
    g_edition = edition;
}

Edition edition() {
    return g_edition;
}

bool editionKorean() {
    return g_edition == Edition::RotP || g_edition == Edition::Korean;
}

bool editionChina() {
    return g_edition == Edition::China;
}

Edition detectEdition(const std::string& dataDir) {
    if (dataFileExists("font\\arcchinaSM1.dat") || dataFileExists("message_ch.txt"))
        return Edition::China;
    if (fileOnDisk(dataDir + "data20.pak") || fileOnDisk(dataDir + "data20"))
        return Edition::RotP;
    if (dataFileExists("font\\arcjapan1.dat"))
        return Edition::Japan;
    if (dataFileExists("font\\arcfont1.dat"))
        return Edition::Korean;
    return Edition::Japan;
}

}
