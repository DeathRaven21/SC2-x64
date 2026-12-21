#include "../src/moho/AiAttacker.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/CommandPatrol.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/CommandTaskFactory.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitWeapon.h"
#include "../src/moho/WeaponBlueprint.h"
#include "patrolattack_fixture.h"

namespace patrolattack {
using namespace Moho;
struct Rules : RRuleGameRules {
    EntityCategory category;
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    const EntityCategory& LookupCategory(const char*) const override { return category; }
};
struct Navigator : IAiNavigator {
    bool moving=false;
    void AbortMove(bool) override { std::abort(); }
    EAiNavigatorStatus GetStatus() const override { std::abort(); }
    bool GetSpeedThroughGoal() const override { std::abort(); }
    void SetSpeedThroughGoal(bool) override { std::abort(); }
    bool SetGoal(const NavigationGoal&,bool) override { Show(707);return false; }
    void SetMoving(bool value) noexcept override { moving=value;Show(0x300+value); }
    bool IsMoving() const override { Show(0x704);return moving; }
};
struct Attacker : IAiAttacker {
    mutable UnitWeapon weapons[3];
    std::unique_ptr<RWeaponBlueprint> bp[3];
    Entity entities[4];
    SCommandTarget desired;
    U choice;
    U Index(const Entity* e) const {
        if (!e) return ~0u;
        for (U i=0;i<4;++i) if (e==entities+i) return i;
        std::abort();
    }
    void Print(const Candidates& v) const {
        Show(U(v.capacity()));
        for (const auto& weak:v) Show(Index(weak.Get()));
    }
    explicit Attacker(const Data& d,Rules& rules) : choice(d.choice) {
        for (U i=0;i<3;++i) {
            bp[i]=std::make_unique<RWeaponBlueprint>("weapon",&rules);
            bp[i]->mAutoInitiateAttackOnPatrol=(d.allowed>>i)&1;
            weapons[i].mBlueprint=bp[i].get();
            weapons[i].mEnabled=(d.enabled>>i)&1;
        }
    }
    void SetDesiredTarget(const SCommandTarget&) override { std::abort(); }
    unsigned WeaponCount() const override { Show(0xab);return 3; }
    UnitWeapon* WeaponAt(unsigned i) const override { Check(i<3);Show(0xc0+i);return weapons+i; }
    const SCommandTarget& DesiredTarget() const override { Show(0xdd);return desired; }
    Entity* ChooseTarget(UnitWeapon& w,const Candidates& list,float radius,bool flag) override {
        U i=U(&w-weapons);
        Check(i<3 && !flag);Show(0x100+i);Show(Bits(radius));Print(list);
        return i==choice?entities+i:nullptr;
    }
};
struct Parent : CCommandTask { int Execute() override { std::abort(); } };
struct Native : CommandTaskFactory {
    Sim sim;
    Rules rules;
    Navigator nav;
    RUnitBlueprint bp{"owner",&rules};
    Attacker attacker;
    Unit unit{&sim},ally{&sim};
    CUnitCommand cmd;
    CUnitCommandQueue queue{&unit};
    Parent parent;
    CUnitPatrolTask task;
    Entity* selected=nullptr;
    WeakLink* heads[4]{};
    static void Init() {}
    static void Finish() {}
    CCommandTask* Attack(CCommandTask& p,const SCommandTarget& t,UnitWeapon* weapon) override {
        Check(!weapon && &p==&parent && t.mType==1 && t.mEntity.Get());
        selected=t.mEntity.Get();
        return nullptr;
    }
    explicit Native(const Data& d) : attacker(d,rules) {
        sim.mRules=&rules;sim.mCommandTasks=this;
        unit.mConstant.mBlueprint=&bp;
        bp.mAI.mGuardScanRadius=12;bp.mAI.mGuardReturnRadius=7;
        unit.mNavigator=&nav;
        unit.mAttacker=ally.mAttacker=&attacker;
        ally.mUnitVariable.mUnknown20=d.attack?8:0;
        unit.mCommandQueue=&queue;queue.mCommands.emplace_back(&cmd);
        cmd.mVariable.mType=d.form?UNITCOMMAND_FormPatrol:UNITCOMMAND_Patrol;
        cmd.mUnits.mMembers.resize(d.companion?2:1,nullptr);
        cmd.mUnits.mMembers[0]=&unit;
        if (d.companion) cmd.mUnits.mMembers[1]=&ally;
        unit.mGuardState->position.x=d.zero?0:4;
        unit.mVariable.mTransform28.position.x=4;
        nav.moving=d.moving;
        for (U i=0;i<4;++i) {
            auto& e=attacker.entities[i];
            e.mSim=&sim;e.mConstant.mBlueprint=&bp;e.mVariable.mTransform28.position.x=d.x;
            e.mSpatial=std::make_unique<EntitySpatialState>();
            gpg::Sphere sphere{{i==3?20.f:1.f,0,0},3};
            if (!d.noShape || i!=2)
                e.mSpatial->collision=std::make_unique<DColPrimSphere>(sphere,gpg::Vector3{});
        }
        attacker.entities[0].mVariable.mUnknown115=d.dead;
        attacker.entities[1].mUnknown1A1=d.destroyed;
        attacker.desired.mType=STITARGET_Entity;attacker.desired.mEntity.Set(attacker.entities+3);
        for (U i=0;i<d.targets;++i) {
            auto& list=unit.mGuardState->targets;
            ScopedWeakPtr<Entity> candidate(i%5==3?nullptr:attacker.entities+i%4);
            list.InsertRange(list.end(),&candidate,&candidate+1);
        }
        for (U i=0;i<4;++i) heads[i]=attacker.entities[i].mWeakHead;
        task.mUnit=&unit;task.mSim=&sim;task.mParent=&parent;task.mCommand=&cmd;
        task.mUnknown24=1;task.mGoal.area={10,0,11,0};
        task.mDistanceSquared=999;task.mNavigating=d.navigating;
        task.mBox={{},{{1,0,0},{0,1,0},{0,0,1}},{4,4,4}};
    }
    void CheckHeads() {
        for (U i=0;i<4;++i) Check(heads[i]==attacker.entities[i].mWeakHead);
    }
    void Vector() {
        gpg::managed_fastvector_n<ScopedWeakPtr<Entity>,20> list;
        {
            ScopedWeakPtr<Entity> source[8];
            for (U i=0;i<8;++i) source[i].Set(attacker.entities+(i+1)%4);
            auto insert=[&](U at,U first,U last) {
                list.InsertRange(list.begin()+at,source+first,source+last);
                attacker.Print(list);
            };
            insert(0,1,8);insert(2,0,2);insert(8,0,6);insert(1,0,8);
            list.ResetStorage();attacker.Print(list);
            for (U n:{0u,1u,3u}) {
                for (U j=0;j<n;++j) insert(0,0,8);
                list.ResetStorage();
                Check(list.empty() && list.capacity()==20);
                attacker.Print(list);
            }
        }
        CheckHeads();
    }
    void Acquire() {
        Show(attacker.Index(task.AttackTarget()));
        Show(Bits(unit.mGuardState->position.x));
        CheckHeads();
    }
    void Step(float x) {
        selected=nullptr;
        unit.mVariable.mTransform28.position.x=x;
        Show(task.Execute());Show(attacker.Index(selected));Show(Bits(unit.mGuardState->position.x));
        Show(Bits(task.mDistanceSquared));Show(task.mNavigating);Show(task.mDone);
        CheckHeads();
    }
    ~Native() { queue.mCommands.clear(); }
};
} // namespace patrolattack

int main(int argc,char** argv) {
    return patrolattack::Cases<patrolattack::Native>(argc,argv);
}
