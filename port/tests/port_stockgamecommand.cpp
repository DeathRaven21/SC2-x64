#include "stock_frontend_native.h"
#include "stock_replay_session.h"
#include "stock_play_startup.h"
#include "stock_play_setup.h"
#include "GameStartup.h"
#include "WldSessionLua.h"
#include <cstring>

namespace {
using namespace Moho;
using stockskirmish::Require;
struct Mount {
    explicit Mount(const char* assets) {
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        auto* fs=DISK_GetFileSystem();
        for (auto* file:{"lua.old","loc_US.scd","ui.scd","fonts.scd"})
            fs->AddSearchPath(file,"/",false);
        for (auto* file:{"maps.scd","z_diff1.scd"}) {
            auto path=std::string(assets)+"/"+file;
            fs->AddSearchPath(path.c_str(),"/",false);
        }
    }
    ~Mount() { DISK_SetFileSystem({}); }
};
struct Test : stockfrontend::Context {
    WldSessionLua world{phase,launches};
    std::string error;
    GameCommand start;
    Test() {
        world.Register(L);
        const char* args[]{"app","/faction","1"};
        command=CommandLine(3,args);
        command.Register(L);
        EnsureUserProfile(L,"Default");
        Require(!prefs.HasFile() && GetUserProfileName(L)=="Default","private launch profile");
        start.user=L;
        start.message=[this](auto* title,auto* text) {
            Require(!std::strcmp(title,"StartScenario Error"),"launch error title");
            error=text;
        };
    }
    void Skirmish(const std::vector<const char*>& args,int count,bool teams) {
        command=CommandLine(int(args.size()),args.data());
        GameStartup startup;
        startup.game=start;
        bool splash=false;
        startup.splash=[&]{ splash=true; };
        startup.Run(command);
        auto session=launches.Take();
        Require(!splash && session && !session->mManager && !session->mFlag24 &&
                session->mInfo && session->mInfo->AsNew(),"scripted PC skirmish");
        auto& info=*session->mInfo->AsNew();
        bool ai=false;
        auto match=stockreplay::detail::Describe(info,ai);
        Require(ai && match.id=="SC2_MP_001" && match.seed==73531 && int(match.sides.size())==count,
                "PC map, seed and player limit");
        for (int i=0;i<count;++i) {
            auto& seat=match.sides[i];
            auto team=LuaDecode(info.mTeamInfo[i],L);
            int wireTeam=teams?(i%2 ? 2 : 3):1;
            Require(stockreplay::detail::Number(team,"Team")==wireTeam &&
                    seat.team==wireTeam-1 && seat.army=="ARMY_"+std::to_string(i+1) &&
                    seat.faction==(teams?3:1) && seat.personality==(i?"Normal":""),
                    "PC skirmish army setup");
        }
        if (teams) Require(match.Option("FogOfWar")=="none","PC fog switch");
        Require(!lua_gettop(L) && !prefs.HasFile(),"clean PC launch state");
        std::printf("PC skirmish %d seats %s seed %u\n",count,teams?"teams":"FFA",match.seed);
    }
    void Run(const std::string& name,bool perf,unsigned armies) {
        auto path=GameCommand::MapPath(name.c_str());
        if (!start.StartScenario(path.c_str(),perf)) throw std::runtime_error(error);
        auto session=launches.Take();
        Require(session && phase.phase==1 && session->mInfo && session->mInfo->AsNew(),"local launch");
        auto& info=*session->mInfo->AsNew();
        std::printf("%s performance=%d armies=%zu teams=%zu player=%u\n",session->mName.c_str(),
                    int(perf),info.mArmies.size(),info.mTeamInfo.size(),session->mLocalIndex);
        Require(info.mArmies.size()==armies && info.mTeamInfo.size()==armies,"launch armies");
        Require(!session->mReplay && !session->mFlag24 && !session->mLocalIndex,"local player");
        Require(!_stricmp(session->mName.c_str(),("/maps/"+name+"/"+name+".scmap").c_str()),"launch map");
        if (perf) Require(info.mRandomSeed==2071971,"performance seed");
        Require(!lua_gettop(L) && !prefs.HasFile(),"clean user VM");
    }
};
// Drive the player's dispatcher with a fresh title VM for each request.
// The large window test separately steps the simulation and reloads saves.
struct Direct : stockfrontend::Context {
    stockplay::PCStartup startup{*this};
    DialogHost prompts;
    UIDialog dialog{prompts};
    stockplay::MenuLoad load{ui,L,launches,dialog};

