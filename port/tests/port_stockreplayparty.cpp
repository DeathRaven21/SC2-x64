// Offline PC replay with several recorded human armies and an observer.
// CMarshaller and CDecoder carry every order. No transport is constructed.
#include "stock_replay_record_fixture.h"
#include "stock_replay_controls.h"
#include "stock_play_setup.h"
#include "../src/moho/GSMSessionDetail.h"
#include <array>
#include <cstring>
#include <filesystem>

namespace {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;
using Title=stockrecord::Title;
constexpr char fileName[]="Party.SC2Replay";
constexpr unsigned count=4,total=140;
constexpr unsigned actors[]={0,2,3};
constexpr const char* names[]={"Player","Arnold","West","East","Observer"};

void VerifyLaunch(const LaunchInfoNew& info) {
    Require(info.mTeamInfo.size()==count && info.mArmies.size()==count &&
            info.mCommandSources.size()==4 && info.mRandomSeed==1234,"recorded party launch");
    for (unsigned i=0;i<3;++i)
        Require(info.mCommandSources[i].mName==names[actors[i]] &&
                info.mCommandSources[i].mIndex==i,"player source order");
    Require(info.mCommandSources[3].mName==names[4] &&
            info.mCommandSources[3].mIndex==3,"observer source");
    bool ai=false;
    auto match=stockreplay::detail::Describe(info,ai);
    Require(ai && match.sides.size()==count && !match.sides[1].personality.empty() &&
            match.sides[0].personality.empty() && match.sides[2].personality.empty() &&
            match.sides[3].personality.empty(),"recorded human and AI assignments");
    bool rejected=false;
    try { match.Validate(ai); } catch (const std::runtime_error&) { rejected=true; }
    Require(rejected,"local launcher should still require AI opponents");
    auto invalid=match;
    invalid.sides[2].army=invalid.sides[0].army;
    rejected=false;
    try { invalid.ValidateSeats(); } catch (const std::runtime_error&) { rejected=true; }
    Require(rejected,"duplicate replay starts");
}

void Prepare(Title& title,LaunchInfoNew& info) {
    auto setup=stockrecord::Queue(title);
    auto& source=*setup->mInfo->AsNew();
    info.mScenarioInfo=source.mScenarioInfo;
    info.mScenarioMods=source.mScenarioMods;
    info.mRandomSeed=source.mRandomSeed;
    info.mUnknown6c="us";
    GSMGameData game;
    setup->mManager->ReadGame(game);
    Require(game.mPlayers.size()==2 && game.mPlayers.count(0) && game.mPlayers.count(1),"menu players");
    auto& owner=game.mPlayers.find(0)->second;
    auto& computer=game.mPlayers.find(1)->second;
    Require(owner.mUnknown40==names[0] && computer.mUnknown40==names[1],"menu player names");
    // Choose distinct map starts for the two new players. The first two
    // retain their PC menu settings, including AI defaults on the human.
    game.mUnknownD1=true;
    std::vector<GSMPlayerData*> humans{&owner};
    struct Group { std::vector<unsigned> players; bool human; };
    std::vector<Group> groups{{{owner.mUnknown10},true},{{computer.mUnknown10},false}};
    for (unsigned n=2;n<=4;++n) {
        auto it=game.mPlayers.emplace(static_cast<unsigned char>(n),owner);
        auto& p=it->second;
        p.mUnknown10=n-1;
        p.mUnknown28=static_cast<unsigned char>(n);
        p.mUnknown14=n==4?-1:int(n);
        p.mUnknown2B=n==4;
        p.mUnknown40=names[n];
        humans.push_back(&p);
        if (n==4) continue;
        p.mUnknown1C=p.mUnknown20=int(n);
        p.mUnknown29=n==2?2:0;
        p.mUnknown24=n==2?1:2;
        p.mUnknown5C=n==2?"ARMY_6":"ARMY_8";
        Require(owner.mUnknown5C!=p.mUnknown5C && computer.mUnknown5C!=p.mUnknown5C,
                "additional player starts");
        groups.push_back({{p.mUnknown10},true});
    }
    SessionLaunch metadata;
    std::vector<GSMPlayerData> remote;
    Require(gsm::launch::BuildSources(title.L,game,owner,groups,humans,metadata,info,remote,
             gsm::launch::Variant::SC) && remote.size()==3 && !metadata.mClients &&
             info.mUnknown68==0 && !title.prefs.HasFile(),"PC command source metadata");
    VerifyLaunch(info);
}

void VerifyArmies(Sim& sim) {
    Require(sim.mArmies.size()==count,"army count");
    for (unsigned i=0;i<count;++i) {
        auto& army=*sim.mArmies[i];
        Require(army.mConstant.mPlayerName==names[i],"army name");
        for (unsigned source=0;source<4;++source)
            Require(army.mVariable.mSetC0.Contains(source)==(source<3 && actors[source]==i),
                    "recorded command ownership");
        Require(army.IsHuman()==(i!=1) && (i!=1 || army.GetBrain()->mSkirmish),"recorded AI ownership");
    }
    Require(!lua_gettop(sim.mLua),"simulation script stack");
}

void Snapshot(Sim& sim) {
    std::printf("frame %d %u",sim.mTick,sim.mCommandSequence);
    for (unsigned i=0;i<count;++i) {
        auto& unit=stockskirmish::Actor(sim,i<<20);
        auto p=unit.GetPosition();
        std::printf(" %a %a %a",double(p.x),double(p.y),double(p.z));
    }
    std::puts("");
}

// Capture the exact command packets produced for independent players
// without a connection or a platform provider.
struct Feed final : CClientManagerImpl {
    Feed():CClientManagerImpl(1,0,false) {}
    void Broadcast(const CMessage& message) override {
        CMessage copy(message.Type(),message.PayloadSize());
        if (auto bytes=message.PayloadSize()) std::memcpy(copy.Payload(),message.Payload(),bytes);
        Require(Dispatch(copy),"local replay packet dispatch");
    }
};

int Record(const char* data) {
    LaunchInfoNew info;
    {
        stockfiles::Mount mount(data);
        Title title;
        Prepare(title,info);
    }
    auto play=[&](RRuleGameRulesImpl& rules,CDiskWatchHost& watch) {
        constexpr char map[]="/maps/sc2_mp_001/sc2_mp_001.scmap";
        info.mMap=STIMap::LoadTerrain(map);
        Require(bool(info.mMap),"MP001 terrain");
        SimInit init;
        init.mapName=map;
        SimSessionOptions options;
        options.watch=&watch;
        SimBoot boot;
        boot.Launch(info,rules,init,options);
        auto& sim=boot.State();
        VerifyArmies(sim);
        {
            Feed feed;
            SimulationCommandSink sink(sim);
            CDecoder decoder(sink,{},sim.mRules,sim.mLua);
            feed.Register(0,31,decoder);
            CMarshaller commands(feed);
            SimFramePublisher publish(sim);
            LocalReplayRecording recorder;
            Require(recorder.Capture(info,map) && recorder.Start(fileName,decoder),"record party");
            // DispatchBeat emits the local source before beat one, even
            // when the first order comes later in the recording.
            commands.SetCommandSource(0);
            std::array<gpg::Vector3,3> goals{};
            for (unsigned tick=0;tick<total;++tick) {
                for (unsigned i=0;i<3;++i) if (tick==10+10*i) {
                    auto id=actors[i]<<20;
                    auto& unit=stockskirmish::Actor(sim,id);
                    auto& goal=goals[i];
                    goal=unit.GetPosition();
                    goal.x+=6;
                    BVIntSet selected;
                    selected.Add(id);
                    SUnitCommand order(UNITCOMMAND_Move);
                    order.mId=int(i<<24);
                    order.mTarget={STITARGET_Position,{0xf0000000u},goal};
                    if (i) commands.SetCommandSource(i);
                    commands.IssueCommand(selected,order,true,false);
                }
                commands.Advance(1);
                auto frame=publish.Publish(false);
                Require(frame.mTick==int(tick+1) && !sim.mStopped,"party advance");
                Snapshot(sim);
            }
            for (unsigned i=0;i<3;++i) {
                auto p=stockskirmish::Actor(sim,actors[i]<<20).GetPosition();
                Require(std::hypot(p.x-goals[i].x,p.z-goals[i].z)<.5f,"source move");
            }
            Require(recorder.Beats()==total && recorder.Finish(),"party finish");
        }
        boot.DestroySession();
        return 0;
    };
    return stockskirmish::Run(false,{},data,nullptr,nullptr,false,nullptr,{},play);
}

int View(const char* data) {
    std::unique_ptr<LocalReplay> stream;
    {
        stockfiles::Mount mount(data);
        Title title;
        auto& front=title.frontend;
        Require(front.Initialize(),"party title");
        title.controls.Click(*front.main.menu,"rb_extras");
        title.controls.Click(*front.main.menu,"rb_replays");
        title.Select("Party");
        stream=title.files.TakeReplay();
        Require(stream && !title.files.TakeReplay() && !title.launches.Pending(),"party browser");
        front.Shutdown();
        if (title.ui.stack.Find("tutorial_dialog")) title.ui.stack.Remove("tutorial_dialog");
        Require(title.display.scenes.empty() && !title.prefs.HasFile(),"party title cleanup");
    }
    Require(stream->beats==total && stream->commands==3 && stream->header.mInfo &&
            stream->header.mInfo->mUnknown68==-1,"party replay header");
    VerifyLaunch(*stream->header.mInfo);
    auto watch=[&](Sim& sim,freshproduction::LocalClient& client,stockreplay::Playback& playback) {
        VerifyArmies(sim);
        stockplay::Launch setup;
        setup.Recover(playback.Match());
        Require(setup.match.sides.size()==count,"party catalog");
        stockworld::Session world(sim,client);
        stockreplay::Controller controls(world,playback);
        world.Prepare("factory={}",[&](const SimFrame& frame) {
            controls.Observe(frame);
            Snapshot(sim);
        });
        Require(world.receiver.FocusArmy()==~0u && world.db.mSource==255 && !client.clients.Connector().lock(),
                "local observer");
        for (unsigned i=0;i<count;++i) {
            auto* player=world.receiver.Player().Army(i);
            Require(player && player->mConstant.mPlayerName==names[i],"observer nickname");
            Require(controls.Focus(i),"party focus");
            controls.Update(.1);
            Require(world.receiver.FocusArmy()==i && world.db.mSource==255,"observer command authority");
        }
        Require(controls.Focus(-1),"party observer restore");
        while (!controls.Finished()) controls.Update(.25);
        Require(sim.mTick==int(total) && world.receiver.FocusArmy()==~0u && world.db.mSource==255 &&
                !lua_gettop(world.L) && !lua_gettop(sim.mLua),"party observer finish");
    };
    return stockreplay::Run(*stream,watch,data);
}
} // namespace

int main(int argc,char** argv) {
    if (argc!=3) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        Require(std::filesystem::is_directory("profile") && std::filesystem::is_regular_file("Taken.SC2Replay"),
                "run check_stockreplayparty.py");
        UserUnit::RegisterReflection();
        std::string mode=argv[2];
        if (mode!="record" && mode!="play") return 2;
        int rc=mode=="record"?Record(argv[1]):View(argv[1]);
        if (!rc) std::printf("released party %s\n",mode.c_str());
        return rc;
    } catch (std::exception& e) {
        std::fprintf(stderr,"stockreplayparty: %s\n",e.what());
        return 1;
    }
}
