#pragma once
#include "statvalues.h"

namespace console32 {
using U=uint32_t;
using Text=stats32::Text;
using Args=stats32::Vector<Text>;

struct TempText : Text {
    explicit TempText(const char* s="") : Text{} { stats32::Init(*this,s); }
    ~TempText() { Call(0x4034a0,{0,P(this)}); }
    TempText(const TempText&)=delete;
};
struct TempArgs : Args {
    TempArgs() : Args{} {}
    TempArgs(const TempArgs&)=delete;
    ~TempArgs() {
        if (begin) {
            Call(0x40f330,{P(begin),0,0,0,0,P(end)},{0});
            std::free(begin);
        }
    }
    void Push(const char* s) {
        TempText t(s);
        Call(0x414940,{P(this)},{P(&t)});
    }
};

inline std::string JoinArgs(const Args& a) {
    Text s{};
    Call(0x420640,{},{P(&s),P(&a)});
    return stats32::Take(s);
}
} // namespace console32
