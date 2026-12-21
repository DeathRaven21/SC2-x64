#include "ai_brain_lua.h"
#include "aibuild_fixture.h"
#include "../src/moho/AiBuilder.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/Unit.h"

namespace aibuild {
using namespace aibrain64;
struct Data : Catalog {
    mutable std::string lookups;
    EntityCategory mobile,factory,engineer;
    RUnitBlueprint bp[count]{{names[0],this},{names[1],this},{names[2],this},{names[3],this},
                            {names[4],this},{names[5],this},{names[6],this},{names[7],this}};
    Data() {
        for (U i=0;i<count;++i) bp[i].mBlueprintOrdinal=int(ordinals[i]);
        Set(mobile,4);
        Set(factory,31);
        Set(engineer,15);
    }
    void Set(EntityCategory& c,U mask) {
        c=EntityCategory{};
        c.mHelper.mRules=this;
        for (U j=0;j<count;++j) if (mask&(1u<<j)) c.mSet.Add(ordinals[j]);
    }
    RBlueprint* AtOrdinal(int n) const override {
        lookups+=std::to_string(n)+",";
        for (U i=0;i<count;++i) if (unsigned(n)==ordinals[i]) return const_cast<RUnitBlueprint*>(bp+i);
        return nullptr;
    }
    RUnitBlueprint* FindUnit(const RResId& key) override {
        lookups+=key.mName+",";
        for (U i=0;i<count;++i) if (key.mName==names[i]) return bp+i;
        return nullptr;
    }
    const EntityCategory& LookupCategory(const char* name) const override {
        lookups+=std::string(name)+",";
        if (!std::strcmp(name,"MOBILE")) return mobile;
        if (!std::strcmp(name,"FACTORY")) return factory;
        Check(!std::strcmp(name,"ENGINEER"));
        return engineer;
    }
};
struct Builder final : CAiBuilderImpl {
    struct Navigator final : CAiNavigatorImpl {
        void AbortMove(bool) override { std::abort(); }
        void SetSpeedThroughGoal(bool) override { std::abort(); }
    } navigator;
    bool enabled=false,building=false;
    bool IsEnabled() const override { return enabled; }
    bool HasBuildCommand() const override { return building; }
    gpg::Vector3 BuildPosition() const override { std::abort(); }
    void SetArmReady(bool) override { std::abort(); }
    void Configure(Unit& u,U f) {
        enabled=(f&2)!=0;
        building=(f&32)!=0;
        u.mBuilder=(f&1) ? this:nullptr;
        u.mNavigator=(f&64) ? &navigator:nullptr;
        // Only the non-null motion test is consulted.
        u.mUnitMotion=(f&128) ? reinterpret_cast<CUnitMotion*>(this) : nullptr;
        navigator.mStatus=EAiNavigatorStatus((f>>8)&3);
    }
};

struct Native : Host {
    Data data;
    Vm game{*this};
    Builder builders[count];
    Entity plain;
    Unit units[count];
    Native() {
        game.Describe("IsAnyEngineerBuilding","IsAnyEngineerBuilding");
        game.Describe("GetAvailableFactories","NumCurrentlyBuilding");
        game.Describe("DecideWhatToBuild","DecideWhatToBuild",true);
        game.Initialize(init);
        sim.mRules=&data;
        game.army.mUnitSets.resize(5);
        game.army.mFirstUnitOrdinal=32;
        game.army.mLastUnitOrdinal=36;
        for (U j=0;j<count;++j) {
            auto& u=units[j];
            u.mSim=&sim;
            u.mArmy=&game.army;
            u.mConstant.mEntity.value=Id(j);
            u.mConstant.mBlueprint=data.bp+j%5;
            u.mVariable.mTransform28.position={X(j),-500.f,Z(j)};
            Check(game.army.mUnitSets[j%5].Insert(&u).second);
            Check(u.CScriptObject::Attach(Global(game.L,Name(j).c_str())));
        }
        plain.mConstant.mBlueprint=data.bp+2;
        PutCategory(game.L,data,"all",{32,33,34,35,36});
        PutCategory(game.L,data,"even",{32,34,36});
        PutCategory(game.L,data,"odd",{33,35});
        PutCategory(game.L,data,"none",{});
        lua_register(game.L,"requireUnit",[](lua_State* L) {
            try { Unit::Require(L,1); return 0; }
            catch (const LuaRuntimeError& error) { lua_pushstring(L,error.what()); }
            return lua_error(L);
        });
        {
            CAiBrain expired;
            Check(expired.Attach(Global(game.L,"dead")));
        }
        for (auto* source:failures) aibrain64::Run(game.vm,source);
        Check(!lua_gettop(game.L));
    }
    void Step(U i) {
        data.lookups.clear();
        data.Set(game.army.mVariable.mCategories[1],Mask(i,0));
        data.Set(data.bp[0].mEconomy.mBuildable,Mask(i,1));
        data.Set(units[0].GetAttributes().mCategory,Mask(i,2));
        for (U j=0;j<count;++j) {
            auto& u=units[j];
            U f=Flags(i,j),t=Target(i,j);
            u.mVariable.mUnknown114=(f&4)!=0;
            u.mVariable.mUnknown115=(f&8)!=0;
            u.mUnknown1A1=(f&16)!=0;
            u.mUnitVariable.mUnknown20=State(i,j);
            u.mBuildTarget.Set(t<count ? units+t : t==count ? &plain:nullptr);
            builders[j].Configure(u,f);
            std::printf("%d%d",int(units[0].CanBuild(data.bp[j])),int(u.IsMovingOrBuilding()));
        }
        aibrain64::Run(game.vm,"sample("+std::to_string(i)+")");
        std::printf(" %u %s %s\n",i,Result(game.vm).c_str(),data.lookups.c_str());
    }
};
} // namespace aibuild

int main(int argc,char** argv) {
    return aibuild::Run<aibuild::Native>(argc,argv);
}
