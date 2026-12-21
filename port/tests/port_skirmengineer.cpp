#include "skirm_idle_native.h"
#include "skirmengineer_fixture.h"
#include "../src/moho/AiConstructionUtility.h"
#include "gpg/Log.h"

namespace skirmengineer {
using namespace aibrain64;
struct Log final : gpg::LogTarget {
    void OnMessage(int,const std::string& s,const std::vector<std::string>&,int) override {
        std::puts(s.c_str());
    }
};
struct Native : skirmidle::Native {
    RAiSkirmishEngineerBlueprint spec{"Build",&rules};
    RUnitBlueprint target{"Solar",&rules};
    AiConstructionUtility construction{sim};
    explicit Native(Case c) : skirmidle::Native({c.i}) {
        sim.mConstruction=&construction;
        construction.mTemplates.emplace("Solar",&target);
        target.mEconomy.mMassValue=c.Mass();
        target.mEconomy.mEnergyValue=c.Energy();
        spec.mStartupItem=c.Startup();
        spec.mPlatoonBehavior=ESkirmishPlatoonTaskType(c.Plan());
        spec.mAnnounceItem=c.Announce();
        spec.mUnitToBuild="Solar";
        spec.mSkirmishResourceType=ESkirmishResourceType(c.Storage());
        for (U j=0;j<c.Count();++j) spec.mBuilderIds.emplace_back(c.Id(j));
        item.mActions=nullptr;
        item.mBlueprint=&spec;
        item.mBaseName=c.BaseFound() ? "Home":"Away";
        item.mStarts=3;
        strategy.mStartupCount=4;
        auto& attrs=units[0].mUnitVariable.mAttributes.mValues;
        attrs[21]=c.Cost(0);attrs[22]=c.Cost(1);
        if (!c.HasBp()) units[0].mConstant.mBlueprint=nullptr;
        for (auto r:{ECON_ENERGY,ECON_MASS}) {
            auto& manager=*strategy.mResources;
            if (c.Storage()<8) manager.AddType(spec.mSkirmishResourceType,r,.5f,-1.f);
            manager.Credit(c.Balance(r),spec.mSkirmishResourceType,r);
            manager.Credit(3.75f,ESKIRMISHRES_Slush,r);
        }
    }
    void Defaults() {
        AiSkirmishItem plain;
        Value(plain.CanApply(units[0]));
        plain.Apply(units[0],game.self);
    }
    void Test() { Value(item.CanApply(units[0])); }
    void Perform() { item.Apply(units[0],game.self); }
    void Trace() {
        Dump();
        Value(item.mStarts); Value(strategy.mStartupCount);
        auto& manager=*strategy.mResources;
        Value(U(manager.mReservations.size()));
        for (auto r:{ECON_ENERGY,ECON_MASS}) {
            Value(Bits(manager.Reserved(units[0],r)));
            Value(Bits(manager.Available(spec.mSkirmishResourceType,r)));
            Value(Bits(manager.Available(ESKIRMISHRES_Slush,r)));
        }
    }
};
} // namespace skirmengineer
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    skirmengineer::Log logger;
    gpg::GetLogBuffer()->AddTarget(&logger);
    int result=skirmengineer::Cases<skirmengineer::Native>(argc,argv);
    gpg::GetLogBuffer()->RemoveTarget(&logger);
    return result;
}
