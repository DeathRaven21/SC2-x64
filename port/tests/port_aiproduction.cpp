#include "ai_brain_lua.h"
#include "aiproduction_fixture.h"
#include "../src/moho/AiBuilder.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/CommandDispatch.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/Unit.h"
#include <windows.h>

namespace production {
using namespace aibrain64;
struct Rules : Catalog {
    RUnitBlueprint bp[types]{{names[0],this},{names[1],this},{names[2],this},{names[3],this},
                             {names[4],this},{names[5],this},{names[6],this},{names[7],this}};
    EntityCategory factory,mobile;
    mutable std::string trace;
    Rules() {
        for (U j=0;j<types;++j) bp[j].mBlueprintOrdinal=int(ordinals[j]);
        Set(mobile,4);
        Set(factory,15);
    }
    void Set(EntityCategory& c,U mask) {
        c=EntityCategory{};
        c.mHelper.mRules=this;
        for (U j=0;j<types;++j) if (mask & (1u<<j)) c.mSet.Add(ordinals[j]);
    }
    RBlueprint* AtOrdinal(int n) const override {
        trace+=std::to_string(n)+",";
        for (U j=0;j<types;++j) if (unsigned(n)==ordinals[j]) return const_cast<RUnitBlueprint*>(bp+j);
        return nullptr;
    }
    RUnitBlueprint* FindUnit(const RResId& id) override {
        trace+=id.mName+",";
        for (U j=0;j<types;++j) if (id.mName==names[j]) return bp+j;
        return nullptr;
    }
    const EntityCategory& LookupCategory(const char* name) const override {
        trace+=std::string(name)+",";
        if (!std::strcmp(name,"MOBILE")) return mobile;
        Check(!std::strcmp(name,"FACTORY"));
        return factory;
    }
};
struct Native : Host,IAiCommandDispatch {
    Rules data;
    Vm game{*this};
    EntityDB entities;
    CCommandDB db{&sim};
    Unit units[producers];
    CAiBuilderImpl builders[producers];
    CUnitCommandQueue queues[producers][2];
    U wakes=0;
    void Wake() override { ++wakes; }
    Native() {
        game.Describe("BuildPlatoon","CanBuildPlatoon",true);
        game.Initialize(init);
        sim.mRules=&data;
        sim.mLua=game.L;
        sim.mEntities=&entities;
        sim.mCommandManager=&db;
        auto& army=game.army;
        army.mConstant.mIndex=2;
        army.mUnitSets.resize(producers);
        army.mFirstUnitOrdinal=32;
        army.mLastUnitOrdinal=35;
        for (U j=0;j<producers;++j) {
            auto& unit=units[j];
            Check(unit.CScriptObject::Attach(Global(game.L,Name(j).c_str())));
            unit.mConstant.mEntity.value=j+1;
            unit.mConstant.mBlueprint=&data.bp[j];
            unit.mArmy=&army;
            unit.mSim=&sim;
            unit.mDispatch=unit.mAlternateDispatch=this;
            unit.mCommandQueue=&queues[j][0];
            unit.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(-1);
            builders[j].mUnit=&unit;
            queues[j][0].mUnit=queues[j][1].mUnit=&unit;
            Check(army.mUnitSets[j].Insert(&unit).second && entities.Index(unit));
        }
        {
            CAiBrain expired;
            Check(expired.Attach(Global(game.L,"dead")));
        }
        for (auto* script:failures) Run(game.vm,script);
    }
    ~Native() { for (auto& unit:units) entities.Unindex(unit); }
    void Candidates(U trial) {
        std::vector<Unit*> src;
        Check(src.empty());
        for (U j=0;j<8;++j) src.push_back(&units[(trial+j)%producers]);
        auto copy=src;
        Check(src.data()!=copy.data());
        src.pop_back();
        src.insert(src.begin()+trial%8,&units[(trial+1)%producers]);
        for (auto* list:{&src,&copy}) {
            Check(!list->empty() && list->size()==8);
            for (auto* unit:*list) Show(unit->GetId().value);
        }
    }
    void Step(U i) {
        wakes=0;
        data.trace.clear();
        data.Set(game.army.mVariable.mCategories[1],Allowed(i));
        for (U j=0;j<producers;++j) {
            auto& unit=units[j];
            U flags=Flags(i,j);
            unit.mBuilder=flags&2 ? nullptr:builders+j;
            unit.mAlternateQueue=flags&1 ? &queues[j][1]:nullptr;
            unit.mVariable.mUnknown114=(flags&4)!=0;
            unit.mVariable.mUnknown115=(flags&8)!=0;
            unit.mUnknown1A1=(flags&16)!=0;
            data.bp[j].mBuild.mBuildSingle=(flags&32)!=0;
            data.Set(data.bp[j].mEconomy.mBuildable,Buildable(i,j));
            data.Set(unit.GetAttributes().mCategory,Restricted(i,j));
        }
        Run(game.vm,"sample("+std::to_string(i)+")");
        std::printf("%u %s %s ",i,Result(game.vm).c_str(),data.trace.c_str());
        Candidates(i);
        Show(wakes);Show(U(db.mCommands.size()));
        for (auto& pair:queues) for (auto& q:pair) {
            Show(U(q.mCommands.size()));
            for (auto& ref:q.mCommands) {
                auto& c=*ref.Get();
                Check(c.mVariable.mType==UNITCOMMAND_BuildFactory);
                Show(c.mConstant.mId);
                Show(c.mConstant.mBlueprint->mBlueprintOrdinal);
            }
            q.Clear();
        }
        while (!db.mCommands.empty()) {
            auto [id,c]=*db.mCommands.begin();
            Show(id);Show(c->mConstant.mBlueprint->mBlueprintOrdinal);
            delete c;
        }
        std::puts("");
    }
};
} // namespace production
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return production::Cases<production::Native>(argc,argv);
}
