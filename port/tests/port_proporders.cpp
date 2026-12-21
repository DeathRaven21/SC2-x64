#include "localclient_native.h"
#include "proporders_fixture.h"
#include "../src/moho/Prop.h"
#include "../src/moho/PropCreate.h"

namespace propcreate {
using namespace Moho;
struct Client : LocalClient {
    using LocalClient::LocalClient;
    void Allow(bool enabled) { sim.mConsole.mCheatsEnabled=enabled; }
    void Create(const Item& p) { send.CreateProp(p.name,{p.pose[4],p.pose[5],p.pose[6]}); }
    void Warp(U id,const Item& p) {
        VTransform pose;
        std::memcpy(&pose,p.pose,28);
        send.WarpEntity({id},pose);
    }
    void Destroy(U id) { send.DestroyEntity({id}); }
    void Check(U expected) {
        using armycreate::Show;
        Advance();
        ShowState();
        Show(sim.mConsole.mSender);
        Show(U(sim.mConsole.mRequesters.size()));
        Show(ActivePropInstances());
        U live=0;
        for (U id=first;id<first+3;++id) {
            auto* e=sim.mEntities->Find({id});
            Show(e!=nullptr);
            if (!e) continue;
            Show(e->mUnknown1A2);
            if (!e->mUnknown1A2) ++live;
            auto* p=e->AsProp();
            Verify(p && !p->mArmy);
            Show(p->mConstant.mEntity.value);
            Show(mapcosts::Bits(p->mReclaimMass));
            Show(mapcosts::Bits(p->mReclaimEnergy));
            Show(p->mVariable.mLayer);
            Show(p->mFootprintMarked);
            U pose[7]{};
            std::memcpy(pose,&p->mVariable.mTransform44,28);
            for (auto word:pose) Show(word);
        }
        Verify(live==expected && sim.mSpawn->ActiveCount()==live);
    }
};
static void Test(const Scene& d) {
    bindtest::EntitiesSession catalog(d.records.c_str());
    catalog.Publish();
    ScriptState source;
    HeightMap heights(d.map.w,d.map.h);
    LaunchInfoNew launch;
    freshgame::Prepare(launch,source,d,&heights);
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
        {
            Client client(s);
            Orders(client,d);
        }
        boot.DestroySession();
        s.mEntities->Update();
        Trace(s.mLua);
        std::putchar('\n');
    }
    Verify(watch.Empty() && !ScrDiskWatcherTask::InstanceCount() && !ActivePropInstances());
}
} // namespace propcreate

int main(int argc,char** argv) {
    using namespace propcreate;
    bindtest::Entities host;
    DISK_SetFileSystem(std::make_unique<freshproduction::Files>());
    Register();
    RULES_RegisterReflection();
    UNIT_RegisterBlueprintReflection();
    gpg::SER_RunHelpers();
    int n=argc>1 ? std::atoi(argv[1]):16;
    for (int i=0;i<n;++i) Test(Scene(i));
}
