// Private playbacks use a local campaign recording from the original automated player.
#include "stock_campaign_viewport.h"
#include "stock_strike.h"
#include "stock_replay_session.h"
#include "../src/moho/SimDriverInput.h"
#include "stock_campaign_observer.h"
#include "../src/moho/LuaTransfer.h"

namespace {
using namespace Moho;
using stockskirmish::Require;

int Compare(const char* game,const char* operation,const char* recording) {
    LocalReplay stream;
    Require(stream.Open(recording) && stream.header.mInfo && stream.beats>1,"campaign recording");
    auto& info=*stream.header.mInfo;
    auto select=[&]() {
        for (const auto* name:{"projectiles.scd","effects.scd"}) {
            auto path=std::string(game)+"/"+name;
            DISK_GetFileSystem()->AddSearchPath(path.c_str(),"/",false);
        }
        return info.mScenarioMods;
    };
    auto play=[&](RRuleGameRulesImpl& rules,CDiskWatchHost& files) {
        const auto map=std::string("/maps/")+operation+"/"+operation+".scmap";
        stockskirmish::Errors errors;
        stockcampaign::CheckCampaignRules(operation,info,rules,rules.State());
        info.mMap=STIMap::LoadTerrain(map.c_str());
        Require(bool(info.mMap),"missing campaign map");
        info.mUnknown6c=Moho::StockGameData::Language();
        SimInit init;
        init.mapName=map.c_str();
        SimSessionOptions options;
        options.watch=&files;
        // The simulation consumes a one-shot movie completion notification.
        // Deliver real PlayMovies publications through the frontend movie panel,
        // as in the campaign player. Replays contain no FMV completion command.
        stockfrontend::Context ui;
        MoviePlaybackHost movieHost{ui.ui};
        MoviePlayback movies(movieHost);
        movies.Initialize();
        Require(movies.Initialized(),"no campaign movie panel");
        SimBoot boot;
        boot.Launch(info,rules,init,options);
        auto& sim=boot.State();
        SetMovieFinishedSignal(sim.mLua,movies.Signal());
        Require(!sim.mTick && !errors.count,"campaign initialization");
        {
            freshproduction::LocalClient client(sim,stream.MakeClients());
            client.launch=&info;
            client.initialFrame=false;
            client.openingFramePending=stream.initialSync;
            client.replayBeats=stream.beats;
            // Only the known weapon cleanup callback on U03 can be classified
            // separately. Every other simulation error fails this playback.
            std::unique_ptr<stockstrike::Operation::KrakenCallbacks> kraken;
            if (std::string(operation)=="SC2_CA_U03")
                kraken=std::make_unique<stockstrike::Operation::KrakenCallbacks>();
            int frames=0;
            client.onFrame=[&](const SimFrame& f) {
                Require(f.mTick==++frames,"missing replay frame");
                if (!f.mSync.empty()) {
                    auto publication=LuaDecode(f.mSync,ui.L);
                    Require(publication.Push() && lua_istable(ui.L,-1),"invalid sim publication");
                    lua_getfield(ui.L,-1,"PlayMovies");
                    if (lua_isstring(ui.L,-1)) {
                        const char* path=lua_tostring(ui.L,-1);
                        std::printf("Chapter playback %d %s\n",f.mTick,path);
                        movies.Play(path,true);
                    }
                    lua_pop(ui.L,2);
                }
                movies.Update();
            };
            stockcampaign::ObserveRoute(sim.mLua);
            InputSnapshot standpoint;
            standpoint.mFocusArmy=0;
            while (!client.AtReplayEnd()) {
                client.Advance(&standpoint);
                if (kraken) kraken->Check(sim);
                Require(!errors.count && !errors.fatal && client.beat<=stream.beats && !lua_gettop(sim.mLua),
                        "callback, stack or beat error");
                Require(!sim.mStopped || client.AtReplayEnd(),"early stop");
            }
            Require(client.beat==stream.beats,"short playback");
            std::printf("Score playback %s tick %d beats %u commands %u\n",operation,sim.mTick,stream.beats,stream.commands);
        }
        boot.DestroySession();
        return 0;
    };
    return stockskirmish::Run(true,{},game,nullptr,nullptr,false,nullptr,{},play,{},{},select);
}
}
int main(int argc,char** argv) {
    if (argc!=4) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        return Compare(argv[1],argv[2],argv[3]);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"score test failed %s\n",e.what());
        return 1;
    }
}
