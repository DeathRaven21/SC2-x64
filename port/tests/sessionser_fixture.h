#pragma once
#include "aniresource_fixture.h"
#include <algorithm>
#include <utility>
#include <vector>

namespace sessionser {
using anires::Check;
using anires::U;
using Pair=std::pair<U,std::string>;
using Values=std::vector<Pair>;

inline Values Inputs(U i) {
    constexpr U ids[]{0xffffffffu,0,1,0x80100001u,0xf0000000u,0x7fffffffu,0x1000u,0x40000016u};
    Values out;
    for (U j=0;j<(i*7+9)%22;++j) {
        auto id=ids[(i+5*j)%8];
        std::string name((j*7+i*13)%27,char('a'+j));
        if ((i^j)&1) name+=std::string("\0group",6)+std::to_string(j);
        out.emplace_back(id,name);
        if (!(j%4)) out.emplace_back(id,name);
    }
    return out;
}
inline Values Expected(U i) {
    auto values=Inputs(i);
    std::stable_sort(values.begin(),values.end(),[](auto& a,auto& b) { return a.first<b.first; });
    return values;
}
inline int Version(U i) { return i%8>=4 ? 2:int(i%4); }
inline void Lexical(const std::string& s,U count) {
    std::string suffix=", size="+std::to_string(count);
    Check(s.size()>=suffix.size() && s.substr(s.size()-suffix.size())==suffix);
}
} // namespace sessionser
