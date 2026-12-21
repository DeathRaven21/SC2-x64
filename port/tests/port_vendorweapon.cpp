#include "vendorweapon_fixture.h"
#include "weapon_script.h"
#include "../src/moho/AiAttacker.h"
#include "../src/moho/CommandInteract.h"
#include "../src/moho/CommandTaskActions.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/VendorBlueprint.h"
#include "../src/moho/WeaponBlueprint.h"

namespace vendorweapon {
using namespace Moho;
struct Rules final : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    std::unique_ptr<RVendorWeaponItemBlueprint> items[5];
    Rules() {
        for (U j=0;j<5;++j) {
            items[j]=std::make_unique<RVendorWeaponItemBlueprint>("item",this);
            items[j]->mWeaponLabel=labels[j];
        }
    }
    RVendorWeaponItemBlueprint* FindVendorWeaponItem(const RResId& id) override {
        auto n=Item(id.mName.c_str());
        return n<0 ? nullptr:items[n].get();
    }
};
struct Attacker final : IAiAttacker {
    UnitWeapon* weapons=nullptr;
    U owner=0,count=0;
    void SetDesiredTarget(const SCommandTarget&) override { std::abort(); }
    U WeaponCount() const override {
        std::printf("N%u",owner);
        return count;
    }
    UnitWeapon* WeaponAt(U i) const override {
        Check(i<count);
        std::printf("A%u",i);
        return weapons+i;
    }
    UnitWeapon* WeaponByLabel(const std::string& label) const override {
        auto n=Slot(owner,count,label.c_str());
        return n<0 ? nullptr:weapons+n;
    }
    void SetTargetTaskWaiting(UnitWeapon& weapon,bool waiting) override {
        for (U j=0;j<slots;++j) if (weapons+j==&weapon) {
            Waiting(owner*slots+j,waiting);
            return;
        }
        std::abort();
    }
};
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    Rules rules;
    Sim sim;
    CommandTaskActions actions;
    RUnitBlueprint body{"store",&rules};
    RVendorBlueprint catalog{"catalog",&rules};
    Unit store{&sim},actors[units];
    UnitVendor vendor{&store,&catalog};
    Attacker attackers[units];
    std::unique_ptr<RWeaponBlueprint> bp[limit];
    UnitWeapon weapons[limit];
    CTaskThread* threads[limit]{};
    CTaskStage stage;
    Native() {
        CScriptObject::Register(L);
        Check(!vm.Run(setup,"@vendorweapon"));
        sim.mRules=&rules;
        sim.mLua=L;
        sim.mCommandActions=&actions;
        store.mConstant.mBlueprint=&body;
        body.mVendor.mAutoVend=true;
        body.mVendor.mKillWhenUsed=false;
        for (U j=0;j<units;++j) {
            actors[j].mSim=&sim;
            actors[j].mConstant.mEntity.value=j+9;
            actors[j].mAttacker=attackers+j;
            attackers[j].owner=j;
            attackers[j].weapons=weapons+j*slots;
        }
        for (U j=0;j<limit;++j) {
            auto& w=weapons[j];
            lua_getglobal(L,("w"+std::to_string(j)).c_str());
            Check(w.CScriptObject::Attach(LuaObject(L,-1)));
            lua_settop(L,0);
            bp[j]=std::make_unique<RWeaponBlueprint>("weapon",&rules);
            w.mSim=&sim;
            w.mBlueprint=bp[j].get();
            w.mAttacker=attackers+j/slots;
            w.mUnit=actors+j/slots;
            w.mTask=std::make_unique<CFireWeaponTask>(w);
            threads[j]=stage.NewThread(w.mTask.get(),false);
        }
    }
    ~Native() {
        stage.DestroyThreads();
        for (auto& w:weapons) w.mTask.reset();
        Check(!CFireWeaponTask::InstanceCount());
    }
    void Play(const Trial& q) {
        CommandUnits members;
        catalog.mWeaponItems=q.items;
        for (U j=0;j<units;++j) {
            if (j<q.Count()) members.Insert(actors+j);
            attackers[j].count=q.Weapons(j);
            actors[j].mUnknown9B2=false;
        }
        for (U j=0;j<limit;++j) {
            weapons[j].mEnabled=q.Enabled(j);
            bp[j]->mManualFire=q.Manual(j);
            weapons[j].mTask->Wake(0,false);
            threads[j]->mPending=3;
            if (q.Sleeping(j)) threads[j]->StartWaiting();
        }
        bool used=vendor.Use(members);
        Check(!lua_gettop(L));
        lua_getglobal(L,"result");
        std::printf(" %u [%s] ",U(used),lua_tostring(L,-1));
        lua_pop(L,1);
        lua_pushliteral(L,"");lua_setglobal(L,"result");
        for (auto& actor:actors) std::printf("%u",U(actor.mUnknown9B2));
        for (U j=0;j<limit;++j)
            State(weapons[j].mEnabled,threads[j]->mWaiting,U(threads[j]->mPending));
        for (auto* head:{&stage.mRunning,&stage.mWaiting}) {
            std::putchar('/');
            for (auto* node=head->mPrev;node!=head;node=node->mPrev)
                for (U j=0;j<limit;++j) if (threads[j]==node) std::printf("%u",j);
        }
    }
};
} // namespace vendorweapon
int main(int argc,char** argv) { return vendorweapon::Run<vendorweapon::Native>(argc,argv); }
