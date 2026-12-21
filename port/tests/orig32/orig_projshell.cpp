#include "entity_spawn.h"
#include "blueprint_types.h"
#include "../projshell_fixture.h"

namespace projshell {
using namespace spawn32;
struct Original : World {
    U type=0;
    unit32::Entity source;
    U listener[2]{},bp[0x280/4]{0x13544b8};
    Original() {
        unit32::RegisterUnits(false);
        Call(0x1079620);
        Call(0xb661b0);
        type=bptest::Describe(0x1550d24,0x3d8);
        Check(Word(type+0x40)-Word(type+0x3c)==60 && !taskcounts32::Count(0x78dfd0));
        Check(Word(Word(type+0x3c)+8)==0x338 && Word(Word(type+0x3c)+28)==0x33c);
        Check(Call(0x789540)==type);
    }
    ~Original() {
        bptest::ReleaseType(type);
        U data[26]{};
        Call(0xb5cb00,{0,P(data)});
        data[0]=Word(type);
        Call(0x78d6e0,{0,0,0,0,P(data)});
        Call(0x10ad960);
    }
    void Step(U i) {
        alignas(8) U buf[0x3d8/4]{};
        U p=P(buf),s=source.Obj();
        Check(Call(0x789b10,{},{p,sim})==p);
        U ref[2]{p+4,0};
        Word(p+4)=P(ref);
        Check(Call(0x78dfb0,{P(ref)})==p && Call(0x78dfc0,{P(ref)})==p);
        bptest::CheckObject(p,type);
        Check(Call(0x7895f0,{0,p})==p && Word(p+0x1a4)==sim);
        Check(Word(p+0x5c)==0x400 && Word(head)==p+0x60 && !Word(p+0x40));
        Check(taskcounts32::Count(0x78dfd0)==1 && !Word(p+0x2c8));
        Check(Word(p+0x330)==floats::Bits(.5f) && Word(p+0x334)==floats::Bits(-1) && Word(p+0x38c)==3);
        Check(Word(p+0x3b4)==1 && !Word(p+0x3b8) && Word(p+0x3cc)==U(-1));
        Check(!Word(p+0x318) && !Word(p+0x320) && !Word(p+0x2e0) && !Word(p+0x384));
        Check(!Word(p+0x3a4) && !Word(p+0x3a8) && !Word(p+0x3ac) && !Word(p+0x3b0));
        U attrs=Call(0x7895e0,{p});
        Check(attrs==p+0x390 && Word(attrs+4)==floats::Bits(-1) && Word(attrs+16)==floats::Bits(-1));
        auto link=[](U weak,U e) {
            Word(weak)=e+4;
            Word(weak+4)=Word(e+4);
            Word(e+4)=weak;
        };
        if (i&1) Word(p+0x1a8)=P(army);
        if (i&2) Word(p+0x194)=P(bp);
        if (i&4) link(p+0x368,s);
        if (i&8) link(p+0x360,s);
        if (i&16) SetText(p+0x370,"a long damage type name");
        if (i&32) link(p+0x2c8,P(listener));
        Word(p+0x3a4)=!!(i&64);
        Word(p+0x300)=floats::Bits(float(int(i)-83)*.125f);
        U target[8]{i%3,0,0,0,0,floats::Bits(float(i)*-1.5f),i-8,U(!!(i&4))};
        if (i&128) target[1]=s+4;
        Call(0x789610,{p,0,0,0,P(target)});
        if (i&256) Call(0x789610,{p,0,0,0,p+0x3b4});
        Print(i,Call(0x7895b0,{p})==P(army),Call(0x7895a0,{p})==P(bp),
              Call(0x7895c0,{p})==s,Word(p+0x360)==s+4,Call(0x789600,{p})&255,
              CallSSE(0x789620,{p}),Word(p+0x3b4),Word(p+0x3b8)==s+4,
              Word(p+0x3c8),Word(p+0x3cc),Word(p+0x3d0)&255);
        // The original Entity destructor always returns a slot. Simulate
        // the ID restoration performed by the enclosing archive.
        Word(p+0x190)=Allocate(0x10000000u);
        if (i%3==0) Call(0x789dc0,{},{p});
        else if (i%3==1) Call(0x789d90,{0,p},{0});
        else Call(0x78fe20,{0,p+0x34},{0});
        Check(!Word(s+4) && !listener[1] && !ref[0]);
        Check(!Call(0x78dfb0,{P(ref)}) && !Call(0x78dfc0,{P(ref)}));
        Check(!taskcounts32::Count(0x78dfd0) && Word(head)==head);
        ref[0]=ref[1]=1;
        Call(0x789db0,{P(ref)});
        Check(!ref[0] && !ref[1]);
    }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    spawn32::Prepare();
    int rc=projshell::Cases<projshell::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}
