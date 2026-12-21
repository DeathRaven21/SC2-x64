#pragma once
#include "simstaging_original.h"
#include "anipose.h"
#include "../simrefuel_fixture.h"
#include <memory>

namespace refuel {
static scm32::Resource mesh;
using stats32::Text;
template<class T> using Vec=stats32::Vector<T>;
static Text Name(const char* s) {
    Text word{};
    word.size=U(std::strlen(s));word.capacity=15;
    std::memcpy(word.small,s,word.size+1);
    return word;
}
struct Mount {
    Text name;
    Vec<Text> bones;
};
struct Client : staging::Platform {
    using Platform::Platform;
    U task=0,previous=0;
    std::unique_ptr<pose32::Pose> pose;
    Text bone=Name("joint_1");
    Mount mount{Name("one"),{0,&bone,&bone+1,&bone+1}};
    static constexpr bool flying=false;
    void Start(Service kind,U i) {
        Prepare(kind,i);
        Order(kind);
    }
    void Prepare(Service kind,U i) {
        Configure(Deck(kind));
        if (!Deck(kind)) {
            pose=std::make_unique<pose32::Pose>(mesh,.75f);
            previous=drive.actor[1][0];
            drive.actor[1][0]=pose->p;
            *reinterpret_cast<Vec<Mount>*>(P(pad)+0x85c)={0,&mount,&mount+1,&mount+1};
            *reinterpret_cast<Text*>(P(drive.bp)+0x804)=Name("one");
        }
        drive.bp[0x334/4]=Bits(3.25f+.25f*(i%7));
        std::memcpy(&Word(v+0x1b4),&Word(v+0xa0),28);
    }
    void Order(Service kind) {
        auto& parent=drive.command[0];
        parent.unit=u;parent.sim=s;
        for (U target:{U(0),v}) Check(!Call(0x6f56f0,{0,0,0,0,target},{P(&parent)}));
        Install();
        Byte(v+0x18c)=1;
        Check(!Call(0x6f56f0,{0,0,0,0,v},{P(&parent)}));
        Byte(v+0x18c)=0;
        if (kind==PadGuard) Word(u+0x318)|=0x10;
        if (kind==CarrierPatrol) Word(u+0x318)|=0x1000;
        if (kind==CarrierFull || kind==CarrierPatrol) Call(0x6a6710,{0,p},{2});
        if (kind==PadGuard || kind==PadBusy) *reinterpret_cast<Text*>(P(drive.bp)+0x804)=Name("absent");
        if (kind==Underwater) Word(v+0x154)=4;
        if (kind==CarrierRise) Word(v+0x318)|=0x800;
        drive.Schedule(P(&parent),P(drive.commandVT),0x980);
        task=Deck(kind)?Call(0x6f56f0,{0,0,0,0,v},{P(&parent)}):Call(0x6d3f30,{},{P(&parent),u,c});
        Check(task && Word(task)==0x136a08c && bool(Byte(task+0x39))==Deck(kind));
    }
    void Abort() { Call(0x660680,{0,Word(u+0x858)},{1}); }
    void Update(Service kind,U frame,U ticks) {
        if (frame==25 && kind==PadBusy) *reinterpret_cast<Text*>(P(drive.bp)+0x804)=Name("one");
        if (frame==25 && kind==CarrierFull) Call(0x6a6710,{0,p},{4});
        if (frame==4 && kind==Stale) Byte(v+0x18d)=1;
        if (ticks) {
            if (kind==PadDive) Word(v+0x154)=4;
            Word(u+0x324)=Bits(ticks<=12?.99f:1.f);
            Word(u+0x94)=Bits(ticks>12 && ticks<=26?61.f:62.f);
        }
        if (ticks && (kind==PadWaiting || kind==CarrierWait) && !queued) {
            queued=true;
            entries[0]=c+4;entries[2]=P(later)+4;
            queue[0][4]=P(entries);queue[0][5]=P(entries+(Deck(kind)?2:4));
            Word(guest+0x19c)=P(drive.bp);Word(guest+0x1ac)=s;
            Byte(guest+0x9af)=1;Word(guest+0x318)=0x80000000;
            Word(c+0x118)=guest+8;Word(c+0x104)=c+0x11c;
        }
        if (queued && (Word(u+0x31c)&2)) Word(guest+0x318)=0;
        Show(Word(u+0x318)>>31);
        Show(Word(task+0x24));Show(Byte(task+0x38));
        Show(Word(u+0x31c));Show(Word(Word(u+0x758)+0x5c));
        Show((Word(p+0xb8)-Word(p+0xb4))/16);Show(Word(p+0x28));
    }
    void Finish() {
        Show(drive.command[0].result);Show(Word(u+0x31c));
        Show(Word(Word(u+0x758)+0x5c));Show((Word(p+0xb8)-Word(p+0xb4))/16);
        U body=Word(u+0x2ac);
        for (U off=0x38;off<=0x50;off+=4) Show(body?Word(body+off):0);
        queue[0][4]=queue[0][5]=0;
        if (body) {
            float q[]{.5f,-.5f,-.5f,.5f},velocity[]{2.f,-3.25f,.875f};
            Call(0x7b3a90,{Word(u+0x758),0,0,0,0,P(q)},{P(velocity)});
            for (U off=0x38;off<=0x50;off+=4) Show(Word(body+off));
            Call(0xbbc8a0,{},{body});Word(u+0x2ac)=0;
        }
        if (pose) drive.actor[1][0]=previous;
        Check(!(Word(u+0x318)&0x80000000));
    }
};
} // namespace refuel

template<class Client> int TestRefuel(int argc,char** argv,int (*run)(int,char**)=refuel::Run<Client>) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    cmdbuild32::Register();
    for (unsigned f:{0xb5ec70,0x10662a0,0x10662b0,0x107ccb0,0x107d410,0xb661b0,0x1066630,0x10671e0,
                     0x1098040,0x1098090,0x1098220,0x1074bb0,0x1071420,0x1071aa0,0x1073e30}) Call(f);
    simdrive::Setup(true);
    std::uint32_t blank[0x3c/4]{};
    refuel::Check(Call(0x6f44d0,{0,0,0,0,P(blank)})==P(blank));
    for (unsigned i=0x30;i<=0x38;i+=4) refuel::Check(blank[i/4]==0);
    Call(0x6d3e00,{},{P(blank)});
    refuel::GeneratePad();
    scm32::Prepare();
    refuel::Check(refuel::mesh.Load("stage.scm"));
    int result=run(argc,argv);
    refuel::mesh.Drop();
    for (unsigned f:{0x109bca0,0x109bc40}) Call(f);
    cmdbuild32::Finish();return result;
}
