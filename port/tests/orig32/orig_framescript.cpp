#include "army_research.h"
#include "army_variable.h"
#include "statvalues.h"
#include "../framescript_fixture.h"

namespace framescript {
using bvser32::Word;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static U __thiscall Period(U p) { return p+4; }
static void SetVector(U v,U n,U stride) {
    Check(!Word(v+4));
    if (!n) return;
    U data=Call(0xefe00e,{},{n*stride});
    Check(data!=0);
    std::memset(reinterpret_cast<void*>(data),0,n*stride);
    Word(v+4)=data;
    Word(v+8)=Word(v+12)=data+n*stride;
}
struct Original {
    script32::State vm;
    alignas(8) U state[0xb70/4]{},sim=P(state),input[16]{};
    U vt[3]{},setting[2]{},vars[1]{P(setting)},count[42]{};
    U players[3][9]{},senders[3]{},map[2]{},owners[4][3]{};
    U entities[20]{},commands[0xcd0/4]{},research[0xcd0/4]{},decals[0xcec/4]{};
    alignas(8) U army[0x320/4]{},economy[0x80/4]{},entries[1]{P(army)};
    U stats[11]{},reconVt[18]{},recon=P(reconVt);
    armyresearch32::Data tech{P(army)};
    static U __thiscall Fog(void*) { return 0; }
    explicit Original(bool withArmy) {
        U a=P(army);
        Word(a)=0x137c9bc;
        Call(0x81de10,{},{a+8});
        Call(0x81dc10,{},{a+0x88});
        Check(Call(0x80ae40,{},{P(stats),0})==P(stats));
        Word(a+0x268)=sim;
        Word(a+0x270)=P(&recon);
        reconVt[17]=P(reinterpret_cast<void*>(Fog));
        Word(a+0x274)=P(economy);
        Word(a+0x2b4)=P(stats);
        if (withArmy) {
            Word(sim+0x938)=P(entries);
            Word(sim+0x93c)=P(entries+1);
        }
        Check(!vm.Run(init));
        vt[2]=P(reinterpret_cast<void*>(Period));
        setting[0]=P(vt);setting[1]=50;
        Word(0x18e4d94)=0;Word(0x18f9258)=P(count);
        Word(sim+0x9fc)=P(vars);Word(sim+0xa00)=P(vars+1);
        Call(0xb7f3f0,{sim+0x58});
        Call(0x873510,{sim+0xb18});
        Call(0x873510,{P(input)});
        Word(sim+0x8dc)=P(vm.wrapper);
        Word(sim+0x9e0)=Word(sim+0xaf8)=~0u;
        Word(sim+0xae8)=Word(sim+0xaec)=sim+0xae8;
        Word(sim+0x948)=P(players);Word(sim+0x94c)=P(players+3);
        Word(sim+0x90c)=P(senders);Word(sim+0x914)=P(senders+3);
        Word(sim+0x8d0)=P(map);
        for (auto& owner:owners) { owner[1]=1;owner[2]=1; }
        Attach(P(map),0);
        Attach(sim+0x8d4,1);
        Attach(sim+0x9c4,2);
        Word(sim+0x9cc)=Call(0x76cb10,{},{P(entities)});
        Word(sim+0x9d0)=Call(0x7eb8f0,{},{P(commands),sim});
        Word(sim+0x9d4)=Call(0x8bc170,{},{P(research),sim});
        Word(sim+0x9ec)=Call(0x8b0bb0,{},{P(decals),sim});
    }
    ~Original() {
        Call(0x8b0cb0,{},{P(decals)});
        Call(0x8bc220,{},{P(research)});
        Call(0x7eb9a0,{},{P(commands)});
        Call(0x76cc90,{},{P(entities)});
        Call(0x8696d0,{0,0,0,0,sim+0xb18});
        Call(0x8696d0,{0,0,0,0,P(input)});
        Call(0x8119a0,{0,0,0,0,P(stats)+0x20});
        Call(0x80af00,{P(stats)+0x14});
        Call(0x80aed0,{0,0,0,0,P(stats)});
        Call(0x621560,{P(army)+0x88});
        Call(0x81d960,{},{P(army)+8});
        Word(0x18f9258)=0;
    }
    void Attach(U p,U i) {
        Word(p)=P(owners[i]+1);
        Word(p+4)=P(owners[i]);
        ++owners[i][1];
    }
    void Trial(Sample q) {
        Check(!vm.Run(q.Script().c_str()));
        Word(sim+0x920)=q.Tick();
        Word(sim+0xaf8)=(q.i%3)-1;
        U kills=q.Number(6);
        Call(0x64e0b0,{0,P(stats),0,0,0,P(&kills)},{P("Unit_Kills")});
        Word(sim+0x900)=U(q.Paused());
        Byte(sim+0x906)=q.i&1;
        Byte(sim+0x905)=q.i%2;
        Byte(sim+0x8fc)=q.i%3==0;
        Byte(sim+0xaf2)=q.i%5==0;Byte(sim+0xaf3)=q.i%7==0;
        for (U j=0;j<3;++j) { players[j][8]=q.Pauses(j);senders[j]=q.Number(j); }
        Word(sim+0x910)=P(senders+q.Requests());
        if (q.i&2) Attach(sim+0x9bc,3);
        SetVector(sim+0x8b8,q.Discrepancies(),40);
        for (U j=0;j<q.Discrepancies();++j) {
            U p=Word(sim+0x8bc)+40*j;
            for (U k=0;k<10;++k) Word(p+4*k)=q.Number(j*10+k);
        }
        SetVector(sim+0xa18,q.Count(),28);
        SetVector(sim+0xa08,q.Count(),12);
        SetVector(sim+0xa88,q.Count(),60);
        SetVector(sim+0xa98,q.Count(),4);
        SetVector(sim+0xaa8,q.Count(),28);
        for (U j=0;j<q.Count();++j) {
            Word(Word(sim+0xa1c)+28*j+12)=q.Number(j);
            Word(Word(sim+0xa0c)+12*j)=q.Number(j+1);
            Word(Word(sim+0xa8c)+60*j+4)=q.Number(j+2);
            Word(Word(sim+0xa9c)+4*j)=q.Number(j+3);
            stats32::Init(*reinterpret_cast<stats32::Text*>(Word(sim+0xaac)+28*j),q.Message(j).c_str());
        }
        U frame=0;
        Check(Call(0x87a3c0,{},{sim,P(&frame),P(input)})==P(&frame) && frame);
        Check(vm.Top()==int(q.FailReset()));
        Show(U(vm.Top()));
        if (q.FailReset()) Call(0x426690,{},{vm.Get(),1});
        U stream=Word(frame+16),start=Word(stream+16),end=Word(stream+20);
        Wire({reinterpret_cast<const char*>(start),end-start});
        std::printf("%s ",aibrain32::Result(vm).c_str());
        Show((Word(frame+0x2c)-Word(frame+0x28))/0x80);
        Show((Word(frame+0x3c)-Word(frame+0x38))/0x1e0);
        Show(Word(frame));Show(Word(frame+8));Show(Byte(frame+12));Show(Word(frame+0x1ec));
        Show(Byte(frame+0x1fd));Show(Byte(frame+0x1fe));Show(Byte(frame+0x1ff));
        Show(Word(sim+0x918));Show(Byte(sim+0x905));Show(Byte(sim+0x8fd));
        Show((Word(sim+0x910)-Word(sim+0x90c))/4);
        Check(!Word(sim+0x9bc) && !Word(sim+0x9c0));
        for (U j=0;j<4;++j) {
            Show(Word(frame+0x218+(j>=2 ? 0x10:0)+8*j)==P(owners[j]+1));
            Show(owners[j][1]);
        }
        for (U offset:{0x8b8,0xa08,0xa18,0xa88,0xa98,0xaa8})
            Check(!Word(sim+offset+4));
        Show((Word(frame+0x1e4)-Word(frame+0x1e0))/40);
        for (U p=Word(frame+0x1e0);p!=Word(frame+0x1e4);p+=4) Show(Word(p));
        for (U j=0;j<q.Count();++j) {
            Show(Word(Word(frame+0x170)+28*j+12));
            Show(Word(Word(frame+0x180)+12*j));
            Show(Word(Word(frame+0x1a0)+60*j+4));
            Show(Word(Word(frame+0x1b0)+4*j));
            auto& text=*reinterpret_cast<stats32::Text*>(Word(frame+0x22c)+28*j);
            std::printf("%s ",text.c_str());
        }
        Call(0x86ea00,{},{frame});
        Call(0xbbc8a0,{},{frame});
        for (U j=0;j<4;++j) Show(owners[j][1]);
    }
};
} // namespace framescript
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    taskcounts32::Prepare();
    bvser32::Redirect();
    stats32::PrepareValues();
    return framescript::Cases<framescript::Original>(argc,argv);
}
