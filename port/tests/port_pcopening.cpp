#include "../src/moho/LocalReplay.h"
#include "stock_replay_session.h"
#include "stock_production_check.h"
#include "stock_cursor.h"
#include "stock_map_check.h"
#include "stock_play_frontend.h"
#include "stock_play_data.h"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>

namespace {
using namespace Moho;
using namespace stockplay;
using stockskirmish::Require;
int VerifySeed(const char* pcFile, SessionLaunch& pending, bool ai, const char* gameData, const char* shaders) {
    LocalReplay reference;
    Require(reference.Open(pcFile) && reference.header.mInfo && reference.beats>0,"Missing PC recording");
    const auto& launch=*pending.mInfo->AsNew();
    auto expected=launch.mRandomSeed;
    auto seats=launch.mTeamInfo.size();
    Require(expected==reference.header.mInfo->mRandomSeed && seats==reference.header.mInfo->mTeamInfo.size(),
            "PC seed or seat count differs from the selected launch");
    stockreplay::Recorder record;
    auto capture=[&](LaunchInfoNew& info) {
        Require(record.Capture(info,pending.mName),"Capture replay header");
    };
    auto play=[&](Sim& sim,freshproduction::LocalClient& client,stocksave::Session&) {
        constexpr auto output="SeedCheck.SC2Replay";
        Require(record.Start(output,client),"Recording needs a clean working directory");
        stockskirmish::PublishFrames(sim,client);
        const unsigned ticks=std::min(reference.beats,200u);
        for (unsigned i=0;i<ticks;++i) client.Advance();
        Require(record.Beats()==ticks && record.Finish(),"Finish seed recording");
        LocalReplay observed;
        Require(observed.Open(output) && observed.beats==ticks && observed.initialSync && observed.header.mInfo,"Read back local replay");
        auto seed=observed.header.mInfo->mRandomSeed;
        Require(seed==expected && observed.header.mInfo->mTeamInfo.size()==seats,"Native seed or seat count changed");
        std::printf("Recorded seed selected %u PC %u x64 %u seats %zu PC beats %u x64 beats %u\n",
                    expected,reference.header.mInfo->mRandomSeed,seed,seats,reference.beats,observed.beats);
    };
    return stocksave::Run(ai,play,gameData,shaders,nullptr,nullptr,nullptr,capture,&pending);
}

struct Trial {
    const char* flag;
    const char* file;
    const char* end;
    int limit;
};
constexpr Trial trials[]={
    {"--seats","seats.lua","SC2SEATS END 600",601},
    {"--field","field.lua","SC2FIELD END 420",421},
    {"--salvage","salvage.lua","SC2SALVAGE END 850",851},
    {"--gantry","gantry.lua","SC2GANTRY END 1620",1621},
    {"--isles","isles.lua","SC2ISLES END 30",31},
    {"--count","count.lua","SC2COUNT END 108",109},
    {"--works","works.lua","SC2WORK END 900",901},
    {"--queue","queue.lua","SC2QUEUE END 1200",1230},
    {"--resume","resume.lua","SC2RESUME END 1780",1781},
};
const Trial* trial=nullptr;
bool outcome=false;
bool finished=false;
int Emit(lua_State* L) {
    if (auto* line=lua_tostring(L,1)) {
        if (outcome && !std::strncmp(line,"SC2LIFE DONE ",13)) finished=true;
        if (trial && !std::strcmp(line,trial->end)) finished=true;
        std::puts(line);
    }
    return 0;
}
void QueueOrders(Sim& sim,freshproduction::LocalClient& client) {
    const auto tick=sim.mTick;
    if (tick==20) {
        BVIntSet builder;
        builder.Add(0);
        SUnitCommand order(UNITCOMMAND_BuildMobile);
        order.mId=101;
        order.mBlueprint=sim.mRules->FindUnit(RResId("uub0001"));
        Require(order.mBlueprint,"Missing land factory blueprint");
        order.mTarget={STITARGET_Position,{0xf0000000u},{680,sim.mMap->TerrainSample(680,332),332}};
        client.send.IssueCommand(builder,order,true,false);
    }
    if (tick<300) return;
    auto& factory=stockskirmish::Actor(sim,3);
    Require(factory.GetUnitBlueprint()->mBlueprintId=="uub0001","Expected land factory");
    const auto id=factory.GetId();
    auto build=[&](const char* name,int job,int n) {
        BVIntSet selected;
        selected.Add(id.value);
        SUnitCommand order(UNITCOMMAND_BuildFactory);
        order.mId=job;
        order.mBlueprint=sim.mRules->FindUnit(RResId(name));
        Require(order.mBlueprint,"Missing production blueprint");
        order.mUnknown70=order.mUnknown74=n;
        client.send.IssueCommand(selected,order,false,false);
    };
    if (tick==300) client.send.UnitCommand(id,"SetPaused","true");
    if (tick==310) build("uul0002",102,5);
    if (tick==320) client.send.DecreaseCommandCount(102,2);
    if (tick==330) client.send.UnitCommand(id,"SetRepeatQueue","true");
    if (tick==340) client.send.UnitCommand(id,"SetPaused","false");
    if (tick==370) client.send.UnitCommand(id,"SetPaused","true");
    if (tick==390) client.send.UnitCommand(id,"SetPaused","false");
    if (tick==420) client.send.UnitCommand(id,"SetRepeatQueue","false");
    if (tick==435) client.send.DecreaseCommandCount(102,2);
    if (tick==450) build("uum0111",103,1);
}

void Observe(Sim& sim, freshproduction::LocalClient& client, stocksave::Session&) {
    std::ifstream f(trial ? trial->file : "opening.lua", std::ios::binary);
    Require(f.good(),"Missing skirmish recorder");
    std::string source{std::istreambuf_iterator<char>(f),std::istreambuf_iterator<char>()};
    Require(!f.bad() && sim.mTick==0,"Start at tick zero");
    if (outcome) {
        std::ifstream tail("outcome.lua",std::ios::binary);
        Require(tail.good(),"Missing outcome recorder");
        source+='\n';
        source.append(std::istreambuf_iterator<char>(tail),std::istreambuf_iterator<char>());
        Require(!tail.bad(),"Unreadable outcome recorder");
    }
    lua_pushcfunction(sim.mLua,Emit);
    lua_setglobal(sim.mLua,"SC2_TEST_LOG");
    stockskirmish::Script(sim.mLua,source.c_str());
    lua_pushnil(sim.mLua);
    lua_setglobal(sim.mLua,"SC2_TEST_LOG");
    stockskirmish::PublishFrames(sim,client);
    const int limit=outcome ? 12020 : trial ? trial->limit : 1010;
    const bool queue=trial && !std::strcmp(trial->flag,"--queue");
    while (sim.mTick<limit && !sim.mStopped && !finished) {
        int t=sim.mTick;
        if (queue) QueueOrders(sim,client);
        client.Advance();
        Require(sim.mTick==t+1 && lua_gettop(sim.mLua)==0,"Tick failed");
    }
    Require((!outcome && !trial) || finished,"Missing end marker");
}
}
int main(int argc,char** argv) {
    using namespace Moho;
    using namespace stockplay;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    const char* recording=nullptr;
    if (argc>2 && std::string(argv[1])=="--verify-seed") {
        recording=argv[2];
        argc-=2;
        argv+=2;
    }
    if (argc>1 && !recording) {
        outcome=std::string(argv[1])=="--outcome";
        for (const auto& t:trials)
            if (std::string(argv[1])==t.flag) trial=&t;
    }
    if (outcome || trial) {
        --argc;
        ++argv;
    }
    if (argc<5 || std::string(argv[1])!="--game" || std::string(argv[3])!="/map") return 2;
    try {
        PCGameFiles gf;
        gf.Open(argc,argv);
        UserUnit::RegisterReflection();
        MenuPreferences prefs(argv[1],false);
        MenuLaunchState state(argv[1],argv[2],prefs);
        DialogHost prompts;
        UIDialog dialog(prompts);
        auto& ctx=state.context;
        MenuLoad load(ctx.ui,ctx.L,ctx.launches,dialog);
        stockskirmish::Require(state.startup.Begin(argc-3,argv+3,load) && ctx.launches.Pending(),"No map launch");
        Launch launch;
        bool ai=false;
        state.Prepare(launch,ai);
        auto& info=*state.pending->mInfo->AsNew();
        std::printf("SC2PAIR SEED %u\n",info.mRandomSeed);
        for (unsigned i=0;i<info.mTeamInfo.size();++i) {
            auto team=LuaDecode(info.mTeamInfo[i],ctx.L);
            auto field=[&](const char* k) {
                auto o=LuaRawField(team,k);
                if(!o.Push()) return std::string("nil");
                auto* L=ctx.L;
                std::string v=lua_isboolean(L,-1)?(lua_toboolean(L,-1)?"true":"false"):
                              lua_isstring(L,-1)?lua_tostring(L,-1):"nil";
                lua_pop(L,1);return v;
            };
            std::printf("SC2PAIR S %u %s %s %s %s %s %s\n",i+1,field("ArmyName").c_str(),field("Faction").c_str(),
                        field("Team").c_str(),field("PlayerColor").c_str(),field("Human").c_str(),
                        field("AIPersonality").c_str());
        }
        const bool islands=trial && std::string(trial->flag)=="--isles";
        if (islands ? (launch.match.id!="sc2_mp_103" && launch.match.id!="SC2_MP_103")
                    : (launch.match.id!="sc2_mp_001" && launch.match.id!="SC2_MP_001")) return 3;
        if (recording) return VerifySeed(recording,*state.pending,ai,argv[1],argv[2]);
        if (trial && !std::strcmp(trial->flag,"--queue")) {
            stockreplay::Recorder record;
            auto capture=[&](LaunchInfoNew& data) {
                Require(record.Capture(data,state.pending->mName),"Capture queue header");
            };
            auto play=[&](Sim& sim,freshproduction::LocalClient& client,stocksave::Session& slot) {
                Require(record.Start("Factory.SC2Replay",client),"Need a clean recording directory");
                Observe(sim,client,slot);
                for (int i=0;i<30;++i) client.Advance();
                Require(record.Beats()==1230 && record.Finish(),"Finish factory recording");
            };
            return stocksave::Run(ai,play,argv[1],argv[2],nullptr,nullptr,nullptr,capture,state.pending.get());
        }
        return stocksave::Run(ai,Observe,argv[1],argv[2],nullptr,nullptr,nullptr,{},state.pending.get());
    } catch(const std::exception& ex){std::fprintf(stderr,"opening: %s\n",ex.what());return 1;}
}
