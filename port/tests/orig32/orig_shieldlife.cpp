#include "entity_spawn.h"
#include "blueprint.h"
#include "../shieldlife_fixture.h"

namespace shieldlife {
using namespace spawn32;

struct Original : World {
    unit32::Unit unit;
    unit32::Entity other;
    U metas[2][3]{{0,0,0},{0,0,1}};
    U mesh[0x70/4]{},lod[14]{},sets[3][13]{};
    U varMethods[3]{0,0,P(reinterpret_cast<void*>(Value))};
    U var[2]{P(varMethods)},values[1]{P(var)};
    static U __thiscall Value(U x) { return x+4; }
    Original() {
        Word(0x18dd01c+12)=0;Word(sim+0x9fc)=P(values);Word(sim+0xa00)=P(values)+4;
        Word(sim+0xac0)=Call(0x8679b0);
        Word(sim+0x9e0)=Word(sim+0xb18)=~0u;
        armies[0]=P(metas[0]);armies[1]=P(metas[1]);
        Word(P(mesh)+0x64)=P(lod);Word(P(mesh)+0x68)=P(lod+14);
        lod[11]=P(sets);lod[12]=P(sets+3);
        SetText(P(sets[0]+1),"Base");SetText(P(sets[1]+1),"Field");
        SetText(P(sets[2]+1),"Long Owner Texture");
    }
    ~Original() {
        for (auto& set:sets) Call(0x4034a0,{0,P(set+1)});
        Call(0x867770,{sim+0xabc});
    }
    void Trace(U p,U owner) {
        for (U off:{0x8c,0x90,0x94,0x148,0x1d8,0x240,0x244,0x300,0x304,0x308,0x30c,0x310,0x314,0x318})
            Show(Word(p+off));
        Show(Word(p+0x188)&0xffff);Show(Word(p+0x36c)&0xffffff);
        Show(Word(owner+0x180));Show(Word(unit.Obj()+0x328));
        Show(Word(p+0x4c));Show(Word(p+0x50));Show(Word(p+0x1d4)!=0);
        if (Word(p+0x1d4)) for (U i=0;i<6;++i) Show(Word(p+0x24c+4*i));
        Show(Word(p+0x324)-Word(p+0x320));
        if (Word(p+0x324)!=Word(p+0x320))
            for (U i:{0x344,0x348,0x34c}) Show(Word(p+i));
    }
    void Run(const Sample& q,U i) {
        U raw[0x370/4]{},p=P(raw),d[0x78/4]{},owner=q.owner?unit.Entity():other.Obj();
        if (!(i%5)) {
            Check(Call(0x8a84b0,{},{p,sim})==p);
            Check(!Word(p+0x308) && !Word(p+0x30c) && Word(p+0x324)==p+0x330);
            Check(Word(p+0x2d0)==p+0x2d0 && !Word(sim+0xac4));
            // The shell must acquire an ID before the original destructor releases it.
            U reserve=Allocate(0x40000000);
            Call(0x75dec0,{0,sim},{p,reserve});
            Call(0x8ad1f0,{0,p+0x34},{0});
            Call(0x408ec0,{0,stage});
        }
        Word(owner+0x78)=P(mesh);Word(owner+0x180)=99;Word(unit.Obj()+0x328)=Bits(-1);
        Word(sim+0x920)=q.tick;
        blueprint32::Run(vm,setup);
        d[0]=sim;d[1]=owner;d[7]=q.team;d[8]=q.shape;
        d[9]=Bits(q.x);d[10]=Bits(q.y);d[11]=Bits(q.z);
        d[19]=Bits(q.hp);d[20]=Bits(q.regen);d[21]=Bits(q.absorb);d[22]=Bits(q.reflect);
        SetText(P(d+12),"");SetText(P(d+23),q.material);
        Call(0x46f8c0,{},{vm.Get(),P("item")});
        Call(0x46f450,{0,P(d+2)},{P(vm.wrapper),U(-1)});
        Check(Call(0x8a8610,{},{p,P(d)})==p);
        Call(0x41f710,{0,P(d+2)});
        for (U j:{12,23}) Call(0x4034a0,{0,P(d+j)});
        Call(0x426690,{},{vm.Get(),U(vm.Top())});
        U id=Word(p+0x190);Show(id);
        Check(Call(0x8a81c0,{p})==owner && Find(id)==p && Word(sim+0xac4)==1);
        Check(Word(db+0x18)==p+0x2d0 && Word(owner+4)==p+0x2f8 && taskcounts32::Count(0x8ab8e0)==1);
        Trace(p,owner);
        Call(0x8a8170,{p,0,0,0,0,0,Bits(q.reflect+.5f)});
        Call(0x8a8180,{p,0,0,0,0,0,Bits(q.absorb-.5f)});
        Word(p+0x8c)=Bits(q.hp*.25f);
        Call(0x8a7ef0,{p+0x330});Word(p+0x324)+=32;
        Word(p+0x344)=76;Word(p+0x348)=q.tick-(q.expire?41:40);Word(p+0x34c)=1;
        *reinterpret_cast<unsigned char*>(p+0x36d)=1;
        Check(Call(0x8a8850,{0,p})==1);
        Trace(p,owner);
        Call(0x8a90c0,{0,0,0,0,p});
        Call(0x8a81a0,{p,0});Call(0x8a9150,{p},{0});
        Call(0x760f00,{0,p},{0});Call(0x8a9230,{0,p},{0});
        Call(0x8a8190,{p,q.tick+1});Call(0x8a81b0,{p,U(q.restore)});
        for (U t=0;t<3;++t) {
            Word(sim+0x920)=q.tick+t;
            Check(Call(0x8a8850,{0,p})==1);
            Trace(p,owner);
        }
        if (i&1) Call(0x8a85f0,{0,p},{0});
        else Call(0x8a89e0,{},{p});
        Check(!Find(id) && !Word(sim+0xac4) && !Word(owner+4) && !taskcounts32::Count(0x8ab8e0));
        Check(Word(head)==head && Word(db+0x18)==db+0x18);
        Show(Word(owner+0x180));
        Call(0x408ec0,{0,stage});Call(0x76ce40,{},{db});
        std::puts(blueprint32::Result(vm).c_str());
    }
};
} // namespace shieldlife
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    spawn32::Prepare();
    int rc=shieldlife::Cases<shieldlife::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}
