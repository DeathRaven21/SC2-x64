#include "child_probe.h"
#include "ai_brain_lua.h"
#include "baseinit_fixture.h"
#include "../src/moho/AiSkirmishBaseState.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/AiSkirmishItem.h"
#include "../src/moho/AiMarker.h"
#include "../src/moho/SkirmishBlueprint.h"
#include "gpg/Log.h"
#include "../src/moho/AiBaseLua.h"
#include "../src/moho/AiSkirmishResourceManager.h"
#include "../src/moho/Unit.h"
#include "../src/moho/SimEconomy.h"
#include <windows.h>

namespace baseinit {
using namespace aibrain64;
struct Logger : gpg::LogTarget {
    void OnMessage(int,const std::string& text,const std::vector<std::string>&,int) override {
        std::puts(text.c_str());
    }
};
struct Data : Catalog {
    EntityCategory empty;
    RAiSkirmishEngineerBlueprint e0{Name(0),this},e1{Name(3),this};
    RAiSkirmishFactoryBlueprint f0{Name(1),this},f1{Name(4),this};
    RAiSkirmishFormBlueprint a0{Name(2),this},a1{Name(5),this};
    BlueprintIndex<RAiSkirmishEngineerBlueprint> engineers;
    BlueprintIndex<RAiSkirmishFactoryBlueprint> factories;
    BlueprintIndex<RAiSkirmishFormBlueprint> forms;
    const BlueprintIndex<RAiSkirmishEngineerBlueprint>* SkirmishEngineers() const override { return &engineers; }
    const BlueprintIndex<RAiSkirmishFactoryBlueprint>* SkirmishFactories() const override { return &factories; }
    const BlueprintIndex<RAiSkirmishFormBlueprint>* SkirmishForms() const override { return &forms; }
    RAiSkirmishEngineerBlueprint* FindSkirmishEngineer(const RResId& id) override {
        return Lookup(0,id.mName) ? &e0:nullptr;
    }
    RAiSkirmishFactoryBlueprint* FindSkirmishFactory(const RResId& id) override {
        return Lookup(1,id.mName) ? &f0:nullptr;
    }
    RAiSkirmishFormBlueprint* FindSkirmishForm(const RResId& id) override {
        return Lookup(2,id.mName) ? &a0:nullptr;
    }
    void Prepare(U i) {
        RAiSkirmishItemBlueprint* items[]{&e0,&f0,&a0,&e1,&f1,&a1};
        for (U j=0;j<6;++j) {
            items[j]->mBasePriority=100+j;
            items[j]->mMinDifficultyLevel=100;
        }
        for (U k=0;k<2;++k) {
            if (Include(i,3*k)) engineers[keys[k]]=k ? &e1:&e0;
            if (Include(i,3*k+1)) factories[keys[k]]=k ? &f1:&f0;
            if (Include(i,3*k+2)) forms[keys[k]]=k ? &a1:&a0;
        }
    }
    const EntityCategory& LookupCategory(const char* key) const override {
        Check(!std::strcmp(key,"MASSEXTRACTION"));
        return empty;
    }
};
struct Native : Host {
    Vm game{*this};
    AiBaseLuaBindings methods{game.groups,&sim};
    CEconomy econ;
    Data data;
    CSimResources deposits;
    AiMarkerUtility markers{&sim};
    CTaskStage stage;
    RAiSkirmishArchetypeBlueprint plan{"plan",&data};
    AiSkirmishStrategicManager strategy{game.self,sim,plan};
    Unit troop;
    AiSkirmishResourceManager* budget=nullptr;
    explicit Native(U i) {
        if (!i) {
            game.Describe("RequestExcessEconomy","moho.skirmish_base_manager_methods");
            game.Describe("AddSkirmishBase","AddSkirmishBase",true);
        }
        game.Initialize(init);
        data.Prepare(i);
        sim.mRules=&data;
        game.army.economy=&econ;
        econ.mTotals.mValues[0]={float(i+50),float(i+9),0};
        sim.mLua=game.L;
        sim.mResources=&deposits;
        sim.mGraphs=&markers;
        game.self.mCommandSpending=&strategy;
        game.self.mTaskStages[4]=&stage;
        troop.mVariable.mUnknown115=true;
        Check(troop.CScriptObject::Attach(Global(game.L,"troop")));
        Run(game.vm,"configure("+std::to_string(i)+")");
        childprobe::Run(game.L,"childPosition()");
        childprobe::Run(game.L,"childItems()");
        auto* base=strategy.FindBase("INITIAL");
        budget=base->mResources;
        auto& s=*base->mState;
        AiSkirmishManager* jobs[]{s.mEngineers.get(),s.mFactories.get(),s.mFormations.get()};
        for (U k=0;k<3;++k) for (auto* item:jobs[k]->mItems)
            std::printf("[%u/%s]",k,item->mName.c_str());
    }
    ~Native() {
        strategy.mBases.clear();
        strategy.mOwnedBases.clear();
        stage.DestroyThreads();
        game.self.mCommandSpending=nullptr;
        game.self.mTaskStages[4]=nullptr;
    }
    void Share(float x,U r) { budget->Distribute(x,EEconResource(r)); }
    void Fill(U r) { budget->FillCaps(EEconResource(r)); }
    void Show(U r) {
        for (int j=0;j<9;++j) Value(Bits(budget->Stored(ESkirmishResourceType(j),EEconResource(r))));
    }
};
} // namespace baseinit

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    baseinit::Logger logger;
    gpg::GetLogBuffer()->AddTarget(&logger);
    return baseinit::Cases<baseinit::Native>(argc,argv);
}
