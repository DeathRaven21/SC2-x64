#pragma once
#include "constructionbar_fixture.h"

namespace worldselect {
inline constexpr const char* controls[]{
    "rb_tab_1","rb_tab_2","rb_tab_3","arrow_tab_1","arrow_tab_2","arrow_tab_3"
};
inline bool Present(U n,U i) { return i<3 || n%7!=i; }
inline bool Selected(U n) { return n%9!=3; }
inline unsigned Supply(U n) { return (1u<<(n%17))-1; }
inline unsigned Offset(U n) { return n%4==1?~0u:(n/17)%11; }
inline void OnStrip(U unit,U offset,U tab) { std::printf(" strip%u:%x:%x",unit,offset,tab); }
inline void OnKeys() { std::printf(" keys"); }
inline void Report(bool active,U offset,U tab,const char* a,const char* b,const char* c) {
    std::printf(" [%u %x %x %s %s %s]\n",active,offset,tab,a,b,c);
}
} // namespace worldselect
