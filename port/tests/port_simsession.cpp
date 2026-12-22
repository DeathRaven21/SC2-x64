#include "armycreate_native.h"
#include "simsession_fixture.h"
#include "simsession_assets.h"
#include "gpg/Archive.h"
#include "../src/moho/SimBoot.h"
#include "../src/moho/SimResources.h"
#include "../src/moho/SimulationControl.h"
#include "../src/moho/ScrDiskWatcher.h"
#include "../src/moho/SimSpawn.h"
#include "../src/moho/LuaTransfer.h"
#include "../src/moho/DecalBuffer.h"
#include "../src/moho/Entity.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/EntitySet.h"

namespace simsession {
void CreateProp(Sim& s,const SimInitialProp& item) {
    Require(s.mSpawn && ready);
    Show(99);Name(item.name.c_str());
    Show(Bits(item.transform.position.y));Show(Bits(item.scale));Show(item.flag);
}

template<class F> void ExpectRejected(F call) {
    try { call(); }
    catch (const std::logic_error&) { return; }
    Require(false);
}

// The transport destructor walks its stored cargo set. A passenger queued
// before its carrier must have vanished from every registered set first.
struct RetiredProbe final : Entity {
    EntitySet& stored;
    explicit RetiredProbe(EntitySet& set) : stored(set) { mUnknown1A2=true; }
    ~RetiredProbe() override { simsession::Require(stored.mMembers.empty()); }
};

struct ShutdownProbe final : CSimConVarInstanceBase {
    Sim& sim;
    explicit ShutdownProbe(Sim& owner) : CSimConVarInstanceBase("ShutdownProbe"),sim(owner) {}
    void Apply(const ConsoleArgs&) override { std::abort(); }
    void* Value() override { std::abort(); }
    gpg::RRef Ref() override { std::abort(); }
    ~ShutdownProbe() override {
        Require(!sim.mSpawn && !sim.mCommandManager && !sim.mResearchCommands);
        Require(sim.mArmies.empty() && !sim.mEntities && !sim.mRandom);
        Require(!sim.mConstruction && !sim.mGraphs && !sim.mSkirmish);
        Require(sim.mEffects && sim.mControl->decals && sim.mResources && sim.mLua);
    }
};

void Test(const Start& d) {
    World w(d);
    auto* L=w.vm.Get();
    SessionRules rules(w.rules);
    Assets assets;
    Require(!w.vm.Run(d.Code(),"@session"));
    LaunchInfoNew launch;
    launch.mScenarioInfo=LuaEncode(w.Global("ScenarioInfo"));
    for (U i=0;i<d.count;++i) {
        launch.mArmies.push_back(Launch(d.mask+i));
        launch.mTeamInfo.push_back(LuaEncode(w.Global(("setup"+std::to_string(i)).c_str())));
    }
    launch.mRandomSeed=d.seed;
    launch.mUnknown88=d.Cheats();launch.mUnknown8c=d.RequestSource();
    launch.mUnknown90=d.Rounds();launch.mUnknown94=d.RequestTarget();launch.mUnknown98=d.Bets();
    CDiskWatchHost watch;
    EntitySet stored;
    {
        SimBoot boot;
        Sim& s=boot.State();
        s.mRules=&rules;s.mMap=&w.map;s.mLua=L;s.mFocusArmy=d.focusArmy;
        SimSessionOptions options;
        options.watch=&watch;
        std::vector<SimInitialProp> props;
        for (U i=0;i<d.PropCount();++i) {
            auto& prop=props.emplace_back();
            prop.name=i ? "terrain/rocks/detail-large":"tree";
            prop.transform={{1,0,0,0},{3,float(i)*.25f,2}};
            prop.scale=1+i*.5f;prop.flag=bool(i&1);
        }
        options.noProps=d.SkipProps();options.props=&props;options.createProp=CreateProp;
        options.resources=&assets;
        options.wait=Wait;
        boot.SetupSession(launch,options);
        ExpectRejected([&] { boot.FinishRestore(); });
        ExpectRejected([&] { boot.PrepareRestore(launch,false); });
        auto& control=SIM_Control(s);
        Require(s.mGraphs && s.mConstruction && s.mSpawn && s.mEntities && s.mCommandManager &&
                s.mResearchCommands && control.decals && s.mRandom && s.mResources);
        Require(s.mResources->Deposits().empty() && !s.mSpawn->ActiveCount());
        Show(s.mConsole.mCheatsEnabled);Show(s.mRequestSource);Show(control.rounds);
        Show(s.mRequestTarget);Show(control.betsEnabled);
        Show(ScrDiskWatcherTask::InstanceCount());Show(s.mRandom->mTwister.mState[0]);
        auto& pc=*s.mPhysConstants;
        for (float f:{pc.mGravity.x,pc.mGravity.y,pc.mGravity.z,pc.mWaterDensity,pc.mAirDensity})
            Show(Bits(f));
        Show(s.mArmies.size());
        for (auto* army:s.mArmies) {
            auto& c=army->mConstant;
            Name(c.mArmyName.c_str());Name(c.mPlayerName.c_str());Show(c.mCivilian);
            auto& v=army->mVariable;
            for (auto& value:v.mEconomy.mValues) for (int j=0;j<3;++j) Show(Bits(value[j]));
        }
        s.mConsole.mValues.emplace_back(std::make_unique<ShutdownProbe>(s));
        s.mBeatComplete=false;
        boot.DestroySession();
        boot.DestroySession();
        stored.MoveToTailOf(&s.mEntities->mEntitySets);
        auto cargo=std::make_unique<RetiredProbe>(stored);
        stored.Insert(cargo.get());
        s.mEntities->mDeferred.push_back(std::move(cargo));
        s.mEntities->mDeferred.push_back(std::make_unique<RetiredProbe>(stored));
        Show(s.mBeatComplete);Show(lua_gettop(L));
        lua_getglobal(L,"result");Name(lua_tostring(L,-1));lua_pop(L,1);
    }
    Require(watch.Empty() && !ScrDiskWatcherTask::InstanceCount() &&
            !CAiBrain::InstanceCount() && !liveAssets);
    if (d.id==0) {
        // Pending army lists are distinct from an empty list in the stream.
        auto* raw=std::tmpfile();
        Require(raw!=nullptr);
        auto file=std::shared_ptr<FILE>(raw,&std::fclose);
        { gpg::BinaryWriteArchive a(file); a.WriteUInt(0); }
        std::rewind(file.get());
        SimBoot pending;
        Sim& state=pending.State();
        state.mRules=&rules;state.mMap=&w.map;state.mLua=L;
        pending.PrepareRestore(LaunchInfoNew{},false);
        gpg::BinaryReadArchive a(file);
        ExpectRejected([&] { pending.FinishRestore(); });
        ExpectRejected([&] { pending.ReadMapAreas(a); });
        pending.ReadArmies(a);
        Require(state.mArmies.empty());
        ExpectRejected([&] { pending.ReadArmies(a); });
    }
    if (d.id<12 && d.count) {
        // Restoring into placeholder slots must not start scripted play,
        // install another watcher or let an incomplete army enter the game.
        {
            SimBoot pending;
            auto& state=pending.State();
            state.mRules=&rules;state.mMap=&w.map;state.mLua=L;
            state.mArmies.resize(d.count);
            SimSessionOptions restore;
            restore.watch=&watch;
            ExpectRejected([&] { pending.FinishRestore(); });
            pending.PrepareRestore(launch,d.id%2!=0,restore);
            Require(state.mArmies.size()==d.count && state.mArmies[0] &&
                    !state.mArmies[0]->GetBrain() && watch.Empty() && !ScrDiskWatcherTask::InstanceCount());
            ExpectRejected([&] { pending.FinishRestore(); });
            ExpectRejected([&] { pending.PrepareRestore(launch,false); });
            pending.DestroySession();
        }
        SimBoot invalid;
        auto& s=invalid.State();
        s.mRules=&rules;s.mMap=&w.map;s.mLua=L;
        SimSessionOptions opts;
        opts.watch=&watch;
        int top=lua_gettop(L);
        launch.mTeamInfo[0]=LuaEncode(w.Global("creates"));
        bool caught=false;
        try { invalid.SetupSession(launch,opts); }
        catch (const std::invalid_argument&) { caught=true; }
        Require(caught && !s.mSpawn && s.mArmies.empty() && top==lua_gettop(L));
    }
    Require(watch.Empty() && !ScrDiskWatcherTask::InstanceCount());
    std::putchar('\n');
}
} // namespace simsession
int main(int argc,char** argv) {
    using namespace simsession;
    Register();
    RegisterAssets();
    unsigned n=argc>1 ? unsigned(std::atoi(argv[1])):128;
    for (unsigned i=0;i<n;++i) Test(Start(i));
}
