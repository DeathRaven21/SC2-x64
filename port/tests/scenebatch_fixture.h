#pragma once
#include "sceneresize_fixture.h"
#include <cstring>

namespace resize {
inline void Select(const char* program) { std::printf(" S%s",program); }
inline void Layer(U index) { std::printf(" L%u",index); }
inline void Flush() { std::printf(" F"); }
inline bool Enabled() { return step%11!=0; }
inline U Head() { return step%5==2; }
inline bool Visible(U index) { return (step+index)%4!=3; }
inline bool Pending() { return step&1; }
inline int Width(int w) { return step%31?w:0; }
inline int Height(int h) { return step%37?h:0; }
inline void Print(const void* projection,const void* view,bool dirty) {
    std::printf(" P%d",dirty);
    for (auto* matrix:{projection,view}) {
        U words[16];
        std::memcpy(words,matrix,sizeof words);
        for (U n:words) std::printf("%08x",n);
    }
}
} // namespace resize
