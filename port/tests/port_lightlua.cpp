#include "ai_brain_lua.h"
#include "lightlua_fixture.h"
#include "../src/moho/LightLua.h"
#include "../src/moho/DynamicLightPool.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitLifecycle.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/EntitySpatial.h"
#include <windows.h>

namespace lightlua {
using namespace aibrain64;
struct Native {
    ScriptState vm;
    Sim sim;
    Unit unit;
    Entity entity;
    ReconBlip blips[3];
    Native() {
        Unit::RegisterReflection();
        gpg::SER_RunHelpers();
        LuaInitGroups groups;
        LightLuaBindings bind(groups,&sim);
        for (auto* f=groups.sim.First();f;f=f->Next())
            std::printf("%s [%s] [%s]\n",f->Name(),f->Category(),f->Help());
        groups.sim.Apply(vm.Get());
        Run(vm,init);
        Require(unit.CScriptObject::Attach(Global(vm.Get(),"unit")));
        Require(entity.CScriptObject::Attach(Global(vm.Get(),"entity")));
        lua_settop(vm.Get(),0);
        unit.mConstant.mEntity.value=12;
        entity.mConstant.mEntity.value=19;
        for (U i=0;i<3;++i) blips[i].mConstant.mEntity.value=23+i;
    }
    ~Native() { DynamicLightPool::Get().Clear(); }
    void Play(const std::string& s,U n) {
        auto& links=unit.EnsureLifecycle().mReconBlips;
        links.resize(n,nullptr);
        for (U i=0;i<n;++i) links[i]=blips+i;
        Run(vm,s);
        std::printf(" %s",Result(vm).c_str());
        DumpCount(U(sim.mNewLights.size()*sizeof(DynamicLight)));
        for (auto& item:sim.mNewLights) {
            Require(DynamicLightPool::Get().Active(item.id));
            Dump(&item,sizeof(item)/4);
        }
        DumpCount(U(sim.mRemovedLights.size()*sizeof(U)));
        Dump(sim.mRemovedLights.data(),unsigned(sim.mRemovedLights.size()));
        sim.mNewLights.clear();
        sim.mRemovedLights.clear();
        Entity* objects[]{&unit,&entity,blips,blips+1,blips+2};
        for (auto* e:objects) {
            const auto bytes=e->mSpatial ? U(e->mSpatial->lights.size()*sizeof(DynamicLight)):0;
            DumpCount(bytes);
            if (bytes) {
                Dump(e->mSpatial->lights.data(),bytes/4);
                e->mSpatial->lights.clear();
            }
        }
        links.resize(0,nullptr);
    }
};
} // namespace lightlua

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return lightlua::Cases<lightlua::Native>(argc,argv);
}
