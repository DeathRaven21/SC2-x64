#include "../src/moho/AiAttacker.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/AiTransport.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/CommandMove.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/CommandTaskActions.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/NavigationGoal.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"
#include "cmdmove_fixture.h"

namespace cmdmove {
using namespace Moho;
struct Rules : RRuleGameRules {
    EntityCategory category;
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    const EntityCategory& LookupCategory(const char* name) const override {
        Check(!std::strcmp(name,"TRANSPORTATION"));Show(0xaa);
        return category;
    }
};
struct Agent : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
struct Navigator : IAiNavigator {
    bool success;
    Vector2f goal;
    explicit Navigator(const Data& d) : success(d.success),goal{d.goal[0],d.goal[1]} {}
    void AbortMove(bool force) override { Show(0x80+force); }
    EAiNavigatorStatus GetStatus() const override { std::abort(); }
    bool GetSpeedThroughGoal() const override { std::abort(); }
    void SetSpeedThroughGoal(bool value) override { Show(0x90+value); }
    bool SetGoalXZ(const Vector2f& p,bool flag) override {
        Check(!flag);Show(0x100+bool(First()));Point(p.x,p.y);return success;
    }
    Vector2f GoalPosition() const override { Show(0x200);return goal; }
    void SetMoving(bool on) noexcept override { Show(0x300+on+2*bool(First())); }
    bool SetGoal(const NavigationGoal& g,bool flag) override {
        Check(!flag);Show(0x400);Show(g.area.x0);Show(g.area.y0);
        goal={float(g.area.x0),float(g.area.y0)};
        return success;
    }
    bool UpdateGoal(const gpg::Vector3& p) override {
        Show(0x500);Point(p.x,p.z);goal={p.x,p.z};return success;
    }
};
struct Attacker : IAiAttacker {
    unsigned WeaponCount() const override { std::abort(); }
    UnitWeapon* WeaponAt(unsigned) const override { std::abort(); }
    void SetDesiredTarget(const SCommandTarget& t) override {
        Check(!t.mType && !t.mEntity.Get() && t.mBone==-1 && !t.mMobile);
        Show(0x60);
    }
};
struct Transport : IAiTransport {
    bool IsTeleporter() const override { std::abort(); }
    bool IsTerminus() const override { std::abort(); }
    UnitSet GetCargo(bool) override { std::abort(); }
    bool CanLoad(const RUnitBlueprint*) const override { std::abort(); }
    void ResetPickup() override { std::abort(); }
    bool Teleport(gpg::Vector3) override { std::abort(); }
};
struct Army : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Parent : CCommandTask {
    using CCommandTask::CCommandTask;
    int Execute() override { std::abort(); }
};
struct Native : CommandTaskActions {
    Rules rules;
    Sim sim;
    Army army;
    RUnitBlueprint bp{"move",&rules};
    Unit unit{&sim},other{&sim};
    Agent agent;
    Attacker attack;
    Transport transport;
    CUnitCommand cmd[3];
    CUnitCommandQueue queue{&unit};
    STIMap map{32,32};
    gpg::BitArray2D clear{32,32},reserved{32,32};
    BuildOccupancy grid{map,clear,clear,nullptr,&reserved};
    Navigator nav;
    CTaskStage stage;
    CTaskThread thread{&stage};
    Parent parent{&thread,&unit,&sim,nullptr};
    CUnitMoveTask* move=nullptr;
    CUnitFormAndMoveTask* form=nullptr;
    CCommandTask* task=nullptr;
    static void Init() {
        for (int i=0;i<46;++i) Show(AbortAfterMove(EUnitCommandType(i)));
        Broadcaster<EFormationdStatus> updates;
        {
            CUnitMoveTask listener;
            updates.Subscribe(listener);
            Check(updates.First()==static_cast<Listener<EFormationdStatus>*>(&listener));
        }
        Check(!updates.First());
        Entity victim;
        {
            SCommandTarget second;
            {
                SCommandTarget first;
                first.mEntity.Set(&victim);
                second.mEntity.Set(&victim);
                Check(victim.mWeakHead==&second.mEntity && second.mEntity.mNext==&first.mEntity);
            }
            Check(victim.mWeakHead==&second.mEntity && !second.mEntity.mNext);
        }
        Check(!victim.mWeakHead);
        CUnitMoveTask a;
        CUnitFormAndMoveTask b;
        Check(a.mAbort && !a.mDone && !b.mDone);
    }
    static void Finish() {}
    void AdjustDestination(Unit& u,gpg::Vector3& p,gpg::Rect2f& r,bool flag,bool reserve) override {
        Check(&u==&unit && !reserve && !r.x0 && !r.y0 && !r.x1 && !r.y1);
        float values[]{p.x,p.y,p.z};
        Adjust(values,flag);
        p={values[0],values[1],values[2]};
    }
    void SetWeaponTarget(UnitWeapon&,const SCommandTarget&) noexcept override { std::abort(); }
    void FireWeapon(UnitWeapon&) override { std::abort(); }
    void CallTransport(CCommandTask& p,Unit& target) override {
        Check(&p==&parent && &target==&other);
        Show(0xab);
    }
    explicit Native(const Data& d) : nav(d) {
        sim.mCommandActions=this;
        sim.mMap=&map;
        sim.mOccupancy=&grid;
        sim.mRules=&rules;
        army.mVariable.mUnknown10C=d.army;
        bp.mFootprint={3,2,1,0,0,0,0};
        bp.mAI.mAttacker.mNeedUnpack=d.unpack;
        bp.mBlueprintOrdinal=37;
        unit.mConstant.mBlueprint=other.mConstant.mBlueprint=&bp;
        if (d.transportation) rules.category.mSet.Add(37);
        other.mTransport=&transport;
        if (d.related) unit.mUnit784.Set(&other);
        unit.mVariable.mTransform28.position={9,2,10};
        unit.mNavigationAgent=d.agent?&agent:nullptr;
        unit.mNavigator=d.nav?&nav:nullptr;
        unit.mAttacker=d.attacker?&attack:nullptr;
        unit.mArmy=&army;
        unit.mUnitVariable.mUnknown20=d.immobile?2:0;
        unit.mCommandQueue=d.count?&queue:nullptr;
        cmd[0].mVariable.mType=EUnitCommandType(d.first);
        cmd[1].mVariable.mType=EUnitCommandType(d.second);
        queue.mType=EUnitCommandType(d.queueType);
        for (int i=0;i<3;++i) {
            cmd[i].mTarget.mType=STITARGET_Position;
            cmd[i].mTarget.mPosition={12.5f,0,13.5f};
            if (unsigned(i)<d.count) queue.mCommands.emplace_back(&cmd[i]);
        }
        if (d.equal) agent.mGoalCell={12,13};
        auto* c=d.explicitCommand?&cmd[2]:nullptr;
        gpg::Vector3 p{d.point[0],d.point[1],d.point[2]};
        NavigationGoal area({8,8,12,14},{});
        switch (d.kind) {
        case 0: move=CreateMoveTask(parent,p,d.transport);break;
        case 1: move=CreateMoveTask(parent,Vector2f{p.x,p.z},c,d.fixed);break;
        case 2: MoveTo(parent,area,c,d.fixed);move=static_cast<CUnitMoveTask*>(thread.mTaskTop);break;
        case 3: move=CreateMoveWithinTask(parent,p,d.radius);break;
        case 4: form=CreateFormMoveTask(parent,p);break;
        case 5: form=CreateFormMoveTask(parent,Vector2f{p.x,p.z});break;
        case 6: form=CreateFormMoveTask(parent,area);break;
        }
        if (move) {
            Check(move->mParent==&parent);
            move->mReserved=d.reserve;
            move->mAdjust=d.adjust;
            if (d.reserve) ReserveCommandArea(unit,{5,5,7,7},true);
            task=move;
        } else task=form;
        Check(task && thread.mTaskTop==task && task->mNext==&parent && task->mResultOut==&parent.mResult);
    }
    void State() {
        Show(parent.mResult);Show(thread.mWaiting);Show(thread.mPending);
        Show(U(unit.mUnitVariable.mUnknown20));Show(unit.mUnit784.Get()!=nullptr);
        Show(nav.First()!=nullptr);Show(cmd[0].First()!=nullptr);Show(cmd[2].First()!=nullptr);
        auto r=unit.mReservedArea;
        Show(r.x0);Show(r.y0);Show(r.x1);Show(r.y1);
    }
    void Snapshot() {
        Show(task->mUnknown24);
        auto g=move?move->mGoal:form->mGoal;
        Point(g.x,g.y);
        if (move) {
            Show(move->mAbort);Show(move->mTransport);Show(move->mReserved);
            Show(move->mDone);Show(move->mFixed);Show(move->mAdjust);Show(Bits(move->mRadiusSquared));
        } else Show(form->mDone);
        State();
    }
    void Step() { Show(task->Execute());Snapshot(); }
    void CommandEvent(U id) {
        for (auto& c:cmd) c.Notify(ECommandEvent(id));
        if (move) move->OnEvent(FORMATIONSTATUS_FormationUpdated);
        else form->OnEvent(FORMATIONSTATUS_FormationUpdated);
        Snapshot();
    }
    void NavEvent(U id) {
        thread.mPending=7;
        thread.StartWaiting();
        nav.Notify(EAiNavigatorEvent(id));
        Snapshot();
    }
    void Destroy() {
        delete task;
        Check(thread.mTaskTop==&parent);
        State();
        queue.mCommands.clear();
    }
};
} // namespace cmdmove
int main(int argc,char** argv) {
    return cmdmove::Cases<cmdmove::Native>(argc,argv);
}
