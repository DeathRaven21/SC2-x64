#include "platoon_cargo_host.h"
#include "platoon_action_lua.h"
#include "../platoon_ferry_fixture.h"

namespace ferryorder {
using namespace platoon32;
struct Driver : pcargo::Original {
    Category beacon{},carrier{};
    Cells cells;
    struct Grid {
        std::uint16_t w=32,h=32;
        U count=32*32,origin=0;
        const std::uint8_t* bytes;
        explicit Grid(const std::uint8_t* p) : bytes(p) {}
    } region{cells.region},cost{cells.cost};
    U r=P(&region),c=P(&cost),grids[4]{P(&r),P(&r),P(&c),P(&c)};
    U path[5]{0,P(grids),P(grids+2),P(grids+2),P(grids+4)},manager=P(path);
    U navigation[0x48/4]{};
    U children[N][2]{},childCount[N]{};
    static U __thiscall Lookup(void* self,const char* key) {
        auto& driver=*static_cast<Driver*>(current);
        if (!std::strcmp(key,"FERRYBEACON")) return P(&driver.beacon);
        if (!std::strcmp(key,"CARRIER")) return P(&driver.carrier);
        return CategoryLookup(self,key);
    }
    explicit Driver(Scenario s) : pcargo::Original(s.Case()),cells(s) {
        Word(sim+0x92c)=P(&manager);
        beacon.Init();carrier.Init();
        beacon.Add(36);
        if (s.CarrierOnly()) {
            carrier.Add(34);
            Word(units[2].Obj()+0x864)=P(ships[2]);
        }
        rules.vt[50]=P(reinterpret_cast<void*>(Lookup));
        if (s.Air())
            for (auto& unit:units) Word(unit.Obj()+0x35c)=5;
        for (int i=0;i<2;++i) if (s.Child(i)) {
            int j=s.Parent(i);
            children[j][childCount[j]++]=units[i].Entity();
            if (s.Attach(i)) Word(units[i].Obj()+0x77c)=units[j].Obj()+4;
        }
        for (int i=0;i<N;++i) {
            auto v=Call(0x67a530,{0,units[i].Entity()});
            Word(v+4)=P(children[i]);
            Word(v+8)=P(children[i]+childCount[i]);
        }
    }
    ~Driver() {
        beacon.Reset();carrier.Reset();
        for (auto& unit:units) Word(unit.Obj()+0x77c)=0;
    }
    void IssueScript(int op,Scenario s) {
        platoonactions32::Script script(*this);
        aibrain32::PutCategory(vm,rules,"all",{32,33,34,35,36});
        aibrain32::PutCategory(vm,rules,"odd",{33,35});
        U cmd[N][0x170/4]{},queue[N][8]{},refs[N][2]{};
        for (U i=0;i<N;++i) {
            U u=units[i].Obj();
            Word(u+0x318)=(s.n+i)%4 ? 1u<<21:0;
            Word(u+0x75c)=P(queue[i]);
            queue[i][4]=P(refs[i]);
            queue[i][5]=queue[i][4]+8;
            refs[i][0]=P(cmd[i])+4;
            cmd[i][0x160/4]=units[Beacon(s,i)].Obj()+4;
        }
        script.Run("p0:GetFerryBeacons()");
        for (U i=0;i<N;++i) {
            Word(units[i].Obj()+0x318)=0;
            Word(units[i].Obj()+0x768)=P(navigation);
            Word(units[i].Obj()+0x75c)=P(queues+i);
        }
        script.Run(ScriptCall(op,s));
    }
    void Issue(int action,Point& point) {
        cmdlist32::Vector result{};
        U p=platoon.Obj(),out=P(&result);
        switch (action) {
        case 0: Check(Call(0x8467b0,{},{p,out,P(&point)})==out);break;
        case 1: Check(Call(0x847190,{},{p,out,P(&selected),P(&point)})==out);break;
        case 2: Check(Call(0x847690,{},{p,out,P(&point)})==out);break;
        case 3: Check(Call(0x847ab0,{0,P(&selected)},{p,out,units[4].Obj()})==out);break;
        }
        Commands(result);
    }
};
} // namespace ferryorder
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    platoonactions32::Prepare({0x107ef80,0x107ef90,0x107efa0,0x107efb0,0x107efc0,0x107efd0,
                               0x107efe0,0x107eff0,0x107f000,0x107f010,0x107f020,0x107f030,
                               0x107f040,0x107f050,0x107f060,0x107f070,0x107f080,0x107f090,
                               0x107f0a0,0x107f0b0,0x107f0c0,0x107f0d0,0x107f0e0,0x107f0f0,
                               0x107f100,0x107f110,0x107f120,0x107f130});
    HookJump(0xb7d2b0,reinterpret_cast<void*>(skirmres::Log));
    int result=ferryorder::Cases<ferryorder::Driver>(argc>1?std::atoi(argv[1]):1024);
    porder::Finish();
    return result;
}
