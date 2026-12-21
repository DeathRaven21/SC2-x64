#pragma once
#include "simnav_original.h"
#include "commandtask.h"
#include <vector>
#include "../simdrive_fixture.h"

namespace simdrive {
using simbeat::Word;
using simbeat::Pair;
static bool __thiscall Human(U) { return false; }
static int __thiscall Complete(U) { return -1; }
static int __thiscall Navigate(U task) { return int(Call(0x6612b0,{0,Word(task+24)+12})); }
static U __thiscall NoInfluence(U) { return 0; }
static void __stdcall Untracked(U,U,U) {}
static void __stdcall Stunned(U,const char*,const bool*) {}
static void __stdcall MotionEvent(U,const char*,const char**,const char**) {}
struct Driver : simnav::Original {
    U bp[0x980/4]{},navigator[3][0x88/4]{},motion[3][0x200/4]{};
    float physics[5]{0,-4.9f,0,.988f,0};
    std::uint16_t samples[(w+1)*(h+1)]{};
    unsigned char types[w*h]{};
    U heights[3]{P(samples),w+1,h+1},terrain[0x1578/4]{P(heights)};
    U commandVT[2]{0,P(reinterpret_cast<void*>(Complete))};
    U navVT[2]{0,P(reinterpret_cast<void*>(Navigate))};
    std::vector<U> space=std::vector<U>(0x50180/4);
    U steer[3][7]{},actor[3][6]{},count;
    command32::Task command[3]{};
    Driver(const simbeat::Trial& t,const Map& map) : simnav::Original(t,map),count(map.count) {
        Word(0x18ca52c)=game.sim;
        game.armyVT[6]=P(reinterpret_cast<void*>(NoInfluence));
        Call(0xb58b20,{0,P(space.data())+0x280b8});
        Word(game.sim+0x928)=P(space.data());
        bp[0x760/4]=Bits(3);
        Word(game.sim+0x8d0)=P(terrain);
        Word(game.sim+0xab8)=P(physics);
        terrain[0x1428/4]=P(types);terrain[0x142c/4]=w;terrain[0x1430/4]=h;
        bp[0xb0/4]=bp[0xb8/4]=Bits(1);
        bp[0xdc/4]=0x10101;bp[0xe4/4]=Bits(-50);bp[0xe8/4]=Bits(50);
    }
    ~Driver() {
        for (U j=0;j<count;++j) {
            if (command[j].vt) Call(0x408150,{0,P(&command[j])});
            Call(0x408150,{0,P(steer[j])});
            Call(0x408150,{0,game.u[j].Obj()+0x3c});
            Call(0x712270,{},{P(actor[j])});
        }
    }
    void Schedule(U task,U vt,U stage) {
        Call(0x4080f0,{0,0,0,0,task,0});
        Word(task)=vt;
        Call(0x408e30,{0,0,0,0,task,game.sim+stage},{0});
    }
    void Begin(U j,Cell p,Cell goal,bool direct=true) {
        U u=game.u[j].Obj(),n=P(navigator[j]),m=P(motion[j]);
        game.armyVT[2]=P(reinterpret_cast<void*>(Human));
        Word(u+0x1b0)=game.armyList[0];
        Word(u+8)=0x1375a6c;
        Word(u+0x19c)=P(bp);
        Word(u+0x154)=Word(u+0x358)=1;
        Word(u+0xa0)=Bits(1);Word(u+0xb0)=Bits(p.x+.5f);Word(u+0xb8)=Bits(p.z+.5f);
        Word(u+0x768)=agents[j];Word(u+0x758)=m;Word(u+0x858)=n;
        Word(m+0x1e4)=0x7f7fffff;Word(m+0x5c)=0x7f800000;
        Word(m)=u;Word(m+0x10)=Bits(1);Word(m+0x7c)=1;
        Word(n)=0x136593c;Pair(n+4);Word(n+0x58)=u;Word(n+0x5c)=Word(n+0x78)=~0u;
        if (direct) {
            command[j].unit=u;command[j].sim=game.sim;
            Schedule(P(&command[j]),P(commandVT),0x980);
            float dst[]{goal.x+.5f,0,goal.z+.5f};
            Check(Call(0x6eb010,{0,0,0,0,0,P(dst)},{P(&command[j]),0}));
        }
        Call(0x712180,{},{P(actor[j])});
        Word(u+0x82c)=P(actor[j]);
        Pair(u+0x878);
        Word(u+0x94)=Bits(22.25f);Word(u+0x98)=Bits(62);
        Word(u+0x720)=Bits(2.75f);Word(u+0x6c8)=Bits(.625f);
        Word(u+0x304)=j*4;
        steer[j][6]=n;
        Schedule(P(steer[j]),P(navVT),0x96c);
        Schedule(u+0x3c,0x1375b24,0x958);
    }
    bool Record(U j) {
        U u=game.u[j].Obj(),m=P(motion[j]),a=agents[j];
        Show(command[j].result);Show(command[j].thread!=0);
        Show(navigator[j][0x60/4]);Show(Word(a+0x28));Show(Byte(a+0x40)&1);Show(Byte(a+0x18)&3);
        Show(Word(u+0x318));Show(Word(m+0x7c));Show(Word(m+0xac));
        for (U off:{0xb0,0xb4,0xb8,0xa0,0xa4,0xa8,0xac}) Show(Word(u+off));
        Show(Word(m+0x30));Show(Word(m+0x38));
        Show(Word(u+0x1d8));Show(Word(u+0x8a0));
        Show(Word(u+0x304));Show(Byte(u+0x18e));
        Show(Word(u+0x94));Show(Byte(u+0x362));
        for (U off:{0x1c,0x20,0x24,0x0c,0x10,0x14,0x18}) Show(Word(actor[j][0]+off));
        return command[j].thread!=0;
    }
};
inline void Setup(bool liveScripts=false) {
    simbeat::Redirect(true);navwave::Setup();
    HookJump(0xf21edc,reinterpret_cast<void*>(simnav::Format));
    HookJump(0x82d300,reinterpret_cast<void*>(simdrive::Untracked));
    if (liveScripts) return;
    HookJump(0x6e6b40,reinterpret_cast<void*>(simdrive::Stunned));
    HookJump(0x766700,reinterpret_cast<void*>(simdrive::MotionEvent));
    HookJump(0x766990,reinterpret_cast<void*>(simdrive::MotionEvent));
}
} // namespace simdrive
