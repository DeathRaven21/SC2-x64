#include "ai_brain_lua.h"
#include "aistrategy_fixture.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/SkirmishBlueprint.h"
#include "../src/moho/Unit.h"
#include "gpg/Log.h"
#include <windows.h>

namespace strategy {
using namespace aibrain64;
struct Logger : gpg::LogTarget {
    void OnMessage(int,const std::string& text,const std::vector<std::string>&,int) override {
        std::puts(text.c_str());
    }
};
struct Data : Catalog {
    EntityCategory ParseCategory(const char* key) override {
        Check(!std::strcmp(key,"FACTORY"));
        EntityCategory cat;
        cat.mHelper.mRules=this;
        cat.mSet.Add(37);
        return cat;
    }
};
struct Native : Host {
    Vm game{*this};
    Data catalog;
    RAiSkirmishArchetypeBlueprint bp{"plan",&catalog};
    RUnitBlueprint unitBP{"a",&catalog};
    Unit troop;
    AiSkirmishStrategicManager manager{game.self,sim,bp};
    Native() {
        game.Describe("SetUseAlternateBehaviors","AddResourceManagerType");
        game.Describe("PrintResourceData","StrategicManagerSetDifficultyLevel");
        game.Describe("SkirmishUnitVeterancyIncrease","SkirmishUnitVeterancyIncrease",true);
        game.Initialize(init);
        sim.mRules=&catalog;
        game.self.mCommandSpending=&manager;
        bp.mBlueprintOrdinal=42;
        troop.mConstant.mBlueprint=&unitBP;
        Check(troop.CScriptObject::Attach(Global(game.L,"troop")));
    }
    ~Native() { game.self.mCommandSpending=nullptr; }
    void Prepare(U i) {
        unitBP.mBlueprintOrdinal=37+(i&1);
        for (U r:{0,1}) manager.mResources->mBudgets.at(EEconResource(r))->mDemand=12.5f+r;
    }
    std::string Exercise(U i) {
        Run(game.vm,"exercise("+std::to_string(i)+")");
        return Result(game.vm);
    }
    void Dump(U i) {
        Value(catalog.calls);
        Value(manager.mDifficulty);
        Value(manager.mTargetPreference);
        Value(manager.mNeedRadar);
        Value(manager.mUseAlternateBehaviors);
        auto& m=*manager.mResources;
        auto key=ESkirmishResourceType(i%8);
        for (auto r:{ECON_ENERGY,ECON_MASS}) {
            auto& b=*m.mBudgets.at(r);
            Value(Bits(b.mDemand));
            Value(Bits(m.Stored(key,r)));
            Value(Bits(m.Available(key,r)));
            Value(Bits(m.Available(ESKIRMISHRES_All,r)));
            Value(b.mType);
            Value(b.MoreStored(key,ESKIRMISHRES_Slush));
            for (auto* table:{&b.mStored,&b.mPercent,&b.mCaps}) {
                Value(U(table->size()));
                for (auto& [k,v]:*table) {
                    Value(k); Value(Bits(v));
                }
            }
        }
    }
};
} // namespace strategy

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    strategy::Logger logger;
    gpg::GetLogBuffer()->AddTarget(&logger);
    return strategy::Cases<strategy::Native>(argc,argv);
}
