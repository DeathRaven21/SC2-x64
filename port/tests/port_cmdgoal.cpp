#include "../src/moho/NavigationGoal.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "cmdgoal_fixture.h"

namespace cmdgoal {
using namespace Moho;
struct Spec : ISpec {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};
struct Army : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Native {
    Unit unit;
    Spec spec;
    RUnitBlueprint bp{"goal",&spec};
    Army army;
    STIMap map{16,8};
    explicit Native(const Data& d) {
        bp.mFootprint.mSizeX=d.sizes[0]&255;
        bp.mFootprint.mSizeZ=d.sizes[0]>>8;
        bp.mAltFootprint.mSizeX=d.sizes[1]&255;
        bp.mAltFootprint.mSizeZ=d.sizes[1]>>8;
        bp.mPhysics.mSkirtOffsetX=d.physics[0];bp.mPhysics.mSkirtOffsetZ=d.physics[1];
        bp.mPhysics.mSkirtSizeX=d.physics[2];bp.mPhysics.mSkirtSizeZ=d.physics[3];
        unit.mConstant.mBlueprint=&bp;
        std::memcpy(&unit.mVariable.mTransform28.position,d.pos,12);
        unit.mVariable.mUnknown117=d.alternate;
        army.mVariable.mUnknown10C=d.flag;
        if (!map.SetPlayableArea({2,1,14,6})) std::abort();
    }
    void Trace(const Data& d) {
        auto& p=unit.GetPosition();
        std::printf("%u",unsigned(army.Flag194()));
        for (bool full:{false,true}) std::printf("%u",unsigned(WithinMap(map,p,d.margin,full)));
        auto* fp=unit.GetFootprint();
        std::printf("%x",fp==&bp.mFootprint ? 0xdc:0xec);
        auto cell=FootprintCell(*fp,p);
        Dump(&cell,4);
        NavigationGoal tile(cell);
        Dump(&tile,sizeof tile);
        gpg::Rect2i a{},b{};
        std::memcpy(&a,d.area,sizeof a);
        std::memcpy(&b,d.other,sizeof b);
        NavigationGoal area(a,b);
        Dump(&area,sizeof area);
        auto skirt=UnitSkirtBounds(unit);
        Dump(&skirt,sizeof skirt);
    }
};
} // namespace cmdgoal
int main(int argc,char** argv) {
    return cmdgoal::Cases<cmdgoal::Native>(argc,argv);
}
