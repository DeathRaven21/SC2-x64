#pragma once
#include "aniresource_fixture.h"

namespace saveheader {
using anires::Check;
using anires::U;
inline U Count(U i) { return (i*7+3)%17; }
inline U Focus(U i) { return Count(i) && i%3 ? (i+1)%Count(i) : ~U(0); }
inline U FileVersion(U i) { return i%4 ? 22 : i^0x80000000u; }
inline U Seed(U i) { return (i+1)*0x9e3779b9u; }
inline std::string Name(U i,U j) {
    std::string text((13*i+17*j)%48,char('A'+j%26));
    if ((i+j)%5==0) text.append("\0name",5);
    return text;
}
inline bool HasOriginal(U i) { return i%5!=2; }
inline void CheckLexical(std::string text,U count) {
    std::string suffix=", size="+std::to_string(count);
    Check(text.size()>=suffix.size() && text.substr(text.size()-suffix.size())==suffix);
}
} // namespace saveheader
