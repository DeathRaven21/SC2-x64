#pragma once
#include "selectionbar_fixture.h"

namespace worldselect {
struct ButtonTrial {
    U n;
    bool Blocked() const { return n%19==0; }
    bool Open() const { return n%3==0; }
    U Type() const { return n%23?16:n%16; }
    U Button() const {
        constexpr U buttons[]{0,1,5,5,5,5,5,2,3,4,5,5,5,5,5,5,1};
        return n%29?buttons[n%17]:n%15;
    }
    U Session() const { return (n/5)%3; }
    bool Station(bool selected) const { return (n/11)&(selected?2:1); }
};
inline void EventMark(char tag,U value=0) { std::printf(" %c%u",tag,value); }
inline void Result(bool consumed,bool open) { std::printf(" final %u %u\n",U(consumed),U(open)); }
} // namespace worldselect
