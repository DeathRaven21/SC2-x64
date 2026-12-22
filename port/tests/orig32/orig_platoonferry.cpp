#include "platoon_cargo_host.h"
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
    porder::Prepare();
    int result=ferryorder::Cases<ferryorder::Driver>(argc>1?std::atoi(argv[1]):1024);
    porder::Finish();
    return result;
}
