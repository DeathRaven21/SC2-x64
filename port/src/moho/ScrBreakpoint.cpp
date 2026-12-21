#include "ScrBreakpoint.h"
#include "gpg/Str.h"
#include <algorithm>
#include <climits>
#include <cstdlib>
#include <sstream>

namespace Moho {

void ScrBreakpoint::Parse(const std::string& text) {
    // The token reader skips empty fields. Any count other than three
    // leaves an existing breakpoint unchanged.
    std::vector<std::string> fields;
    gpg::STR_GetTokens(text.c_str(),":",&fields);
    if (fields.size()!=3) return;
    mEnabled=fields[0]=="enabled";
    // The original CRT converts via a base-10 signed 32-bit long.
    const auto value=std::strtol(fields[1].c_str(),nullptr,10);
    mLine=int(std::clamp<long>(value,INT_MIN,INT_MAX));
    mSource=fields[2];
}

std::string ScrBreakpoint::Format() const {
    std::ostringstream out;
    out<<(mEnabled?"enabled":"disabled")<<":"<<mLine<<":"<<mSource;
    return out.str();
}

} // namespace Moho
