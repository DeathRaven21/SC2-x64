#pragma once
#include "abilityvec_fixture.h"

namespace boolvector {
using abilityvec::Check;
using abilityvec::U;
using abilityvec::trial;

inline U Length() {
    constexpr U lengths[]{0,1,7,8,9,31,32,33,63,64,65,127,128,129,255,256,257,511};
    if (trial<18) return lengths[trial];
    return (trial*103)%423;
}
inline bool Bit(U index) {
    unsigned x=(index+17u)*(trial+0xa9637d31u);
    return (trial%13==0) || (trial%13!=1 && ((x^(x>>14))&1));
}
inline void Text(const std::string& value,void* object) {
    const std::string prefix="vector<bool> at 0x";
    Check(value.compare(0,prefix.size(),prefix)==0);
    char* end=nullptr;
    Check(std::strtoull(value.c_str()+prefix.size(),&end,16)==reinterpret_cast<std::uintptr_t>(object));
    Check(", size="+std::to_string(Length())==end);
    std::printf("%s<ptr>%s\n",prefix.c_str(),end);
}
} // namespace boolvector
