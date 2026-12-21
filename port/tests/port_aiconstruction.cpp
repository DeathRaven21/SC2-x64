#include "ai_brain_lua.h"
#include "aiconstruction_fixture.h"
#include "../src/moho/AiConstructionUtility.h"
#include "../src/moho/Unit.h"
#include <windows.h>

namespace {
using namespace aibrain64;
using namespace aiconstruction;
struct Driver : Catalog {
    ScriptState vm;
    Sim sim;
    BlueprintIndex<RUnitBlueprint> index;
    std::array<std::unique_ptr<RUnitBlueprint>,ids.size()> bp;
    std::unique_ptr<AiConstructionUtility> object;
    mutable unsigned calls=0;
    const BlueprintIndex<RUnitBlueprint>* Units() const override {
        ++calls;
        return &index;
    }
    explicit Driver(int trial) {
        sim.mRules=this;
        sim.mLua=vm.Get();
        for (unsigned i=0;i<ids.size();++i) {
            bp[i]=std::make_unique<RUnitBlueprint>(ids[i],this);
            if (trial%13) index[Key(trial,i)]=bp[i].get();
        }
        {
            auto copy=index;
            Check(copy.size()==index.size());
            if (!copy.empty()) {
                Check(&*copy.begin()!=&*index.begin());
                Check(copy.begin()->second==index.begin()->second);
            }
        }
        if (trial%3==0) {
            object=std::make_unique<AiConstructionUtility>();
            object->mSim=&sim;
        } else object=std::make_unique<AiConstructionUtility>(sim);
        Check(object->mSim==&sim && !Done() && !Size() && !Factions() && !Count());
    }
    unsigned Done() const { return object->mInitialized; }
    unsigned Size() const { return unsigned(object->mBuildingIdToType.size()); }
    unsigned Factions() const { return unsigned(object->mBuildingTypeToId.size()); }
    unsigned Count() const { return unsigned(object->mTemplates.size()); }
    unsigned Index(unsigned i) const {
        Unit u;
        u.mConstant.mBlueprint=bp[i].get();
        return AiConstructionUtility::FactionIndex(u);
    }
    std::string Read(const std::string& script) {
        Run(vm,script);
        object->Initialize();
        Check(!lua_gettop(vm.Get()) && object->BuildingId("bad",0).empty() &&
              object->BuildingId("Factory",Factions()).empty());
        return Result(vm);
    }
    unsigned Find(const char* key) const {
        auto* found=object->FindTemplate(key);
        for (unsigned i=0;i<ids.size();++i) if (bp[i].get()==found) return i+1;
        Check(!found);
        return 0;
    }
    std::string Build(const char* key,unsigned faction) const { return object->BuildingId(key,faction); }
};
} // namespace

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    aiconstruction::Cases<Driver>(argc>1 ? std::atoi(argv[1]):128);
}
