#include "platoon_order_host.h"
#include "../platoon_teleport_fixture.h"

namespace teleporter {
using namespace platoon32;
struct Original : porder::Original {
    Case test;
    Cells cells;
    struct Grid {
        std::uint16_t w=32,h=32;
        U padding=0,origin=0;
        const std::uint8_t* data;
        explicit Grid(const std::uint8_t* p) : data(p) {}
    } region{cells.region},cost{cells.cost};
    U r=P(&region),c=P(&cost),grids[4]{P(&r),P(&r),P(&c),P(&c)};
    U path[5]{0,P(grids),P(grids+2),P(grids+2),P(grids+4)},manager=P(path);
    U vt[0xc]{},carrier=P(vt);
    Category gates{};
    Platoon pool;
    U root=0,task=0,gate=units[1].Obj();

    static U __thiscall CategoryLookup(void* self,const char* name) {
        if (!std::strcmp(name,"TELEPORTATION")) return P(&static_cast<Original*>(current)->gates);
        return LookupSet(self,name);
    }
    static bool __thiscall CanLoad(void*,void*) {
        return static_cast<Original*>(current)->test.CanLoad();
    }
    static void SetPosition(U unit,Point p) {
        std::memcpy(reinterpret_cast<void*>(unit+0xb0),&p,12);
    }
    explicit Original(Case q) : porder::Original(Trial{11}),test(q),cells(q) {
        blueprint32::Run(vm,script);
        Word(sim+0x92c)=P(&manager);Word(sim+0x920)=400;
        gates.Init();
        if (!q.Absent()) gates.Add(33);
        rules.vt[50]=P(reinterpret_cast<void*>(CategoryLookup));
        pool.Init(world,"ArmyPool","AI","pattern");pool.At(0x34)=sim;
        for (int i=0;i<N;++i) {
            auto u=units[i].Obj();
            SetPosition(u,q.UnitPos(i));
            Word(u+0x18c)=q.Dead(i)?256:0;
            Word(u+0x35c)=q.Type(i);
            Word(u+0x738)=q.NoOrders()?0:~0u;
            if (q.Extra() && i>=2) Call(0x8421d0,{0,0,0,0,0,U(i-1)},{platoon.Obj(),u});
        }
        Call(0x4fb060,{},{gate+8});unit32::SetupEntity(gate+8,true);
        scripttask32::Attach(vm,gate+8,"gate");
        vt[10]=P(reinterpret_cast<void*>(CanLoad));
        if (!q.MissingCarrier()) Word(gate+0x864)=P(&carrier);
        Word(types[1].Obj()+0x24c)=Bits(256);
        Word(types[1].Obj()+0x664)=Bits(q.Cooldown());
        Call(0x8421d0,{},{pool.Obj(),gate});
        platoon.At(0x12c)=U(q.Initial())<<24;
        root=Call(0xefe00e,{},{0x44});
        Check(Call(0x9008f0,{0,platoon.Obj()},{root})==root);
        platoon.At(0x100)=root;
    }
    void Begin() {
        U blank[0x5c/4]{};
        Check(Call(0x904a20,{0,0,0,0,P(blank)})==P(blank));
        Check(blank[0]==0x1387c28 && !blank[3] && !blank[7] && !blank[19] && !blank[20]);
        blank[7]=platoon.Obj();blank[22]=test.Initial();
        Call(0x904c40,{0,P(blank)},{0});
        auto p=test.Goal();
        Call(0x905320,{},{root,Bits(p.x),Bits(p.y),Bits(p.z),test.Squad()});
        task=Word(Word(root+12)+16);
        Check(Word(task)==0x1387c28 && Word(task+0x28)==root+0x3c);
        Word(task+0x24)=test.Phase();
        Trace();
    }
    void Trace() {
        Value(Phase());Value(Word(task+0x4c)==gate+4);
        for (int i=0;i<3;++i) Value(Word(task+0x58)>>(8*i)&255);
        Value(platoon.At(0x12c)>>24);Value(Call(0x842110,{platoon.Obj()},{gate}));
        auto& links=*reinterpret_cast<cmdlist32::Vector*>(task+0x2c);
        Value(links.Size());
        for (U i=0;i<links.Size();++i) Value(Word(links.At(i)+0x40));
        Point p{};
        Check(Call(0x843000,{0,platoon.Obj(),0,0,0,P(&p)})==P(&p));
        Value(Call(0x842f50,{0,platoon.Obj()}));
        Value(Bits(p.x));Value(Bits(p.y));Value(Bits(p.z));
    }
    int Phase() const { return Word(task+0x24); }
    int Step() { int n=Call(0x904ef0,{0,task});Value(n);Trace();return n; }
    void Kill() { Word(gate+0x18c)=256; }
    void Advance() { SetPosition(units[0].Obj(),{21,1,6}); }
    void Release() {
        Call(0x408210,{0,0,0,0,root});
        Value(platoon.At(0x12c)>>24);
        U size=(Word(army+0x2c4)-P(world.list))/4;
        Value(size);
        if (size==2) return;
        Check(size==3);
        U reset=world.list[2],r=Word(reset+0x100);
        Value(Call(0x842110,{reset},{gate}));Value(Word(r+0x40));
        Value(Call(0x9009e0,{0,r}));
        U child=Word(Word(r+12)+16);
        Check(Word(child)==0x1387c74 && Word(child+0x40)==gate+4);
        Word(gate+0x30c)=test.LastTick();
        Value(Call(0x905580,{0,child}));
        if (Call(0x841720,{reset},{gate})&255) {
            Word(sim+0x920)=1200;
            Value(Call(0x905580,{0,child}));
        }
        Value(Call(0x841720,{reset},{gate})&255);Value(Call(0x841720,{pool.Obj()},{gate})&255);
        Call(0x80efd0,{0,army},{reset});
    }
    void Close() {
        Call(0x900960,{0,root},{1});platoon.At(0x100)=0;
        Word(gate+0x864)=0;
        Call(0x4fb400,{},{gate+8});
        gates.Reset();
    }
};
} // namespace teleporter
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    Call(0x107eb90);
    if (Call(0x84a9a0)!=0x1577dcc) return 3;
    Call(0x107ed30);
    using namespace platoon32;
    U blank[0x48/4]{};
    Check(Call(0x9053b0,{0,0,0,0,P(blank)})==P(blank));
    Check(blank[0]==0x1387c74 && !blank[3] && !blank[7] && !blank[16] && !blank[17]);
    Call(0x905430,{0,0,P(blank)});
    int result=teleporter::Cases<teleporter::Original>(argc>1?std::atoi(argv[1]):384);
    porder::Finish();
    return result;
}
