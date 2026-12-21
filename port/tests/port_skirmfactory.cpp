#include "ai_brain_lua.h"
#include "skirmfactory_fixture.h"
#include "../src/moho/AiBuilder.h"
#include "../src/moho/AiSkirmishItem.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/SkirmishBlueprint.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/CommandDispatch.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/Unit.h"
#include "gpg/Log.h"
#include <windows.h>

namespace skirmfactory {
using namespace aibrain64;
struct Log final : gpg::LogTarget {
    void OnMessage(int,const std::string& s,const std::vector<std::string>&,int) override {
        std::puts(s.c_str());
    }
};
struct Rules : Catalog {
    EntityCategory factory,empty;
    std::string trace;
    RUnitBlueprint* targets[5]{};
    Case test{};
    Rules() { factory.mSet.Add(32); }
    const EntityCategory& LookupCategory(const char* key) const override {
        return std::strcmp(key,"FACTORY") ? empty:factory;
    }
    RUnitBlueprint* FindUnit(const RResId& key) override {
        U j=test.Id(key.mName.c_str());
        trace+=char('a'+j);
        return test.Missing() && j==2 ? nullptr:targets[j];
    }
};
struct Native final : Host,IAiCommandDispatch {
    Rules catalog;
    Vm game{*this};
    EntityDB entities;
    CCommandDB db{&sim};
    Unit unit;
    CAiBuilderImpl builder;
    CUnitCommandQueue primary{&unit},alternate{&unit};
    U wakes=0;
    CRandomStream rng;
    RAiSkirmishArchetypeBlueprint plan{"plan",&catalog};
    AiSkirmishStrategicManager strategic{game.self,sim,plan};
    AiSkirmishBase base;
    AiSkirmishResourceManager local{sim};
    RAiSkirmishFactoryBlueprint spec{"Produce",&catalog};
    AiSkirmishItem item;
    RUnitBlueprint producer{"builder",&catalog};
    std::unique_ptr<RUnitBlueprint> targets[5];
    void Wake() override { ++wakes; }
    explicit Native(Case c) {
        game.Initialize("brain={} other={} builder={}");
        sim.mRules=&catalog;
        sim.mLua=game.L;
        sim.mEntities=&entities;
        sim.mCommandManager=&db;
        sim.mTick=c.Tick();sim.mRandom=&rng;
        rng.mTwister.Seed(c.Seed());
        game.army.mConstant.mIndex=2;
        game.self.mCommandSpending=&strategic;
        base.mResources=&local;
        producer.mBlueprintOrdinal=32;
        Check(unit.CScriptObject::Attach(Global(game.L,"builder")));
        unit.mConstant.mEntity.value=1;
        unit.mConstant.mBlueprint=&producer;
        unit.mArmy=&game.army;unit.mSim=&sim;
        unit.mSkirmishBase=&base;
        unit.mDispatch=unit.mAlternateDispatch=this;
        unit.mCommandQueue=&primary;
        if (c.Alternate()) unit.mAlternateQueue=&alternate;
        if (c.Builder()) unit.mBuilder=&builder;
        auto& attr=unit.GetAttributes();
        attr.mCommandCaps=ERuleBPUnitCommandCaps(-1);
        Check(entities.Index(unit));
        catalog.test=c;
        for (U j=0;j<c.Types();++j) {
            targets[j]=std::make_unique<RUnitBlueprint>(c.Name(j),&catalog);
            auto* ptr=catalog.targets[j]=targets[j].get();
            ptr->mBlueprintOrdinal=33+j;
            ptr->mEconomy.mMassValue=c.Cost(j,1);
            ptr->mEconomy.mEnergyValue=c.Cost(j,0);
            if (c.Allowed(j)) game.army.mVariable.mCategories[1].mSet.Add(33+j);
            if (c.Buildable(j)) producer.mEconomy.mBuildable.mSet.Add(33+j);
            if (c.Restricted(j)) attr.mCategory.mSet.Add(33+j);
        }
        spec.mSkirmishResourceType=ESkirmishResourceType(c.Storage());
        spec.mAnnounceItem=c.Announce();
        for (auto r:{ECON_ENERGY,ECON_MASS}) {
            attr.mValues[21+r]=c.Scale(r);
            for (auto* m:{strategic.mResources.get(),&local}) {
                if (c.Storage()<8) m->AddType(spec.mSkirmishResourceType,r,.31f,-1.f);
                m->Credit(c.Balance(m==&local,r),ESkirmishResourceType(c.Deposit()),r);
                m->Credit(1.75f,ESKIRMISHRES_Slush,r);
            }
        }
        for (U j=0;j<c.Choices();++j) {
            auto& v=spec.mPlatoons.emplace_back();
            for (U k=0;k<c.Size(j);++k) v.push_back({c.Name(c.Entry(j,k)),c.Count(j,k)});
        }
        item.mBlueprint=&spec;item.mBrain=&game.self;item.mStarts=3;
    }
    ~Native() {
        entities.Unindex(unit);
        game.self.mCommandSpending=nullptr;
    }
    bool Can() { return item.CanApply(unit); }
    void Perform() { item.Apply(unit,game.self); }
    void Lookup() {
        std::printf("[%s]",catalog.trace.c_str());catalog.trace.clear();
    }
    void Dump() {
        Value(item.mStarts);Value(rng.mTwister.mIndex);Value(wakes);Value(U(db.mCommands.size()));
        for (auto* q:{&primary,&alternate}) {
            Value(U(q->mCommands.size()));
            for (auto& p:q->mCommands) {
                auto& command=*p.Get();
                Value(command.mConstant.mId);
                Value(command.mVariable.mType);
                Value(command.mConstant.mBlueprint->mBlueprintOrdinal);
            }
            q->Clear();
        }
        while (!db.mCommands.empty()) delete db.mCommands.begin()->second;
    }
};

static void CheckGuards() {
    for (bool shortList:{true,false}) {
        Native f(Case{11});
        f.spec.mPlatoons={{{"plane",1},{"plane",1}},{{"bot",1}}};
        f.unit.GetAttributes().mCategory.mSet.Add(34);
        if (!shortList) f.catalog.targets[1]=nullptr;
        bool caught=false;
        try { f.Perform(); } catch (const std::logic_error& e) {
            caught=std::strcmp(e.what(),shortList ? "short skirmish factory order list":
                "missing skirmish factory unit blueprint")==0;
        }
        Check(caught && f.item.mStarts==3 && f.db.mCommands.empty());
    }
}
}
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    skirmfactory::CheckGuards();
    skirmfactory::Log logger;
    gpg::GetLogBuffer()->AddTarget(&logger);
    int result=skirmfactory::Cases<skirmfactory::Native>(argc,argv);
    gpg::GetLogBuffer()->RemoveTarget(&logger);
    return result;
}
