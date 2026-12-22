#pragma once
#include "userlist_fixture.h"

namespace userlist {
struct PanelTrial {
    U i;
    U Flags() const { return (i/4)*0x59a9239bu; }
    bool Bit(unsigned n) const { return (Flags()>>n)&1; }
    U Count() const { return (Flags()>>10)&3; }
    U Mode() const { return i%4; } // hide, show, refresh, selection change
    bool Missing() const { return Mode()<2 && Bit(12) && Bit(13); }
};
inline void Trace(char code) { std::putchar(code); }
inline void Slots(char code,U count,bool update) { std::printf("%c%u%u",code,count,U(update)); }
inline void Result(bool request,bool visible,bool input,bool label,bool group) {
    std::printf(" %u%u%u%u%u",U(request),U(visible),U(input),U(label),U(group));
}
} // namespace userlist
