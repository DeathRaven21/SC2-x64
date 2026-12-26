// Exercise a supplied PC skirmish save with two or eight armies.
// No new game, spawned units, direct damage, state edits or save writes.
#include "rule_entities.h"
#include "DiskBootstrap.h"
#include "rulesdata_fixture.h"
#include "stock_simulation_native.h"
#include "stock_save_session.h"
#include "stock_replay_session.h"
#include "stock_play_data.h"
#include <cmath>
#include <map>
#include <fstream>
#include <iterator>

namespace {
using namespace Moho;
using stockskirmish::Require;

const char* probe=nullptr;
int endTick=0;
bool extended=false,team=false;
int Emit(lua_State* L) {
    if (auto* line=lua_tostring(L,1)) std::puts(line);
    return 0;
}
void Observe(Sim& sim,freshproduction::LocalClient& client,stocksave::Session& slot) {
    const int start=sim.mTick;
    Require(slot.Loaded() && start>0 && sim.mArmies.size()==(extended || team?8u:2u) && sim.mFocusArmy==0,
            "unexpected army count or player seat in PC save");
    const int stopTick=team ? start+161 : extended ? start+100 : endTick;
    stockworld::Session view(sim,client);
    view.Prepare("");
    slot.Restore(view);
    Require(view.receiver.tick==start && !view.receiver.Entries().empty(),"missing restored view");
    // In later team checkpoints the local commander has been destroyed.
    if (team) {
        std::printf("restored tick %d armies %zu view %zu team\n",start,
                    sim.mArmies.size(),view.receiver.Entries().size());
    } else {
        auto& actor=stockskirmish::Actor(sim,0);
        const auto from=actor.GetPosition();
        Require(!actor.IsDead() && actor.mCommandQueue,"player commander unavailable");
        std::printf("restored tick %d armies %zu view %zu local %s at %.6f %.6f\n",start,
                    sim.mArmies.size(),view.receiver.Entries().size(),
                    actor.GetUnitBlueprint()->mBlueprintId.c_str(),from.x,from.z);
    }
    if (probe) {
        // The resume script adds an order. The waypoint script only
        // observes existing orders, starting at the saved tick itself.
        std::ifstream file(probe,std::ios::binary);
        Require(file.good() && start<stopTick,"Missing script or incompatible saved tick");
        std::string script{std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
        Require(!file.bad(),"Unreadable save probe");
        lua_pushcfunction(sim.mLua,Emit);
        lua_setglobal(sim.mLua,"SC2_TEST_LOG");
        lua_pushnumber(sim.mLua,float(stopTick));
        lua_setglobal(sim.mLua,"SC2_TEST_END");
        stockskirmish::Script(sim.mLua,script.c_str());
        lua_pushnil(sim.mLua);
        lua_setglobal(sim.mLua,"SC2_TEST_LOG");
        lua_pushnil(sim.mLua);
        lua_setglobal(sim.mLua,"SC2_TEST_END");
        while (sim.mTick<stopTick && !sim.mStopped) {
            int tick=sim.mTick;
            client.Advance();
            Require(sim.mTick==tick+1 && sim.mTick==view.receiver.tick && !lua_gettop(sim.mLua),
                    "saved simulation and view lost sync");
        }
        Require(sim.mTick==stopTick,"short save probe");
        return;
    }
    auto& actor=stockskirmish::Actor(sim,0);
    const auto from=actor.GetPosition();
    const auto goal=stockskirmish::Actor(sim,1u<<20).GetPosition();
    BVIntSet selected;
    selected.Add(actor.GetId().value);
    SUnitCommand order(UNITCOMMAND_AggressiveMove);
    order.mId=119;
    order.mTarget={STITARGET_Position,{0xf0000000u},goal};
    client.send.IssueCommand(selected,order,true,false);
    bool queued=false,moved=false;
    int contact=-1;
    std::map<unsigned,float> hp;
    for (int step=0;step<5000 && !sim.mStopped;++step) {
        int tick=sim.mTick;
        client.Advance();
        Require(sim.mTick==tick+1 && view.receiver.tick==sim.mTick && !lua_gettop(sim.mLua),
                "loaded simulation and view did not advance together");
        if (!queued || !moved) {
            auto& current=stockskirmish::Actor(sim,0);
            auto* command=current.mCommandQueue?current.mCommandQueue->Front():nullptr;
            if (!queued && command && command->mConstant.mId==order.mId &&
                command->mVariable.mType==order.mType) {
                queued=true;
                std::printf("attack move accepted tick %d id %d\n",sim.mTick,order.mId);
            }
            auto p=current.GetPosition();
            auto travel=std::hypot(p.x-from.x,p.z-from.z);
            if (queued && !moved && travel>=4) {
                moved=true;
                std::printf("commander moved tick %d distance %.6f\n",sim.mTick,travel);
            }
        }
        if (contact<0) {
            for (unsigned team=0;team<2 && contact<0;++team) {
                for (auto& [id,e]:sim.mEntities->ArmyRange(team)) {
                    auto* unit=e?e->AsUnit():nullptr;
                    if (!unit) continue;
                    auto current=unit->mVariable.mUnknown1C[0];
                    auto was=hp.find(id);
                    if (was!=hp.end() && was->second>current) {
                        for (auto& record:unit->mTrackedDamage) {
                            auto* source=record->mSource.Get();
                            if (!source || source->mArmy==unit->mArmy || record->mTick<tick ||
                                record->mAmount<=0) continue;
                            contact=sim.mTick;
                            std::printf("combat tick %d attacker %u target %u health %.6f to %.6f\n",
                                        contact,source->GetId().value,id,was->second,current);
                            break;
                        }
                    }
                    hp[id]=current;
                    if (contact>=0) break;
                }
            }
        }
        if (queued && moved && contact>=0 && sim.mTick>=contact+30) break;
        if (step==20) Require(queued,"order was not applied to the loaded commander");
    }
    Require(queued && moved && contact>start && sim.mTick>=contact+30,
            "no completed movement and post-combat trace");
    std::printf("continued tick %d after combat %d\n",sim.mTick,sim.mTick-contact);
}
} // namespace

int main(int argc,char** argv) {
    using namespace Moho;
    if ((argc!=4 && argc!=5) || std::string(argv[1])!="--game") return 2;
    if (argc==5) {
        std::string mode=argv[4];
        if (mode=="--trace") {
            probe="resume.lua";
            endTick=1780;
        } else if (mode=="--teams") {
            team=true;
            probe="team_restore.lua";
        } else if (mode=="--waypoints" || mode=="--extended") {
            extended=mode=="--extended";
            probe="waypoints_restore.lua";
            endTick=490;
        } else return 2;
    }
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        std::string dir=argv[2],path=argv[3];
        StockGameData data(dir);
        UserUnit::RegisterReflection();
        ScriptState user;
        auto saved=std::make_unique<SavedGameLaunch>(stocksave::detail::ReadSlot(path,user.Get(),true));
        bool ai=false;
        auto& info=*saved->mInfo->mOriginal;
        auto match=stockreplay::detail::Describe(info,ai);
        std::printf("map %s seed %u seats %zu\n",match.id.c_str(),match.seed,match.sides.size());
        return stocksave::Run(ai,Observe,(dir+"/gamedata").c_str(),nullptr,nullptr,path.c_str(),nullptr,
                              {},nullptr,{},std::move(saved));
    } catch(const std::exception& ex) {
        std::fprintf(stderr,"PC save: %s\n",ex.what());
        return 1;
    }
}
