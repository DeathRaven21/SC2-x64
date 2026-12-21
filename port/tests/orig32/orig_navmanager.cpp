#include "navigation_agent.h"
#include "../navmanager_fixture.h"
#include <initializer_list>

namespace navmanager {
using nav32::Read;
using nav32::Write;
using nav32::Byte;
struct Original {
    U manager=0,agents[count]{},handles[groups]{};
    Original() { Call(0xb428a0,{0,0,0,0,P(&manager)});Check(manager); }
    ~Original() {
        for (U i=0;i<groups;++i) Drop(i);
        Call(0xb42900,{0,0,0,0,0,P(&manager)});
    }
    bool Exists(U i) { return agents[i]; }
    void Create(const Step& q) {
        U a=agents[q.unit]=Call(0xb42950,{P(&manager)},{Bits(q.x),Bits(q.z),P(q.dir)});
        Out(Read(a));Out(Read(a+0x28));Out(Byte(a+0x18)&3);
        for (U j:{0xc,0x10,0x19,0x1d,0x2c,0x30,0x38}) Out(Read(a+j));
        U p=Read(a+8);
        Out(Read(p));Out(Byte(p+4));Out(Byte(p+5)&3);
        for (U j:{8,0xc,0x10,0x14,0x18,0x1c,0x20,0x24}) Out(Read(p+j));
        Out(Byte(p+0x28));Out(Read(p+0x2c));Out(Read(p+0x30));Out(Byte(p+0x34));
        for (U j:{0x60,0x64,0x6c,0x70,0xa4}) Out(Read(a+j));
        Out(Byte(a+0xd8)&3);
        Byte(p+0x34)=q.amount;
        Write(p,Bits(float(q.amount)*.03125f));
    }
    void Remove(U i) {
        Check(Call(0xb42990,{P(&manager),0,0,0,0,agents[i]})&255);
        agents[i]=0;
    }
    void Clear() {
        Call(0xb42940,{P(&manager)});
        for (auto& a:agents) a=0;
    }
    void Drop(U i) {
        if (!handles[i]) return;
        U h=handles[i];
        Check(Call(0xb41c20,{0,0,0,0,0,Read(Read(h))},{manager})&255);
        Check(!Read(h) && Read(h+8)==1);
        Call(0xbbc8a0,{},{h});
        handles[i]=0;
    }
    void Layer(U i,U p) { Call(0xb429a0,{P(&manager),0,0,0,agents[i]},{p}); }
    void Join(U i,U group) {
        U h=P(handles+group);
        if (!handles[group]) Call(0xb429d0,{P(&manager),0,0,0,h});
        Call(0xb37ac0,{0,0,0,0,agents[i]},{h});
    }
    void Handoff(U i,U group) {
        Write(Read(handles[group])+4,agents[i]);
        Leave(i);
    }
    void Leave(U i) { Call(0xb379e0,{},{agents[i]}); }
    void Show(Step& q) {
        U table=Read(manager+0x10);
        for (U j=Read(table+4);j;j=Read(table+12*j+4)) {
            U a=Read(table+12*j);
            Out(j);Out(Read(a+0x48));
            U h=Read(a+0x44);
            Out(h && Read(h) ? Read(Read(h)):0);
        }
        Out(0);table=Read(manager+0x3c);
        for (U j=Read(table+4);j;j=Read(table+12*j+4)) Out(j);
        Out(0);
        for (U h:handles) {
            if (!h) { Out(0);continue; }
            U g=Read(h),slots=Read(g+0x84);
            Out(Read(g));Out((Read(g+0x88)-slots)/64-Read(g+0x98)-1);
            Out(Byte(g+10)&15);Out(Byte(g+0x2c));
            Out(Read(g+0x58));Out(Read(g+0x50));Out(Byte(g+0x75));
            Out(Read(g+4)?Read(Read(g+4)):0);
            Out(Read(g+0x3c));Out(Byte(g+0x4c)&3);
            Out(Read(g+0x40));Out(Read(g+0x38));Out(Read(g+0x76)&0xffff);
            for (U j=Read(slots+0x38);j;j=Read(slots+64*j+0x38)) {
                U p=slots+64*j;
                Out(j);Out(Read(Read(p)));Out(Byte(p+8));Out(Byte(p+0x35)&7);
                Out(Read(p+0x24));Out(Read(p+0x28));
            }
            Out(0);
        }
        nav32::Grid cost(16,16,q.cost);
        Call(0xb427c0,{manager,P(&cost)});
    }
};
} // namespace navmanager
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    nav32::Redirect();
    return navmanager::Run<navmanager::Original>(argc,argv);
}