    std::unique_ptr<SessionLaunch> Start(const std::vector<const char*>& args) {
        bool direct=startup.Begin(int(args.size()),args.data(),load);
        auto session=launches.Take();
        Require(direct && session && !session->mManager && !session->mFlag24 && session->mInfo &&
                session->mInfo->AsNew() && !session->mLocalIndex && !prefs.HasFile() &&
                !lua_gettop(L) && GetUserProfileName(L)=="Default","PC startup request");
        return session;
    }
    void Map(const SkirmishSetup& catalog,const SkirmishSetup::Map& map) {
        auto session=Start({"app","/map",map.id.c_str(),"/seed","73531","/faction","1"});
        auto& info=*session->mInfo->AsNew();
        bool ai=false;
        stockplay::Launch view;
        view.Recover(stockreplay::detail::Describe(info,ai),catalog);
        Require(ai && view.match.id==map.id && view.match.seed==73531 &&
                view.match.sides.size()==map.starts.size(),"PC map roster");
        for (unsigned i=0;i<map.starts.size();++i) {
            auto& seat=view.match.sides[i];
            Require(seat.team==0 && seat.personality==(i?"Normal":"") &&
                    seat.army==map.starts[i].army,"PC map seat");
        }
    }
    void Operation(const std::string& id) {
        auto session=Start({"app","/scenario",id.c_str(),"/nonis","/nofmv","/diff","3"});
        auto& info=*session->mInfo->AsNew();
        auto scenario=LuaDecode(info.mScenarioInfo,L);
        auto options=LuaRawField(scenario,"Options");
        Require(stocksave::detail::ScriptOperation(scenario)==id &&
                stockreplay::detail::Number(options,"Difficulty")==3 &&
                !info.mArmies.empty() && info.mArmies.size()==info.mTeamInfo.size(),"PC operation");
        for (auto* name:{"NoNIS","NoFMV"}) {
            auto flag=LuaRawField(options,name);
            Require(flag.Push() && lua_isboolean(L,-1) && lua_toboolean(L,-1),"PC operation switches");
            lua_pop(L,1);
        }
    }
    void LocalMatch() {
        // With one /aidiff value the PC script assigns strAIDifficulty
        // but publishes strAIType, which is still Normal.
        auto session=Start({"app","/window","/nofmv","/map","SC2_MP_001","/faction","1",
                            "/playerlimit","2","/aidiff","Easy"});
        bool ai=false;
        auto match=stockreplay::detail::Describe(*session->mInfo->AsNew(),ai);
        Require(ai && match.sides.size()==2 && match.sides[0].faction==1 &&
                match.sides[0].personality.empty() && match.sides[1].personality=="Normal",
                "PC one-argument AI selector");
    }
    void Reject(const std::vector<const char*>& args) {
        Require(!startup.Begin(int(args.size()),args.data(),load) && !launches.Pending() &&
                !load.replay && load.file.empty() && !startup.saved && !startup.message.empty() &&
                !lua_gettop(L),"failed PC request returns to title");
    }
};
void Catalog() {
    SkirmishSetup catalog;
    catalog.Load();
    Require(catalog.Maps().size()==26,"shipped PC map list");
    for (auto& map:catalog.Maps()) Direct().Map(catalog,map);
    for (char side:std::string("UIC")) for (int i=1;i<=6;++i)
        Direct().Operation(std::string("SC2_CA_")+side+"0"+std::to_string(i));
    Direct().Operation("SC2_CA_TUT_01");
    Direct().Operation("SC2_CA_TUT_02");
    Direct().LocalMatch();
    Direct().Reject({"app","/scenario","missing"});
    Direct().Reject({"app","/loadskirmish","_missing_slot"});
    Direct().Reject({"app","/loadcampaign","_missing_operation.sav"});
    Direct().Reject({"app","/replay","_missing_replay.SC2Replay"});
    std::puts("PC startup 26 skirmishes, 20 operations and four missing requests");
}
} // namespace

int main(int argc,char** argv) {
    try {
        Mount mount(argc>1?argv[1]:".");
        Catalog();
        Test t;
        // MapUtils.GetExtraArmies checks teams.ExtraArmies. This map stores
        // the optional army under customprops, leaving the eight FFA slots.
        t.Run("SC2_MP_001",false,8);
        t.Run("SC2_MP_001",true,8);
        t.Run("SC2_CA_U01",false,4);
        t.Skirmish({"app","/map","SC2_MP_001","/seed","73531","/factionall","1"},8,false);
        t.Skirmish({"app","/scenario","SC2_MP_001","/useteams","/seed","73531","/factionall","3",
                    "/playerlimit","3","/nofog","/aidiff","Normal","Land","1","1","1","Fog","ACU"},3,true);
        Require(!t.start.StartScenario("/maps/missing/missing_scenario.lua",false),"missing scenario");
        Require(!t.launches.Pending() && t.error.find("Unable to launch /maps/missing/")==0,
                "failed launch stays out of queue");
        std::puts("stockgamecommand passed");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr,"stockgamecommand: %s\n",error.what());
        return 1;
    }
}
