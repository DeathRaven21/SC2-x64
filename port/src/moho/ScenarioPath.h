#pragma once
#include "gpg/Str.h"
#include <string>

namespace Moho {
inline std::string ScenarioPath(const std::string& mapId) {                    // 0xad69e0
    return gpg::STR_Printf("/maps/%s/%s_scenario.lua",mapId.c_str(),mapId.c_str());
}
} // namespace Moho
