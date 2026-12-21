#include "ai_brain_lua.h"
#include "killlua_fixture.h"
#include "../src/moho/CommandTaskActions.h"
#include "../src/moho/EntityLifeLua.h"
#include "../src/moho/EntityLua.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitInitialization.h"

namespace killlua {
using namespace aibrain64;
struct Rules : Catalog {
    EntityCategory benign;
    const EntityCategory& LookupCategory(const char* name) const override {
        Check(!std::strcmp(name,"BENIGN"));
        return benign;
    }
};
struct Native : CommandTaskActions {
    ScriptState vm;
    LuaInitGroups groups;
    EntityLuaBindings entities{groups};
    EntityLifeBindings life{groups};
    Sim sim;
    Rules rules;
    RUnitBlueprint target{"victim",&rules},shooter{"source",&rules};
    CAiBrain one,two;
    Army home{one,&sim},away{two,&sim};
    Unit victim,source;
    Entity plain;

    explicit Native(const Trial& t) {
        gpg::SER_RunHelpers();
        auto* L=vm.Get();
        groups.sim.Apply(L);
        lua_settop(L,0);
        Run(vm,init);
        for (Entity* e:{static_cast<Entity*>(&victim),static_cast<Entity*>(&source),&plain}) {
            const char* name=e==&victim?"victim":e==&source?"source":"plain";
            Check(e->CScriptObject::Attach(Global(L,name)));
            e->mSim=&sim;
        }
        lua_settop(L,0);
        sim.mCommandActions=this;
        sim.mRules=&rules;
        home.mConstant.mIndex=2;away.mConstant.mIndex=5;
        victim.mArmy=t.noArmy ? nullptr:&home;
        source.mArmy=t.owner ? (t.same ? &home:&away):nullptr;
        plain.mArmy=&away;
        victim.mConstant.mBlueprint=&target;
        source.mConstant.mBlueprint=&shooter;
        InitializeUnitConstants(source.mUnitConstant);
        if (t.benign) rules.benign.mSet.Add(0);
        victim.mVariable.mUnknown114=t.building;
        plain.mVariable.mUnknown115=victim.mVariable.mUnknown115=t.dead;
        victim.mTrackWeaponStats=t.trackTarget;source.mTrackWeaponStats=t.trackBy;
        victim.mStatsName="Victim";source.mStatsName="Attacker";
        if (t.attached) {
            plain.mParent.Set(&source);
            plain.mAttachedEntities.emplace_back(&victim);
        }
    }
    void Kill(Unit& who,Entity* by,const char* reason,float ratio) override {
        Check(&who==&victim && (!by || by==&source || by==&plain));
        Received(by!=nullptr,reason,ratio);
        who.mVariable.mUnknown115=true;
    }
    void Play(const Trial& t) {
        Run(vm,t.call);
        auto& tree=source.mUnitConstant.mStats;
        auto* kills=tree ? tree->GetItem("KILLS",false):nullptr;
        auto* lost=home.stats.GetItem(t.Lost().c_str(),false);
        auto* won=(t.same?home:away).stats.GetItem(t.Won().c_str(),false);
        std::printf("%d%d%d %d %d %d %s\n",victim.IsDead(),plain.mVariable.mUnknown115,
            plain.mVariable.mUnknown116,kills?kills->mValue.load():0,lost?lost->mValue.load():0,
            won?won->mValue.load():0,Result(vm).c_str());
    }
};
} // namespace killlua
int main(int argc,char** argv) { return killlua::Cases<killlua::Native>(argc,argv); }
