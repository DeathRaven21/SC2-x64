#include "../src/moho/AbilityBlueprint.h"
#include "../src/moho/CommandControl.h"
#include "../src/moho/CommandCostume.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/Unit.h"
#include "cmdcontrol_fixture.h"
#include "gpg/Archive.h"
extern "C" {
#include <lua.h>
}

namespace cmdcontrol {
using namespace Moho;
struct Rules : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};
struct Army : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Native {
    const Data& d;
    ScriptState vm;
    lua_State* L=vm.Get();
    Unit u;
    static void Init() { COMMAND_RegisterCostumeTask();gpg::SER_RunHelpers(); }
    explicit Native(const Data& input):d(input) {
        CScriptObject::Register(L);
        Check(!vm.Run(d.Script(),"@fixture"));
    }
    void Run() {
        if (!d.kind) {
            lua_getglobal(L,"actor");Check(u.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
            auto& flags=u.mUnitVariable.mFlags68;
            flags[3]=d.pause;flags[4]=false;
            u.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(d.caps);
            u.GetAttributes().mToggleCaps=ERuleBPUnitToggleCaps(d.toggles);
            SetCommandPaused(u,!flags[3]);
            SetCommandPaused(u,d.again?!flags[3]:flags[3]);
            Show(flags[3]);Show(flags[4]);Show(u.mVariable.mUnknown116);
            lua_getglobal(L,"log");Name(lua_tostring(L,-1));lua_pop(L,1);
        } else {
            lua_getglobal(L,"data");
            LuaObject input(L,-1);lua_pop(L,1);
            if (d.kind==1) {
                std::unique_ptr<CUnitCostumeTask> t(CreateCommandCostume(u,input));
                Check(t && t->mTarget==&u);
                Show(t->mLayer);Show(t->mClear);Show(t->mRefresh);
                for (auto& key:t->mSets) Name(key.c_str());
            } else Ability(input);
        }
        Check(!lua_gettop(L));
    }
    void Ability(const LuaObject& input) {
        Rules rules;
        Army army;
        Sim sim;
        u.mSim=&sim;u.mArmy=&army;
        u.mVariable.mUnknown114=d.building;
        army.mVariable.mUnknown10E=d.blocked;
        army.mVariable.mUnknown16C=d.noRush;
        auto& v=u.mUnitVariable;
        v.mUnknown04[2]=d.mode==7;
        v.mUnknown20=d.states;
        v.mUnknown2C[3]=d.progress;
        CUnitCostumeTask waiting;
        auto* thread=sim.mTaskStage.NewThread(&waiting,false);
        thread->mPending=43;
        bool destroyed=false;
        if (d.mode==18) waiting.mDestroyed=&destroyed;
        RAbilityBlueprint bp[]={{"first",&rules},{"second",&rules},{"third",&rules}};
        v.mAbilities.resize(3);
        for (U i=0;i<3;++i) {
            auto& b=bp[i];auto& info=v.mAbilities[i];
            b.mResourceId.mName=d.Id(i);
            if (d.escape) b.mBlueprintId="escapepod";
            b.mCanUseDuringNoRush=d.bypass;
            b.mCommandType=EAbilityCommandType(d.CommandType());
            b.mActivateOnBuildProgress=0.5f;
            b.mCooldown=1;
            if (d.mode>=9 && d.mode<=12) b.mActivationConditions.push_back({EAACT_BuildProgress,{},0});
            if (d.mode>=13 && d.mode<=16) {
                b.mActivationConditions.push_back({EAACT_Resource,{},0});
                b.mActivationConditions.push_back({EAACT_CheckUnitState,{},1ull<<52});
            }
            info.mBlueprint=&b;info.mEnabled=d.enabled;info.mName=d.Slot(i);
            if (d.mode==20) info.mCooldownTick=0;
            if (d.mode==21) info.mState=EAST_Activated;
            info.mActivated=d.mode==17 || d.mode==18;
            info.mCommandTask=&waiting;
        }
        for (auto* info:{FindUnitAbility(u,d.selector%5),FindUnitAbility(u,d.Id(d.selector%3)),
                         FindUnitAbilitySlot(u,d.Slot(d.selector%3))})
            Show(info?U(info-v.mAbilities.data())+1:0);
        Show(HasAnyUnitState(u,32));
        Show(CanStartAbility(u,input));Show(thread->mPending);
        waiting.mDestroyed=nullptr;
    }
};
} // namespace cmdcontrol
int main(int argc,char** argv) { return cmdcontrol::Cases<cmdcontrol::Native>(argc,argv); }
