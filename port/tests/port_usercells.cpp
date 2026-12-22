#include "usercells_fixture.h"
#include "SpatialTree.h"
#include "STIMap.h"
#include "UnitBlueprint.h"
#include "UserWorldView.h"

namespace usercells {
using namespace Moho;
struct Native {
    struct Rules final : ISpec {
        int NextBlueprintOrdinal() override { return 1; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } spec;
    STIMap map{width,height};
    SpatialTree scene;
    RUnitBlueprint fixed{"fixed",&spec},moving{"mobile",&spec};
    std::unique_ptr<UserUnit[]> units{new UserUnit[113]};
    SpatialTreeEntry entries[113];
    Native() {
        scene.Resize(width,height);
        moving.mPhysics.mMotionType=ERuleBPUnitMovementType(1);
    }
    void Add(Site s,U j) {
        auto& unit=units[j];
        auto& type=s.Mobile(j) ? moving : fixed;
        type.mFootprint.mSizeX=s.ObstacleX();
        type.mFootprint.mSizeZ=s.ObstacleZ();
        unit.mBlueprint=&type;
        unit.mPosition={s.PosX(j),0,s.PosZ(j)};
        unit.mFlags698=s.Flags(j);
        unit.mBeingBuilt=s.Built(j);
        auto* entity=static_cast<UserEntity*>(&unit);
        if (s.Pending(j)) entries[j].Attach(scene,entity,s.Mask(j));
        else entries[j].Attach(scene,entity,s.Mask(j),{unit.mPosition,unit.mPosition});
    }
    bool Clear(Site s,int x,int z) {
        SFootprint fp{};
        fp.mSizeX=s.SizeX();
        fp.mSizeZ=s.SizeZ();
        return UserFootprintClear(map,scene,fp,{std::int16_t(x),std::int16_t(z)});
    }
    void Remove(U j) { entries[j].Detach(); }
};
} // namespace usercells
int main(int argc,char** argv) { return usercells::Run<usercells::Native>(argc,argv); }
