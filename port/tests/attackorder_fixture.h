#pragma once
#include "attackdriver_fixture.h"

namespace orders {
using attackdriver::Point;
using attackdriver::U;
using floats::Bits;
inline void Show(U v) { std::printf(" %x",v); }
inline constexpr char lua[]=R"(
result=''
count=0
weapon={
    OnGotTarget=function(self) result=result..'G' end,
    OnLostTarget=function(self) result=result..'L' end,
    OnHaltFire=function(self) result=result..'H' end,
    OnEnableWeapon=function(self) result=result..'E' end,
    OnDisableWeapon=function(self) result=result..'D' end,
    CanWeaponFire=function(self)
        result=result..'Q'
        count=count+1
        return count%4~=1
    end,
    OnAttackerSetDesiredTarget=function(self,target) result=result..'T' end
}
)";
struct Order {
    U i;
    bool explicitWeapon,formation,ground,flying,mobile,solution,stationary;
    float angle;
    explicit Order(U n) : i(n),explicitWeapon((n%3)==0),formation((n%3)==1),
        ground(!(n%7)),flying(!(n%5)),mobile((n/9)%2),solution((n/3)%2),stationary((n/4)%2),
        angle(n%11 ? 0.f:float(10+n%8)*5.f) {}
    Point Position(U tick) const {
        float x=float(2+i%3),z=4.f;
        if (tick<3 && (i&1)) z=10.f;
        if (tick>=6 && tick<10 && i%4==1) z=11.f;
        return {x,0,z};
    }
};
template<class T> int Cases(int argc,char** argv) {
    unsigned n=argc>1?unsigned(std::atoi(argv[1])):1024;
    {
        T test;
        for (U i=0;i<n;++i) {
            std::printf("%u",i);
            Order o(i);
            test.Begin(o);
            for (U tick=0;tick<24;++tick) test.Advance(o,tick);
            test.End();
            std::puts("");
        }
        test.Digest();
    }
    T::Finish();
    return 0;
}
} // namespace orders
