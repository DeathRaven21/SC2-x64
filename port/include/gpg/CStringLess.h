#pragma once
#include <cstring>

namespace gpg {

struct CStringLessNoCase {
    bool operator()(const char* lhs, const char* rhs) const { // 0x426900
        return _stricmp(lhs, rhs) < 0;
    }
};

} // namespace gpg
