#include "unit_runtime.h"
#include "sim_spawn.h"
#include "sim_unit_map.h"
#include "spatial_entities.h"
#include "../simworld_fixture.h"

namespace simworld {
using bvser32::Word;
using spawn32::Capture;
inline unsigned char& Byte(U address) { return *reinterpret_cast<unsigned char*>(address); }
struct Pose { U v[7]; };
static void __thiscall Warp(U,Pose pose) { Show(3);Raw(&pose,7); }
extern "C" void __cdecl Prop(const char* name,U* args) {
    Show(2);Name(name);Raw(reinterpret_cast<void*>(args[1]),7);
    Show(args[2]);Show(args[3]&255);Show(args[4]&255);
}
static __attribute__((naked)) void TakeProp() {
    asm volatile("pushl %esp\n\tpushl %ecx\n\tcall _Prop\n\taddl $8,%esp\n\tret");
}
extern "C" void __cdecl Research(const U* cmd,const U* args) {
    Show(4);Raw(cmd,5);Show(args[2]&255);
}
static __attribute__((naked)) void TakeResearch() {
    asm volatile("pushl %esp\n\tpushl %esi\n\tcall _Research\n\taddl $8,%esp\n\tret");
}
struct Rules {
    U* vt=slots;
    U slots[17]{},reply=0;
    static U __thiscall Find(Rules* self,U* s) {
        Name(reinterpret_cast<const char*>(s[6]>=16 ? s[1]:P(s+1)));
        return self->reply;
    }
    Rules() { slots[15]=P(reinterpret_cast<void*>(Find)); }
};
struct Original {
    const Input& in;
    U memory[0xb00/4]{},sim=P(memory),army[2][0x320/4]{},list[2]{},bp[0x660/4]{},decode[7]{};
    U proxy=sim+0xac8,blocks[10]{},pages[10][4]{},requesters[4]{};
    unit32::Entity plain;
    unit32::Unit unit;
    unitmap32::DB<2> db;
    unitmap32::DB<1> entries;
    U research[4]{0,0,P(entries.head),1};
    Rules rules;
    explicit Original(const Input& x) : in(x) {
        Word(sim)=0x1381b24;
        Word(sim+0x8cc)=P(&rules);rules.reply=x.lookup?P(bp):0;
        Word(sim+0x9cc)=P(&db);
        Word(sim+0x9d4)=P(research);
        entries.nodes[0].key=x.slot;entries.nodes[0].value=x.live;
        Word(sim+0x954)=x.source;Byte(sim+0x906)=x.cheats;
        Word(sim+0x90c)=Word(sim+0x910)=P(requesters);Word(sim+0x914)=P(requesters+4);
        Word(sim+0xae8)=Word(sim+0xaec)=sim+0xae8;
        Word(proxy)=P(&proxy);Word(proxy+16)=P(blocks);Word(proxy+20)=10;
        for (U i=0;i<10;++i) blocks[i]=P(pages[i]);
        Word(sim+0x938)=P(list);Word(sim+0x93c)=P(list+2);
        for (U j=0;j<2;++j) {
            U a=list[j]=P(army[j]);
            Word(a)=0x137c9bc;Byte(a+0x30c)=1;Byte(a+0x1e8)=x.blocked;
            Word(a+0x150)=P(&x.mask);Word(a+0x154)=P(&x.mask)+4;
            U e=j?unit.Entity():plain.Obj();
            db.nodes[j].key=Word(e+0x190)=17+j;db.nodes[j].value=e;
            Word(e+0x1a4)=sim;Word(e+0x1a8)=P(army);
            Word(e+0x98)=Word(e+0x1cc)=floats::Bits(1);
        }
        Call(0xb7f3f0,{sim+0x58});
        U record=0;
        Call(0x7ee400,{P(decode),0,P(&record)},{sim,0,0});
    }
    ~Original() { Call(0x7ee440,{},{P(decode)}); }
    void Fire() {
        U message[20]{P(in.message.data()),P(in.message.data()+in.message.size())};
        Call(0x7ee4f0,{0,P(decode)},{P(message)});
        if (Capture::calls) {
            auto& d=Capture::last;
            Check(Capture::calls==1 && d.army==list[in.army] && d.bp==P(bp));
            Show(1);Raw(d.pose,7);Show(d.flag24);Show(d.flag25);Show(d.flag30);
            Show(d.mode);Show(d.builder!=0);Show(d.data[0]!=0);
        }
        Capture::Reset();
    }
    void Report() {
        U e=plain.Obj(),u=unit.Entity();
        Show(Byte(e+0x1a1));Show(Byte(u+0x1a1));
        Show(Word(proxy+28));
        for (U j=0;j<Word(proxy+28);++j) Show(Word(pages[j/4][j%4]+0x190));
        Show(Word(e+0x60)!=e+0x60);Show(Word(u+0x60)!=u+0x60);
        if (Word(e+0x60)!=e+0x60 && in.type==13) Raw(&Word(e+0x98),15);
        Show((Word(sim+0x910)-P(requesters))/4);
        for (U p=P(requesters);p<Word(sim+0x910);p+=4) Show(Word(p));
        U digest[4];Call(0xb7fcd0,{0,0,0,0,sim+0x58,P(digest)});Raw(digest,4);
    }
};
} // namespace simworld
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();spatial32::Prepare();
    spawn32::Capture::Install();
    HookJump(0x808920,reinterpret_cast<void*>(simworld::TakeProp));
    HookJump(0x79d790,reinterpret_cast<void*>(simworld::Warp));
    HookJump(0x8c0860,reinterpret_cast<void*>(simworld::TakeResearch));
    return simworld::Run<simworld::Original>(argc,argv);
}
