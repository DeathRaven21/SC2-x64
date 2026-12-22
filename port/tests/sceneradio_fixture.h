#pragma once
#include "mainmenu_fixture.h"
#include <array>
#include <cstdint>

namespace sceneradio {
using mainmenu::U;
using mainmenu::Check;
constexpr U limit=6,group=limit;
inline U Bits(float f) { U n;std::memcpy(&n,&f,4);return n; }
inline float Float(U n) { float f;std::memcpy(&f,&n,4);return f; }
struct Trial {
    U i;
    U Count() const { return 2+i%5; }
    U Index(U slot) const { return (slot+i/8)%Count(); }
    int Initial() const { return i%7==2?-1:int(i/3%Count()); }
    U Axis() const { return i/3%4; }
    bool Animate() const { return i&1; }
    bool Enabled(U j) const { return (i+j)%7!=6; }
    bool Checked(U j) const { return (i+j)%3==1; }
    bool Visible(U j) const { return (i+j)%9!=4; }
    bool Pressed(U j) const { return (i+j)%8==3; }
    bool Skip(U j) const { return (i+j)%11==5; }
    int State(U j) const { return (i+j)%3; }
    U Target() const { return i/13%Count(); }
    U Select() const { return i/23%Count(); }
    bool Notify() const { return i&4; }
    int Key() const { return i%6==0?2:1; }
    int Direction() const {
        constexpr int values[]{0,-7849,7849,7850,-7850,32767,-32768};
        return values[i/5%7];
    }
    std::array<U,7> Geometry(U j) const {
        return {10*j,10*j+9,20*j,20*j+19,0x12340000u+j,0xabcd0000u+j,0x3f000000u+257*j};
    }
};
inline Trial trial{};
struct Input { int type,key=0,axis=0,dx=0,dy=0;float x=-1,y=-1; };
inline bool Action(U id,int type) {
    std::printf(" a%u.%d",id,type);
    return (trial.i+id+type)%4==1;
}
inline bool Send(U id,int type,int key,U x,U y) {
    Check(type==21 || type==22);
    std::printf(" d%u.%d.%d.%x.%x",id,type,key,x,y);
    return type==21;
}
inline void Texture(U id,U slot) { Check(slot<8);std::printf(" t%u.%u",id,slot); }
inline void DumpItem(U j,int state,bool pressed,bool checked,bool enabled,std::array<U,7> words) {
    std::printf(" %u=%d%d%d%d",j,state,int(pressed),int(checked),int(enabled));
    for (auto x:words) std::printf(".%x",x);
}
inline void DumpGroup(int selected,int current,int largest) {
    std::printf(" |%d.%d.%d",selected,current,largest);
}
template<class Probe> int Run(int argc,char** argv) {
    int count=argc>1?std::atoi(argv[1]):512;
    Probe probe;
    for (int i=0;i<count;++i) {
        trial={U(i)};
        probe.Start();
        U j=trial.Target();
        auto event=[&](U id,Input e) { bool r=probe.InputEvent(id,e);std::printf(" >%d",int(r)); };
        probe.Dump();
        probe.Refresh(j);
        event(j,{2});
        event(j,{5,trial.Key()});
        event(j,{4});
        event(j,{2});
        auto pos=trial.Geometry(j);
        const float x=float(pos[0])+(i%5==2?12.f:9.75f);
        const float y=float(pos[2])+4.125f;
        event(j,{7,trial.Key(),0,0,0,x,y});
        event(j,{3});
        probe.Dump();
        probe.Select(trial.Select(),trial.Notify());
        probe.Dump();
        auto d=trial.Direction();
        event(group,{12,0,i%8==2?2:1,d,d});
        event(group,{13,5,0,0,0,7.f,3.f});
        probe.Dump();
        probe.Enable(false);
        event(j,{5,1});
        event(j,{7,1});
        probe.Enable(true);
        probe.Reset();
        event(group,{13,0});
        probe.Step(false);
        probe.Step(true);
        probe.Dump();
        std::puts("");
    }
    return 0;
}
} // namespace sceneradio
