#include "platoon_cargo_host.h"
#include "platoon_ferry_fixture.h"
#include "../src/moho/CommandPath.h"
#include "../src/moho/EntityAttach.h"

namespace ferryorder {
using namespace Moho;
struct Rules : pcargo::CargoRules {
    EntityCategory beacon,carrier;
    const EntityCategory& LookupCategory(const char* name) const override {
        if (!std::strcmp(name,"FERRYBEACON")) return beacon;
        if (!std::strcmp(name,"CARRIER")) return carrier;
        return CargoRules::LookupCategory(name);
    }
};

struct Driver : pcargo::Native {
    Rules lookup;
    Cells cells;
    PathGrid region{32,32,{0,0},cells.region},cost{32,32,{0,0},cells.cost};
    PathGrids paths;
    explicit Driver(Scenario s) : pcargo::Native(s.Case()),cells(s) {
        paths.regions={&region,&region};paths.costs={&cost,&cost};
        sim.mPathGrids=&paths;
        lookup.carriers=rules.carriers;
        lookup.beacon.mSet.Add(36);
        if (s.CarrierOnly()) {
            lookup.carrier.mSet.Add(34);
            units[2].mTransport=&ships[2];
        }
        sim.mRules=&lookup;
        if (s.Air())
            for (auto& unit:units) unit.mUnitVariable.mPathMove=PMT_Air;
        for (int i=0;i<2;++i) if (s.Child(i)) {
            auto& parent=units[s.Parent(i)];
            EntityChildren(parent).emplace_back(&units[i]);
            if (s.Attach(i)) units[i].mUnit77C.Set(&parent);
        }
    }
    ~Driver() {
        for (auto& unit:units) {
            EntityChildren(unit).clear();
            unit.mUnit77C.Set(nullptr);
        }
        sim.mRules=&rules;
    }
    void Issue(int action,Point& point) {
        auto goal=pcargo::Vec(point);
        switch (action) {
        case 0: Commands(FerryPlatoon(platoon,goal));break;
        case 1: Commands(UnloadPlatoon(platoon,rules.selected,goal));break;
        case 2: Commands(UnloadAllPlatoon(platoon,goal));break;
        case 3: Commands(UseFerryBeacon(platoon,rules.selected,units[4]));break;
        }
        point={goal.x,goal.y,goal.z};
    }
};
} // namespace ferryorder
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return ferryorder::Cases<ferryorder::Driver>(argc>1?std::atoi(argv[1]):1024);
}
