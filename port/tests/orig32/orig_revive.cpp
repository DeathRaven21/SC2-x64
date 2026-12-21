#include "entity_spawn.h"
#include "addweapon_bp.h"
#include "navigation_agent.h"
#include "../revive_fixture.h"

namespace revive {
using bvser32::Word;
using nav32::Byte;
struct Rules {
    U* vt;
    U methods[51]{},category[8]{},bits=1,empty[8]{},mask=0;
    static U __thiscall Lookup(Rules* self,const char* name) {
        return P(self->mask>>Key(name)&1?self->category:self->empty);
    }
    Rules():vt(methods) {
        methods[50]=P(reinterpret_cast<void*>(Lookup));
        category[4]=P(&bits);category[5]=category[4]+4;
    }
};
struct Army {
    U* vt;
    U pad[64]{},methods[48]{},brain[0xf4/4]{};
    scripttask32::Stage stages[6];
    static U __thiscall Brain(Army* a) { return P(a->brain); }
    static U __thiscall False(Army*) { return 0; }
    Army():vt(methods) {
        methods[7]=P(reinterpret_cast<void*>(Brain));
        methods[2]=methods[47]=P(reinterpret_cast<void*>(False));
        for (U i=0;i<6;++i) Word(P(brain)+0xdc+i*4)=P(stages[i].data);
    }
};
static bool __stdcall Animation(U,const char* name,int slot,const char* kind,int layer) {
    Check(!std::strcmp(name,"Resurrection") && slot==-1 && !kind && layer==-1);
    Show(0xf1);return true;
}
struct Original : spawn32::World {
    Rules rules;
    Army army;
    U bp[0x940/4]{0x135aef0},b=P(bp),weapon[0x3e0/4]{},weapons[5]{};
    addweapon::Blueprint active[3];
    U map[0x1578/4]{},physics[5]{},world=0;
    std::uint16_t samples[17*17]{};
    U heights[3]{P(samples),17,17},refs[12]{},paths[5]{0,P(refs),P(refs+6),P(refs+6),P(refs+12)};
    U group=P(paths),normal=sim+0x980;
    unsigned char cells[256]{};
    nav32::Grid grid{16,16,cells};
    Original() {
        U binding=Word(0x1528288);
        Call(bvser32::Slot(binding,0),{0,binding},{P(vm.wrapper)});
        Word(0x18cebbc)=0x7fc00000;Word(0x18f9ab8)=0;
        Check(!vm.Run(addweapon::setup));Check(!vm.Run(script));
        Call(0x408d00,{normal});
        for (U i=0;i<12;++i) refs[i]=P(grid.owner);
        for (U i=0;i<17*17;++i) samples[i]=std::uint16_t(i*5);
        map[0]=P(heights);map[0x1534/4]=1;map[0x1538/4]=Raw(9);
        Word(0x18ca52c)=sim;Word(0x18ca514)=5;Byte(0x18ca50d)=0;
        Word(0x18df5cc)=0x7f800000;
        Word(sim+0x8cc)=P(&rules);Word(sim+0x8d0)=P(map);Word(sim+0xab8)=P(physics);
        Word(sim+0x930)=P(&world);Word(sim+0x92c)=P(&group);
        Word(b+0xb0)=Raw(2);Word(b+0xb4)=Raw(3);Word(b+0xb8)=Raw(4);
        Word(b+0xbc)=Word(b+0xc0)=Word(b+0xc4)=Word(b+0xc8)=Word(b+0xcc)=Raw(1);
        Word(b+0x740)=Raw(40);Word(b+0x874)=Raw(.5f);
        Byte(b+0x884)=1;Byte(b+0x886)=1;Word(b+0x7fc)=7;
        Word(b+0x8e4)=P(weapons);Byte(P(weapon)+0x12b)=1;
    }
    ~Original() { Call(0x408d40,{},{normal});Word(0x18ca52c)=0; }
    void Trace(U u) {
        U mask=0;
        for (U off:{0x758,0x75c,0x760,0x764,0x768,0x848,0x84c,0x850,0x854,0x858,0x85c,0x860,0x864,0x2ac,0x1dc})
            mask=mask*2+(Word(u+off)!=0);
        Show(mask);Show(Word(u+0x94));Show(Word(u+0x18c)>>8&65535);
        Show(Word(u+0x324));Show(Word(u+0x330));Show(Word(u+0x358));Show(Word(u+0x35c));
        U attacker=Word(u+0x848);
        Show(attacker?(Word(attacker+0x94)-Word(attacker+0x90))/4:0);Show(Byte(u+0x9b2));
        Show(Word(u+0x734));Show(Byte(u+0x9b1));Show(Byte(u+0x2d4));
        if (U m=Word(u+0x758)) {
            Show(Word(m+4));Show(Word(m+0x4c));Show(Word(m+0x54));Show(Word(m+0x80));
        }
        Show(Word(head)==u+0x68);Show(Word(normal)==normal);Show(Word(normal+8)==normal+8);
        for (U i:{0,2,3}) {
            U stage=P(army.stages[i].data);
            Show(Word(stage)==stage);Show(Word(stage+8)==stage+8);
        }
    }
    void Test(const Sample& d) {
        unit32::Unit unit;
        U u=unit.Obj(),e=unit.Entity();
        Call(0xb428a0,{0,0,0,0,P(&world)});
        U id=Allocate(0);
        Check(Call(0x75dc80,{0,0,0,0,0,sim},{e,id,0x800})==e);
        Word(e)=0x1375a6c;Word(e+0x34)=0x1375b24;
        scripttask32::Attach(vm,e,"actor");
        rules.mask=d.mask;Word(u+0x1b0)=P(&army);Word(u+0x19c)=b;Word(u+0x1ac)=sim;
        Word(u+0x94)=Raw(0);Word(u+0x98)=Raw(128);Word(u+0x154)=d.layer;
        Word(u+0xa0)=Raw(1);Word(u+0xb0)=Raw(5);Word(u+0xb4)=Raw(6);Word(u+0xb8)=Raw(7);
        Word(u+0x324)=Raw(.75f);Word(u+0x330)=Raw(.5f);Word(u+0x6c4)=Raw(-4);
        Word(u+0x358)=1;Word(u+0x35c)=7;Word(u+0x738)=d.carrier?0x100:0;
        Word(u+0x830)=d.animation?u:0;
        Word(b+0xa8)=d.shape;Word(b+0x7b4)=d.type;
        Word(b+0x55c)=b;Word(b+0x560)=b+(d.build?28:0);
        Call(0xb7f3f0,{sim+0x58});
        U n=0;
        if (d.dummy) weapons[n++]=P(weapon);
        for (U i=0;i<d.count;++i) {
            active[i].Prepare(i,d);
            weapons[n++]=active[i].b;
        }
        if (d.dummy) weapons[n++]=P(weapon);
        Word(b+0x8e8)=P(weapons+n);
        if (d.prior) {
            Call(0x798e10,{0,0,0,0,u},{d.type});
            Call(0x79b240,{u});
        }
        if (d.queues) for (U off:{0x75c,0x760,0x764}) {
            U p=Call(0xefe00e,{},{off==0x764?20u:44u});
            if (off==0x764) Call(0x794d80,{u,0,0,0,p});
            else Call(0x794c10,{},{p,u});
            Word(u+off)=p;
        }
        Byte(u+0x18d)=d.dead;Byte(u+0x18e)=0;Byte(u+0x9b1)=1;Byte(e+0x1a1)=d.destroyed;
        Call(0x79b380,{0,e},{d.self?e:0,P("test"),Raw(d.fraction)});
        Trace(u);
        Call(0x79b240,{u});
        Trace(u);
        if (U motion=Word(u+0x758)) {
            Call(0x7b2b40,{0,0,0,0,0,motion});Call(0xbbc8a0,{},{motion});Word(u+0x758)=0;
        }
        Call(0x75e140,{0,e});Call(0x408ec0,{0,stage});
        Call(0x408ec0,{0,normal});
        for (auto& stage:army.stages) stage.Tick();
        Check(Word(db+0x18)==db+0x18 && Word(head)==head && !Find(id));
        Call(0xb42900,{0,0,0,0,0,P(&world)});
        Check(!vm.Top());Call(0x46f8c0,{},{vm.Get(),P("result")});
        std::puts(reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});Check(!vm.Run("result=''"));
    }
};
} // namespace revive
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    spawn32::Prepare();nav32::Redirect();
    for (unsigned f:{0x10671e0,0x106c0c0,0x106c0a0,0x106e400,0x106e430}) Call(f);
    HookJump(0x71e470,reinterpret_cast<void*>(revive::Animation));
    int rc=revive::Cases<revive::Original>(argc,argv);
    weaponvm::Finish();return rc;
}
