#pragma once
#include <type_traits>
#include "freshspawn_native.h"

namespace freshproduction {
template<class F,class Follow=std::nullptr_t> void Play(Sim& s,const Plan& d,F submit,Follow follow=nullptr) {
    auto& army=*s.mArmies.at(0);
    auto* factory=dynamic_cast<RUnitBlueprint*>(s.mRules->AtOrdinal(0));
    auto* product=dynamic_cast<RUnitBlueprint*>(s.mRules->AtOrdinal(1));
    Verify(factory && product && factory->mEconomy.mBuildable.mSet.Contains(1));
    Verify(s.mWaterChecks==bool(d.map.hasWater));
    Verify(s.mMap->TerrainSample(int(d.x),int(d.z))==d.GroundHeight());
    Verify(s.mMap->HasWater()==bool(d.map.hasWater));
    if (d.map.hasWater) Verify(s.mMap->WaterElevation()==d.map.elevation);
    Verify(s.mMap->TypeCount()==256 && s.mMap->TerrainType(int(d.x),int(d.z))==1);
    auto* builder=s.mSpawn->CreateUnit({army,*factory,VTransform{{1,0,0,0},{d.x,d.spawnHeight,d.z}},int(d.layer)});
    Verify(builder && builder->mBuilder && builder->mBuilder->IsEnabled());
    auto* rally=builder->mBuilder->At(0);
    Verify(rally);
    Show(builder->GetId().value);
    Show(unsigned(rally->mConstant.mId));
    SimulationCommandSink sink{s};
    CClientManagerImpl clients{1,1,false};
    CMarshaller send{clients};
    CDecoder decoder{sink,{},s.mRules,s.mLua};
    clients.AddLocal("local",0,42,0);
    clients.Register(0,31,decoder);
    send.SetCommandSource(0);
    auto* queue=submit(send,s,builder,factory,product,d);
    Verify(queue);
    bool reached=false,queued=false;
    [[maybe_unused]] bool clicked=false;
    for (U i=1;i<=(d.supplied ? 4096u:std::is_same_v<Follow,std::nullptr_t>?160u:360u);++i) {
        send.Advance(1);
        clients.DispatchBeat(i);
        Show(s.mTick);
        Show(army.mUnitSets[1].mMembers.size());
        Show(queue->Front()!=nullptr);
        auto& cash=army.GetEconomy()->mTotals.mValues[0];
        Show(Bits(cash.mEnergy));Show(Bits(cash.mMass));
        Verify(army.mUnitSets[1].mMembers.size()==1);
        auto* u=army.mUnitSets[1].mMembers[0]->AsUnit();
        auto& pose=u->GetTransform();
        Show(u->GetId().value);Show(u->IsBeingBuilt());Show(Bits(u->mVariable.mUnknown64));
        bool active=u->mCommandQueue->Front()!=nullptr;
        queued|=active;
        Show(active);
        for (float f:{pose.position.x,pose.position.y,pose.position.z,pose.rotation.w,
                      pose.rotation.x,pose.rotation.y,pose.rotation.z}) Show(Bits(f));
        gpg::MD5Digest digest;
        s.mSync.Final(digest.data());
        for (auto word:digest) Show(word);
        ++s.mBeat;
        if (!queue->Front() && !u->IsBeingBuilt() && !u->mCommandQueue->Front()) {
            if constexpr (!std::is_same_v<Follow,std::nullptr_t>) {
                if (!clicked) {
                    d.CheckArrival(queued,pose.position.x,pose.position.z,cash.mEnergy,cash.mMass);
                    follow(send,s,*u,*product,d,i+1);
                    clicked=true;
                    queued=false;
                    continue;
                }
                follow.Check(queued,pose.position.x,pose.position.z);
            } else d.CheckArrival(queued,pose.position.x,pose.position.z,cash.mEnergy,cash.mMass);
            reached=true;
            break;
        }
    }
    Verify(reached && !queue->Front());
    Verify(army.mUnitSets[1].mMembers.size()==1);
}
template<class F,class Follow=std::nullptr_t> void Test(const Plan& d,F submit,Follow follow=nullptr) {
    bindtest::EntitiesSession catalog(d.records.c_str());
    if (d.supplied) ReadCatalog(catalog);
    catalog.Publish();
    ScriptState source;
    HeightMap heights(d.map.w,d.map.h);
    LaunchInfoNew launch;
    Prepare(launch,source,d,&heights);
    launch.mCommandSources.push_back({0,"host",0});
    LuaInitGroups groups;
    UnitEconomyBindings methods(groups);
    mapbdf::Reader input;
    CDiskWatchHost watch;
    {
        SimBoot boot;
        SimInit init{mapcosts::source,&groups,&input,nullptr,false,Script,{}};
        SimSessionOptions options;
        options.noProps=true;
        options.watch=&watch;
        boot.Launch(launch,*catalog.rules,init,options);
        auto& s=boot.State();
        Run(s.mLua,Check());
        Play(s,d,submit,follow);
        auto* produced=s.mArmies.at(0)->mUnitSets[1].mMembers[0]->AsUnit();
        Verify(produced && produced->mNavigationAgent);
        // Exercise both a unit still active at shutdown and one already
        // retired by gameplay that awaits the next deferred deletion pass.
        if (d.order&1) {
            MarkDestroyed(*produced);
            Verify(s.mSpawn->Retire(*produced));
        }
        boot.DestroySession();
        const auto& retired=s.mEntities->mDeferred;
        Verify(std::any_of(retired.begin(),retired.end(),
                           [&](const auto& entry) { return entry.get()==produced; }));
        Verify(!produced->mNavigationAgent);
        Trace(s.mLua);
        std::putchar('\n');
    }
    Verify(watch.Empty() && !ScrDiskWatcherTask::InstanceCount());
}
} // namespace freshproduction
