#pragma once
#include "constructionbar_fixture.h"
#include <cstring>
#include <vector>

namespace worldselect {
struct WheelPlan {
    U n;
    U Count() const { return n%41==13 ? 113 : n%13; }
    U Anchor() const { return Count()?(n/3)%Count():0; }
    bool Pad() const { return n%11!=9; }
    bool Hover() const { return n%7==6; }
    bool Previous() const { return n&1; }
    bool Away() const { return n%29==23; }
    bool Queued(U i) const { return (n+i)%4==1; }
    bool Busy(U i) const { return (n+i)%4==2; }
    bool Rival(U i) const { return Count()<100 && (n+i)%11==9; }
    U Id(U i) const { return (i+30)|(Rival(i)?1u<<20:0u); }
    U Ordinal(U i) const {
        static constexpr U type[]{0,1,3,6,7};
        return n%3 && Count()<100 ? (i+3*n)%10 : type[(i+n)%5];
    }
    Plan Setup() const {
        auto p=Tray(n);
        p.units[0].selected=false;
        p.units[1].count=1;
        p.units[1].orders[0]=0;
        return p;
    }
};
inline U Opacity(float f) {
    U value;
    std::memcpy(&value,&f,4);
    return value;
}
inline void DrawSlot(bool icon,bool child,bool idle,bool light,U bg,const char* path) {
    std::printf(" %d%d%d%d,%08x,%s",icon,child,idle,light,bg,path);
}
inline void Focus(U unit,bool track,float distance,float time) {
    std::printf(" f%u,%d,%08x,%08x",unit,track,Opacity(distance),Opacity(time));
}
inline void SelectOne(U id,bool end) { std::printf(" s%u,%d",id,end); }
inline void PresentOne(U id) { std::printf(" p%u",id); }
} // namespace worldselect
