#pragma once
#include "../include/gpg/Controller.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace sceneticks {
using U=unsigned;
using State=gpg::ial::Controller::CONTROLLER_STATE;
using Hook=void(*)(float);
inline U step=0;
inline U Bits(float value) { U bits;std::memcpy(&bits,&value,4);return bits; }
inline float Number(U bits) { float value;std::memcpy(&value,&bits,4);return value; }
inline void Check(bool value) { if (!value) std::abort(); }
inline void Change(U i,bool add);
template<U Index> void Callback(float);
inline Hook hooks[]={Callback<0>,Callback<1>,Callback<2>,Callback<3>,Callback<4>,
                     Callback<5>,Callback<6>,Callback<7>,Callback<8>,Callback<9>,Callback<10>};
constexpr U count=sizeof hooks/sizeof *hooks;
template<U Index> void Callback(float elapsed) {
    U id=U(std::find(hooks,hooks+count,Callback<Index>)-hooks);
    std::printf(" H%u:%08x",id,Bits(elapsed));
    if (step%count==id) {
        Change((id+1)%count,false);
        Change((id+2)%count,true);
    }
}
inline void Update(float elapsed) {
    std::printf(" S%08x",Bits(elapsed));
    if (step%3==1) Change((step+1)%count,true);
    if (step%5==1) Change((step+2)%count,false);
}
inline bool Handle(U id,U type,U axis,int x,int y,int rawX,int rawY,U px,U py) {
    std::printf(" E%u:%u.%u/%d.%d/%d.%d/%08x.%08x",id,type,axis,x,y,rawX,rawY,px,py);
    return id==(step/3)%4;
}
inline void Show(U rate,U deadline,bool ready,bool navigation,bool left,bool right) {
    std::printf(" T%08x,%08x,%d%d%d%d",rate,deadline,ready,navigation,left,right);
}
struct Sample {
    U i;
    bool Navigation() const { return i%5!=0; }
    bool Enabled() const { return i%11!=0; }
    bool Focus() const { return i%9!=2; }
    bool Active() const { return i%4!=1; }
    bool Left() const { return i%4==2; }
    bool Right() const { return i%7==3; }
    U Time() const { return 160+i*31; }
    U Type() const { return i%7==1?13u:12u; }
    U Axis() const { return i%5; }
    U Rate() const {
        constexpr U rates[]={0x3e99999a,0x3f000000,0,0x80000000,0xbe800000,0x3a000000,
                             0x7fc34567,0x3f800000,0x7f800000,0xff800000};
        return rates[(i/3)%10];
    }
    U Deadline() const {
        if (i%17==4) return 0x7fc03210;
        return Bits(float(int(Time())+int(i%3)-1)/1024);
    }
    U Elapsed() const {
        if (!(i%37)) return 0x7fa12345;
        return Bits((int(i%11)-4)*.015625f);
    }
    State Data() const {
        constexpr std::int16_t values[]={0,1,-1,7848,7849,7850,-7848,-7849,-7850,-32768,32767};
        State state{};
        state.left.x=values[(i/2)%11];
        state.left.y=values[(i/22)%11];
        state.right.x=(i%2)?0:-32768;
        state.right.y=(i%3)?0:32767;
        state.rawLeft.x=std::int16_t(i*719);
        state.rawLeft.y=std::int16_t(i*7111);
        state.rawRight.y=std::int16_t(-42);
        state.buttons[5]=1;
        state.connected=i&1;
        state.leftMotor.speed=static_cast<std::uint16_t>(i);
        return state;
    }
};
template<class Probe> int Run(int argc,char** argv) {
    std::sort(hooks,hooks+count,[](Hook a,Hook b) {
        return reinterpret_cast<std::uintptr_t>(a)<reinterpret_cast<std::uintptr_t>(b);
    });
    Probe h;
    U trials=argc>1?U(std::atoi(argv[1])):1024;
    U seed=0xb26500;
    auto next=[&] { seed=seed*1664525+1013904223;return seed>>11; };
    for (;step<trials;++step) {
        std::printf("%u",step);
        if (step%23==0 || step%23==1) {
            for (U i=0;i<count;++i) Change(i,step%23==0);
        } else for (U i=0;i<step%10;++i) {
            U j=next()%count;
            bool add=next()&1;
            Change(j,add);
            if (i%3==1) Change(j,add);
            if (i%3==2) Change(j,!add);
        }
        h.Frame(Sample{step});
        std::puts("");
    }
    return 0;
}
} // namespace sceneticks
