#include "ai_brain_lua.h"
#include "unit_runtime.h"
#include "sim_unit_map.h"
#include "../unitctrl_fixture.h"

namespace unitctrl {
using namespace aibrain32;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static int __cdecl Number(const char* value) { return std::atoi(value); }
struct Original {
    script32::State vm;
    Sim sim;
    Brain brain;
    unit32::Unit actor,other;
    unitmap32::DB<2> db;
    U army[0x310/4]{0x137c9bc};
    U a=P(army),s=P(&sim),u=actor.Obj(),players[4][9]{},request[4]{},list[1]{a};
    U bp[32]{},category[8]{},bits=0;
    static inline U group=0;
    static U __thiscall LookupSet(void*,const char* name) {
        Check(!std::strcmp(name,"TRANSPORTATION"));
        Show(0xaaa);
        return group;
    }
    Original() {
        sim.rules.vt[50]=P(reinterpret_cast<void*>(LookupSet));
        group=P(category);category[2]=1;
        category[4]=P(&bits);category[5]=P(&bits)+4;
        bp[0x5c/4]=37;
        Word(other.Obj()+0x19c)=P(bp);
        Apply(vm);
        blueprint32::Run(vm,init);
        brain.Attach(vm,"brain");
        brain.At(0x34)=a;brain.At(0xcc)=s;
        Word(a+0x268)=s;Word(a+0x26c)=P(&brain);
        Word(s)=0x1381b24;Word(s+0x8dc)=P(vm.wrapper);Word(s+0x9cc)=P(&db);
        Word(s+0x938)=P(list);Word(s+0x93c)=P(list+1);
        Word(s+0x948)=P(players);Word(s+0x94c)=P(players+4);
        for (auto& p:players) p[7]=15;
        for (U j=0;j<2;++j) {
            U e=j ? other.Entity():actor.Entity();
            Call(0x4fb060,{},{e});
            unit32::SetupEntity(e,true);
            scripttask32::Attach(vm,e,j?"actor2":"actor");
            Word(e+0x1a4)=s;Word(e+0x1a8)=a;
            db.nodes[j].key=Word(e+0x190)=j?83:target;
            db.nodes[j].value=e;
        }
        Word(u+0x388)=15;
        Call(0x402ec0,{0,a+0x148});
    }
    ~Original() {
        Call(0x402df0,{0,a+0x148});
        Call(0x4034a0,{0,u+0x370});
        Call(0x4fb400,{},{actor.Entity()});Call(0x4fb400,{},{other.Entity()});
    }
    void Fire(const Sample& x) {
        Call(0x402df0,{0,a+0x148});
        U result[3]{};
        for (U j=0;j<4;++j) if (x.mask&(1u<<j))
            Call(0x404650,{0,0,0,0,j,P(result)},{a+0x148});
        Word(s+0x90c)=Word(s+0x910)=P(request);Word(s+0x914)=P(request+4);
        Byte(s+0x906)=x.cheats;
        Call(0xb7f3f0,{s+0x58});
        Byte(a+0x1e8)=x.blocked;
        Byte(u+0x18d)=x.dead;Byte(u+0x18e)=0;
        for (U j=0;j<11;++j) Byte(u+0x360+j)=(x.flags>>j)&1;
        Word(u+0x738)=x.commands;Word(u+0x73c)=x.toggles;
        Word(u+0x1f4)=x.sel&1?other.Entity()+4:0;
        Word(u+0x318)=x.sel&2?1<<14:0;
        bits=(x.sel&4)?32:0;
        Word(u+0x740)=x.fire;Word(u+0x314)=x.scriptBits;
        Call(0x405770,{0,u+0x370},{P("old"),3});
        Call(0x87b7a0,{0,s},{x.player});
        blueprint32::Run(vm,"result=''");
        doFire(x);
        if (x.repeat) doFire(x);
        Show(Call(0x7947f0,{0,u})&255);
        Show(Call(0x794800,{0,u})&255);
        for (U j=2;j<11;++j) Show(Byte(u+0x360+j));
        Show(Word(u+0x740));Show(Word(u+0x314));Show(Byte(u+0x18e));
        U mask=Word(a+0x150)==Word(a+0x154)?0:Word(Word(a+0x150));
        U count=0;
        for (U j=0;j<4;++j) count+=(mask>>j)&1;
        Show(count);Show((mask>>x.player)&1);Show((Word(s+0x910)-P(request))/4);
        Text(reinterpret_cast<stats32::Text*>(u+0x370)->c_str());Text(Result(vm));
        U digest[4];Call(0xb7fcd0,{0,0,0,0,s+0x58,P(digest)});
        for (auto v:digest) Show(v);
        Check(!vm.Top());
    }
    void doFire(const Sample& x) {
        U name=P(x.name.c_str());
        if (x.kind<10) Call(0x87c0c0,{0,s},{target,name,P(x.value.c_str())});
        else if (x.kind==12) Call(0x87b7f0,{0,s});
        else if (x.kind==13) Call(0x87ba60,{0,s});
        else {
            U data[5]{};Get(P(vm.wrapper),data,"data");
            if (x.kind==10) Call(0x87d1e0,{0,s},{name,P(data)});
            else {
                U ids[10]{},result[3]{};
                Call(0x402ec0,{0,P(ids+2)});
                U flag=1;
                for (U id:{target,83u,69u}) {
                    if (x.sel&flag) Call(0x404650,{0,0,0,0,id,P(result)},{P(ids+2)});
                    flag*=2;
                }
                Call(0x87d340,{0,s},{name,P(data),P(ids)});
                Call(0x402df0,{0,P(ids+2)});
            }
            Release(data);
        }
    }
};
} // namespace unitctrl
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    for (unsigned f:{0x106b8e0,0x106b900,0xb661b0}) Call(f);
    HookJump(0xeff37c,reinterpret_cast<void*>(unitctrl::Number));
    return unitctrl::Cases<unitctrl::Original>(argc,argv);
}
