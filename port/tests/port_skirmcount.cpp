#include "ai_brain_lua.h"
#include "skirmcount_fixture.h"
#include "../src/moho/AiSkirmishItem.h"
#include "../src/moho/CommandCosts.h"
#include "../src/moho/CommandNavigation.h"
#include "../src/moho/Platoon.h"
#include "../src/moho/SkirmishBlueprint.h"

namespace skirmcount {
using namespace aibrain64;

struct Native final : ICommandSpending,AiSkirmishBase {
    Catalog rules;
    ScriptState vm;
    CAiBrain brain;
    RAiSkirmishItemBlueprint bp{"counter",&rules};
    AiSkirmishItem item;
    CPlatoon platoon;
    void Record(Unit&,const SEconValue&) override { std::abort(); }
    void UnitIdle(Unit&) override { std::abort(); }
    Native() {
        CPlatoon::RegisterReflection();
        CAiBrain::RegisterReflection();
        aibrain64::Run(vm,"p={OnDestroy=function(self) self.destroyed=true end}");
        Check(platoon.Attach(Global(vm.Get(),"p")));
        brain.mCommandSpending=this;
        item.mBrain=&brain;
        item.mBlueprint=&bp;
        platoon.mItem=&item;
        for (U k:{7,1,2,3,4,8,9,10,11,12,13,14,15,0,5,6,7}) {
            auto pos=mSharedInstances.emplace_hint(mSharedInstances.begin(),keys[k],int(k+1));
            Check(pos->second==int(k+1));
        }
        for (const auto& [key,value]:mSharedInstances) Show(key.c_str(),value);
        for (auto it=mSharedInstances.rbegin();it!=mSharedInstances.rend();++it)
            Show(it->first.c_str(),it->second);
        std::puts("");
        mSharedInstances.clear();
    }
    void Switch(bool shared,const char* key) {
        item.mShared=shared;
        bp.mSharedInstanceCount=key;
    }
    void Add() { item.AddInstance(); }
    void Remove() { item.RemoveInstance(); }
    void Assign(bool hasBase) {
        platoon.SetSkirmishBase(hasBase ? this:nullptr);
        Check(platoon.mSkirmishBase==(hasBase ? this:nullptr));
    }
    void Release(bool active) {
        platoon.mFlag12C=active;
        platoon.ReleaseInstance();
    }
    void Destroy(bool active) {
        platoon.mFlag12C=active;
        platoon.OnDestroy();
    }
    void Dump() {
        Show("local",item.mCount);
        for (const auto& [key,value]:mSharedInstances) Show(key.c_str(),value);
    }
};
} // namespace skirmcount

int main(int argc,char** argv) {
    return skirmcount::Run<skirmcount::Native>(argc,argv);
}
