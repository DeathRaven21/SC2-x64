#include "stock_save_session.h"
#include "../src/moho/CommandAbility.h"
#include "../src/moho/CommandControl.h"
#include "../src/moho/IssueImmediate.h"
#include "../src/moho/MeshBlueprint.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/UnitCommand.h"
#include <array>
#include <vector>

namespace stockability {
using namespace Moho;
using stockskirmish::Require;

struct Comparison {
    static constexpr int samples=120;
    std::array<std::vector<int>,samples+1> history;
    unsigned savedCaps=0;
    int checkpoint=-1;

    void operator()(Sim& sim,freshproduction::LocalClient& client,stocksave::Session& slot) {
        stockworld::Session s(sim,client);
        s.Prepare("");
        slot.Restore(s);
        auto* entity=sim.mEntities->Find(EntId{0});
        auto* actor=entity?entity->AsUnit():nullptr;
        Require(actor && actor->mNavigationAgent,"missing commander");
        auto& unit=*actor;
        auto* ability=FindUnitAbility(unit,"acu_hunker");
        Require(ability,"missing Hunker blueprint");
        auto issue=[&]() {
            CommandUnits members;
            members.Insert(actor);
            SUnitCommand order(UNITCOMMAND_Ability);
            lua_newtable(sim.mLua);
            lua_pushliteral(sim.mLua,"acu_hunker");
            lua_setfield(sim.mLua,-2,"AbilityId");
            order.mData=LuaObject(sim.mLua,-1);
            lua_pop(sim.mLua,1);
            Require(UNIT_IssueImmediateCommand(sim,order,members),"ability order rejected");
        };
        auto advance=[&]() {
            Require(!sim.mStopped,"early game over");
            client.Advance();
            Require(!lua_gettop(sim.mLua),"simulation Lua stack");
        };
        if (!slot.Loaded()) {
            Require(!ability->mEnabled,"Hunker should start locked");
            ResearchPanel panel(s.L,s.orders);
            panel.Load();
            for (auto name:{"UCB_HEALTH","UCB_REGENERATION","UCA_HUNKER"}) {
                auto id=panel.Id(name);
                while (panel.Available()<panel.Cost(id) && sim.mTick<3000) {
                    advance();
                    panel.Refresh();
                }
                Require(panel.TryResearch(id),"research rejected");
                for (int i=0;i<40;++i) { advance();panel.Refresh(); }
                Require(sim.mArmies.at(0)->ResearchFlag(id,2),"research unfinished");
            }
            Require(ability->mEnabled,"research did not enable ability");
            savedCaps=unit.GetAttributes().mCommandCaps;
            issue();
            for (int i=0;i<25;++i) advance();
            checkpoint=sim.mTick;
            if (!slot.Save("active.sav",s)) throw std::runtime_error(slot.LastError());
        }
        Require(checkpoint==sim.mTick && ability->mCommandTask && ability->mActivated,"missing active ability");
        auto& nav=*unit.mNavigationAgent;
        // RegisterUnitNavigation constructs a new agent on load (0x7aaaab).
        // These two temporary controls belong to the agent, not the save.
        Require(bool(nav.mFlagsA0&4)==!slot.Loaded() &&
                nav.mSteering.mUnknown0C==(slot.Loaded()?1.f:0.f),"agent controls");
        auto compare=[&](int offset) {
            auto* task=dynamic_cast<CUnitAbilityTask*>(ability->mCommandTask);
            auto& items=unit.mVariable.mOrnaments;
            int live=0;
            if (task) {
                Require(task->mUnit==actor && task->mBlueprint==ability->mBlueprint && task->mSim==&sim &&
                        task->mCommand && unsigned(task->mSavedCaps)==savedCaps,"ability ownership");
                for (auto& link:task->mEffects) if (link.Get()) ++live;
            }
            auto caps=unit.GetAttributes().mCommandCaps;
            auto blocked=unit.mUnitVariable.mFlags68[5];
            if (!offset) {
                Require(task && task->mUnknown24==2 && task->mEffects.size()==5 && live==3 &&
                        task->mAbilities.size()==3 && blocked && !caps,"incomplete active state");
                Require(items.size()==1 && items.front().mMesh && items.front().mMesh->mBlueprintId==
                        "/effects/entities/hunkershield/hunkershield_mesh","missing shield ornament");
                std::printf("%s tick %d shield %u effects %d/%zu\n",slot.Loaded()?"Loaded":"Saved",
                            sim.mTick,items.front().mId,live,task->mEffects.size());
            }
            if (offset==32) Require(!blocked && unsigned(caps)==savedCaps && items.empty() && !live &&
                                    task && task->mUnknown24==3 && task->mEffects.empty(),"Hunker release");
            std::vector<int> state{sim.mTick,int(ability->mState),ability->mEnabled,ability->mActivated,
                ability->mActivationTick,ability->mCooldownTick,ability->CanActivate(sim.mTick),
                int(caps),blocked,task?task->mUnknown24:-1,task?task->mCommand->mConstant.mId:0,live};
            for (auto& item:items) state.push_back(int(item.mId));
            if (task) for (auto& link:task->mEffects) state.push_back(link.Get()!=nullptr);
            if (slot.Loaded()) Require(state==history.at(offset),"restored ability differs");
            else history.at(offset)=std::move(state);
        };
        compare(0);
        for (int i=1;i<=samples;++i) {
            if (i==31) {
                Require(ability->CanActivate(sim.mTick),"toggle still locked");
                issue();
            }
            advance();
            compare(i);
        }
        Require(ability->CanActivate(sim.mTick) && !ability->mActivated && !ability->mCommandTask &&
                !(nav.mFlagsA0&4) && nav.mSteering.mUnknown0C==1.f,"cooldown did not complete");
        std::printf("Ready tick %d\n",sim.mTick);
    }
};
} // namespace stockability

int main(int argc,char** argv) {
    if (argc<2) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    using namespace stockskirmish;
    Match match;
    match.id="sc2_mp_001";
    match.sides.clear();
    int starts[]={1,6,5};
    for (unsigned i=0;i<3;++i) match.sides.push_back({
        "ARMY_"+std::to_string(starts[i]),1+int(i),1+int(i),i,i==0?"":"Normal"
    });
    match.settings={{"Victory","demoralization"},{"NoRushOption","Off"},{"TeamSpawn","random"},
                    {"FogOfWar","none"},{"GameSpeed","fast"}};
    try {
        UserUnit::RegisterReflection();
        stockability::Comparison compare;
        int rc=stocksave::Run(true,std::ref(compare),argv[1],nullptr,nullptr,nullptr,&match);
        if (rc) return rc;
        return stocksave::Run(true,std::ref(compare),argv[1],nullptr,nullptr,"active.sav");
    } catch (const std::exception& ex) {
        std::fprintf(stderr,"Ability save test failed at %s\n",ex.what());
        return 1;
    }
}