#include "Resolution.h"
#include "gpg/Str.h"
#include <cstdlib>

namespace Moho {
std::string Resolution::Label() const {
    return std::to_string(int(mode.width))+"x"+std::to_string(int(mode.height))+
           "("+std::to_string(int(mode.refresh))+")";
}

std::string Resolution::Value() const {
    return std::to_string(int(mode.width))+","+std::to_string(int(mode.height))+
           ","+std::to_string(int(mode.refresh));
}

void Resolution::Parse(const std::string& value) {
    std::vector<std::string> tokens;
    gpg::STR_GetTokens(value.c_str(),",",&tokens);
    if (tokens.size()!=3) return;
    mode={unsigned(std::atoi(tokens[0].c_str())),unsigned(std::atoi(tokens[1].c_str())),
          unsigned(std::atoi(tokens[2].c_str()))};
}
} // namespace Moho
