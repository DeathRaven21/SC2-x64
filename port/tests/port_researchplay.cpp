#include "freshgame_native.h"
#include "researchplay_fixture.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/CommandDecoder.h"
#include "../src/moho/ResearchQueue.h"
#include "../src/moho/SimEconomy.h"
#include "../src/moho/UserOrder.h"
#include "../src/moho/UserOrderLua.h"
#include "../src/moho/UserResearch.h"

namespace freshgame {
static void Play(Sim& s,const ResearchPlan& p) {
    auto& army=*s.mArmies.at(p.focusArmy);
    auto* def=army.FindResearch(0);
    Require(def && def->mName=="alpha" && !def->mLevel && !def->mFlags);
    auto* queue=army.mResearchQueue;
    Require(queue && queue->Commands().empty());
    SimulationCommandSink sink{s};
    CClientManagerImpl clients{1,1,false};
    CMarshaller send{clients};
    CDecoder decoder{sink,{},s.mRules,s.mLua};
    clients.AddLocal("local",0,42,0);
    clients.Register(0,31,decoder);
    send.SetCommandSource(0);

    ScriptState ui;
    CSimDriver driver{send};
    UserCommandDB db(0);
    UserArmyContext player(0);
    UserArmy user[2];
    player.clients=&clients;
    player.armies={user,user+1};
    auto& shown=user[p.focusArmy];
    shown.mResearch[0]={};
    SimConsoleContext view;
    view.army=p.focusArmy;
    view.session=&driver;
    view.lua=ui.Get();
    UserOrderContext orders(driver,db,view);
    orders.player=&player;
    LuaInitGroups groups;
    UserOrderLuaBindings forms(groups,orders);
    groups.user.Apply(ui.Get());

    for (U i=1;i<=28;++i) {
        if (i==1 || i==p.BoostBeat()) {
            driver.mBeat=i;
            driver.mPendingSince=1;
            Require(!ui.Run(i==1?p.Orders():p.Boost(),"@research"));
            Show(shown.mResearchSpent);Show(shown.mResearchQueue.Commands().size());
            Require(shown.mResearchQueue.Last());
            Show(shown.mResearchQueue.Last()->mConstant.mId.value);
            Require(queue->Commands().empty()==(i!=2));
        }
        send.Advance(1);
        clients.DispatchBeat(i);
        Show(s.mTick);
        Show(def->mLevel);Show(def->mFlags);
        Show(queue->Commands().size());
        for (auto& entry:queue->Commands()) {
            auto* c=entry.Get();
            Require(c && c->mArmy==&army);
            Show(c->Id().value);Show(c->mConstant.mWord4);Show(c->mConstant.mWord8);
        }
        const auto& cash=army.GetEconomy()->mTotals.mValues[0];
        Show(Bits(cash.mEnergy));Show(Bits(cash.mMass));Show(Bits(cash.mResearch));
        gpg::MD5Digest digest;
        s.mSync.Final(digest.data());
        for (auto word:digest) Show(word);
        ++s.mBeat;
        shown.mResearchQueue.Advance(i);
        player.research.Advance(i);
    }
    Require(queue->Commands().empty() && def->mLevel==p.Expected()+1 && (def->mFlags&2));
    Require(army.GetEconomy()->mTotals.mValues[0].mResearch==p.ResearchLeft());
}

static void Test(const ResearchPlan& p) {
    ScriptState source;
    LaunchInfoNew launch;
    Prepare(launch,source,p);
    launch.mCommandSources.push_back({0,"host",0});
    RRuleGameRulesImpl rules(source.Get());
    mapbdf::Reader input;
    CDiskWatchHost watch;
    {
        SimSessionOptions options;
        options.noProps=true;
        options.watch=&watch;
        SimBoot boot;
        SimInit init{mapcosts::source,nullptr,&input,nullptr,false,Load,
                     [](STIMap&,lua_State*){ return true; }};
        boot.Launch(launch,rules,init,options);
        auto& s=boot.State();
        Run(s.mLua,Check());
        Play(s,p);
        Run(s.mLua,"assert(finalized==1 and kept)");
        boot.DestroySession();
        Trace(s.mLua);
    }
    Require(watch.Empty() && !ScrDiskWatcherTask::InstanceCount() && !CAiBrain::InstanceCount());
    std::putchar('\n');
}
} // namespace freshgame

int main(int argc,char** argv) {
    using namespace freshgame;
    Register();
    RULES_RegisterReflection();
    UserUnit::RegisterReflection();
    gpg::SER_RunHelpers();
    DISK_SetFileSystem(std::make_unique<Files>());
    unsigned n=argc>1 ? unsigned(std::atoi(argv[1])):64;
    for (unsigned i=0;i<n;++i) Test(ResearchPlan(i));
    DISK_SetFileSystem({});
}
