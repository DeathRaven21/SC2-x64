#include "ai_brain_lua.h"
#include "unitterrain_fixture.h"
#include "../src/moho/AiAttacker.h"
#include "../src/moho/UnitWeapon.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitTerrain.h"
#include "../src/moho/CommandGroups.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/WeaponBlueprint.h"
#include "../src/moho/DiskBootstrap.h"
#include "../src/moho/STIMap.h"
#include <direct.h>
#include <process.h>

namespace unitterrain {
using namespace Moho;
struct Agent final : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
struct Native : IAiAttacker,NavigationGroupPlanner {
    ScriptState vm;
    STIMap map{16,16};
    Sim sim;
    aibrain64::Catalog rules;
    RUnitBlueprint bp{"unit",&rules};
    RWeaponBlueprint weapons[3]{{"a",&rules},{"b",&rules},{"c",&rules}};
    Unit unit;
    Agent agent;
    mutable UnitWeapon actual[3];
    U count=0;
    void SetDesiredTarget(const SCommandTarget&) override { std::abort(); }
    unsigned WeaponCount() const override { return count; }
    UnitWeapon* WeaponAt(unsigned i) const override { return &actual[i]; }
    void ChangeAgentLayer(NavigationAgent& a,unsigned n) override {
        Check(&a==&agent);Number(0x700+n);
    }
    Native() {
        auto* L=vm.Get();
        CScriptObject::Register(L);
        aibrain64::Run(vm,init);
        Check(unit.CScriptObject::Attach(aibrain64::Global(L,"actor")));
        // The first metatable lookup leaves a registry miss on the stack.
        Check(lua_gettop(L)==1);lua_pop(L,1);
        const auto root="tmp_unitterrain_"+std::to_string(_getpid());
        const auto path=root+"/TerrainTypes.lua";
        Check(!_mkdir(root.c_str()));
        auto* fp=std::fopen(path.c_str(),"wb");Check(fp);
        Check(std::fwrite(script,1,sizeof(script)-1,fp)==sizeof(script)-1);
        std::fclose(fp);
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        DISK_GetFileSystem()->AddSearchPath(root.c_str(),"/lua/common",true);
        Check(map.LoadTerrainTypes(L));
        DISK_SetFileSystem({});
        Check(!std::remove(path.c_str()));Check(!_rmdir(root.c_str()));
        for (U z=0;z<16;++z) for (U x=0;x<16;++x) map.SetTerrainType(x,z,(x+3*z)%4);
        bp.mFootprint={2,3,15,0,0,0,0};bp.mAltFootprint={4,1,15,0,0,0,0};
        sim.mMap=&map;sim.mGroupPlanner=this;sim.mLua=L;
        unit.mSim=&sim;unit.mConstant.mBlueprint=&bp;
        for (U j=0;j<3;++j) {
            actual[j].mUnit=&unit;actual[j].mBlueprint=&weapons[j];
        }
    }
    void Apply(const Changes& v) {
        aibrain64::Run(vm,"result=''");
        unit.mVariable.mLayer=ELayer(v.old);
        unit.mVariable.mUnknown117=v.alt;
        unit.mTerrainType=std::uint8_t(v.terrain);
        unit.mUnknown9B2=false;
        count=v.count;
        unit.mNavigationAgent=v.agent?&agent:nullptr;
        unit.mAttacker=count?this:nullptr;
        for (U j=0;j<3;++j) {
            actual[j].mFlags7C=0xfff;
            auto& table=weapons[j].mFireTargetLayerCaps.mLayers;
            table.clear();
            table[ELayer(v.mask&(1u<<j)?v.layer:127)]=ELayer((v.mask>>(j*5))&31);
        }
        ChangeUnitLayer(unit,ELayer(v.layer));
        ChangeUnitLayer(unit,ELayer(v.layer));
        RefreshNavigationLayer(unit);
        for (auto p:{v.from,v.from,v.to}) {
            UpdateUnitTerrain(unit,p);Number(unit.mTerrainType);
        }
        Number(unit.mVariable.mLayer);Number(unit.mUnknown9B2);
        for (auto& w:actual) Number(w.mFlags7C);
        std::printf("%s",aibrain64::Result(vm).c_str());
        Check(!lua_gettop(vm.Get()));
    }
};
} // namespace unitterrain
int main(int argc,char** argv) { return unitterrain::Run<unitterrain::Native>(argc,argv); }
