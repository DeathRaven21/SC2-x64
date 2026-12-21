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
    const EntityCategory& LookupCategory(const char* key) const override {
        Check(!std::strcmp(key,"MASSEXTRACTION"));
        return empty;
    }
};
struct Native : Host {
    Vm game{*this};
    AiBaseLuaBindings methods{game.groups};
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
            game.Describe("AddResourceManagerType","moho.skirmish_base_manager_methods");
            game.Describe("AddSkirmishBase","AddSkirmishBase",true);
        }
        game.Initialize(init);
        sim.mRules=&data;
        sim.mLua=game.L;
        sim.mResources=&deposits;
        sim.mGraphs=&markers;
        game.self.mCommandSpending=&strategy;
        game.self.mTaskStages[4]=&stage;
        troop.mVariable.mUnknown115=true;
        Check(troop.CScriptObject::Attach(Global(game.L,"troop")));
        Run(game.vm,"configure("+std::to_string(i)+")");
        childprobe::Run(game.L,"childPosition()");
        budget=strategy.FindBase("INITIAL")->mResources;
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
