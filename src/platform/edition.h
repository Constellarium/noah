#pragma once

#include <string>

namespace noah {

enum class Edition {
    Japan,
    RotP,
    Korean,
    China,
};

void setEdition(Edition edition);
Edition edition();
bool editionKorean();
bool editionChina();
Edition detectEdition(const std::string& dataDir);

}
