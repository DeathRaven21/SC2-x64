#pragma once
#include "aniresource_fixture.h"
#include "float_fixture.h"
#include <string>

namespace armyarchive {
using anires::U;
using anires::Check;
using anires::sequence;
inline const char* keys[]{"Army_Current","Army_Rating","Army_Long_statistic_name","Units_Active"};
inline const char* labels[]{"Quota","Timed callback with a long name","Missing"};
inline bool Owner(U i) { return (i/6)%3!=2; }
inline U Mode(U i) { return i%6; }
inline U Count(U i,U j) { return j==2 ? 0:(i*13+j)%11; }
inline bool Category(U i,U j) { return (i+j)%3==1; }
inline std::string Label(U i) { return std::to_string(i*79)+" score for the current tick"; }
inline float Value(U i,U j) {
    floats::Random r{i*6211+j+0x822300};
    if (i%10==9) return floats::FromBits(0x7f804040u+j);
    return r.Finite();
}
inline void Show(U i) { std::printf("%08x ",i); }
inline void ShowPointer(const std::string& s,const char* name,const void* p) {
    if (!p) Check(s=="NULL");
    else {
        std::string prefix=std::string("[")+name+" at 0x";
        Check(s.compare(0,prefix.size(),prefix)==0);
        char* end=nullptr;
        Check(std::strtoull(s.c_str()+prefix.size(),&end,16)==reinterpret_cast<std::uintptr_t>(p));
        Check(end && std::string(end)=="]");
    }
}
inline void ShowCondition(U op,float value,bool rules,U first,const U* begin,const U* end) {
    Show(op);
    Show(floats::Bits(value));
    Show(rules);
    Show(first);
    for (;begin!=end;++begin) Show(*begin);
    std::putchar(';');
}
} // namespace armyarchive
