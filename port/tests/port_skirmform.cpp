#include "skirm_idle_native.h"
#include "skirmform_fixture.h"
#include "../src/moho/PlatoonBlueprint.h"
#include "gpg/Log.h"

namespace skirmform {
using namespace aibrain64;
struct Log final : gpg::LogTarget {
    void OnMessage(int,const std::string& s,const std::vector<std::string>&,int) override {
        std::puts(s.c_str());
    }
};
struct Catalog final : aibrain64::Catalog {
    RPlatoonBlueprint platoon{pattern,this};
    bool found=false;
    std::string calls;
    RPlatoonBlueprint* FindPlatoon(const RResId& id) override {
        calls+='['+id.mName+']';
        return found ? &platoon:nullptr;
    }
    EntityCategory ParseCategory(const char* name) override {
        calls+=name;
        EntityCategory cat;
        cat.mSet.Add(32);
        return cat;
    }
};
struct Native final : skirmidle::Native {
    Catalog catalog;
    RAiSkirmishFormBlueprint spec{"Attack",&catalog};
    explicit Native(Case c) : skirmidle::Native({c.i},false) {
        sim.mRules=&catalog;
        catalog.found=c.Found();
        catalog.platoon.mGlobalSquads.push_back({"Test",c.Min(),c.Max(),"Attack","Wedge"});
        base.mPosition={10.f,0.f,5.f};base.mState->mRadius=12.f;
        auto& job=*base.mState->mFormations;
        job.mBrain=&game.self;
        job.mItems={&item};
        item.mBrain=&game.self;item.mCount=0;
        item.mBlueprint=&spec;item.mName="Attack";item.mBaseName="Home";item.mActions=nullptr;
        strategy.mUseAlternateBehaviors=c.Change();
        spec.mInstanceCount=int(c.Limit());
        spec.mPlatoonTemplate=pattern;
        spec.mPlatoonBehavior=ESkirmishPlatoonTaskType(c.Plan());
        spec.mAlternatePlatoonBehavior=ESkirmishPlatoonTaskType(c.Alternate());
        spec.mAnnounceItem=c.Announce();spec.mAnnounceFail=c.Fail();
        bp.mBlueprintOrdinal=32;
        if (c.Pool()) {
            auto* pool=army.MakePlatoon("","");
            pool->mUniqueName="ArmyPool";
            for (U i=0;i<skirmidle::N;++i) {
                auto& u=units[i];
                u.mVariable.mTransform28.position={float(c.Position(i)),9.f,5.f};
                if (c.SameBase(i)) u.mSkirmishBase=&base;
                pool->Assign(u,SQUADCLASS_Unassigned);
            }
        }
    }
    void Default() {
        AiSkirmishItem plain;
        plain.Form(game.self);
    }
    void Sweep() { base.mState->mFormations->OnSweep(); }
    void Snapshot() {
        Dump();Value(item.mStarts);
        for (auto* p:army.mPlatoons) {
            Value(p->mFlag12C);Value(p->mFlag12F);
            std::printf("(%s)",p->mTemplateName.c_str());
        }
        std::printf("{%s}",catalog.calls.c_str());
        catalog.calls.clear();
    }
    void Final() { Value(item.mCount); Value(item.mStarts); }
};
}
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    Moho::AI_LUA_RegisterEnums();
    skirmform::Log logger;
    gpg::GetLogBuffer()->AddTarget(&logger);
    int result=skirmform::Cases<skirmform::Native>(argc,argv);
    gpg::GetLogBuffer()->RemoveTarget(&logger);
    return result;
}
