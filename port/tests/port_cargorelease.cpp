#include "build_occupancy.h"
#include "cargorelease_fixture.h"
#include "../src/moho/AiTransportImpl.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/CommandTaskActions.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/RandomStream.h"
#include "../src/moho/NavigationIndex.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitAttachment.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"
extern "C" {
#include <lua.h>
}

namespace cargorelease {
using namespace Moho;
struct Rules : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    EntityCategory empty,category;
    const EntityCategory& LookupCategory(const char* key) const override {
        return !std::strcmp(key,"COMMAND")?category:empty;
    }
};
struct Army : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Actions : CommandTaskActions {
    void Kill(Unit& u,Entity* other,const char* reason,float amount) override {
        Check(!amount && !std::strcmp(reason,other?"Damage":""));
        u.mVariable.mUnknown115=true;
        Show(0x100+u.mConstant.mEntity.value+(other?0x10:0));
    }
};
struct Navigator : CAiNavigatorLand {
    void AbortMove(bool value) override { Show(0x300+value); }
};
struct Observer : Listener<EAiTransportEvent> {
    void OnEvent(EAiTransportEvent value) override { Show(0x200+value); }
};
struct Agent : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
struct Native {
    NavigationPlanner planner;
    ScriptState vm;
    lua_State* L=vm.Get();
    occupancy::Spatial space;
    Rules rules;
    Army army;
    Actions actions;
    std::unique_ptr<RUnitBlueprint> bp[5];
    std::shared_ptr<CAniSkel> skel=DefaultSkel();
    Native() {
        CScriptObject::Register(L);Check(!vm.Run(script,"@cargorelease"));
        Check(space.map.SetPlayableArea({0,0,16,16}));
        for (int j=0;j<5;++j) {
            bp[j]=std::make_unique<RUnitBlueprint>(names[j],&rules);
            bp[j]->mBlueprintOrdinal=j;bp[j]->mSizeY=0;
        }
    }
    void Test(const Trial& t) {
        rules.category.mSet.ResetStorage();
        for (U j=0;j<4;++j) if (t.command>>j&1) rules.category.mSet.Add(j);
        space.Begin(t);
        CRandomStream rng(t.seed);
        Sim sim;EntityDB db;
        sim.mEntities=&db;sim.mMap=&space.map;sim.mOccupancy=&space.view;
        sim.mRules=&rules;sim.mLua=L;sim.mRandom=&rng;sim.mCommandActions=&actions;
        Unit units[5];
        Agent agents[4];
        sim.mGroupPlanner=&planner;
        auto& u=units[4];
        std::unique_ptr<CUnitMotion> m[5];
        for (U j=0;j<5;++j) {
            auto& a=units[j];
            a.mSim=&sim;a.mArmy=&army;a.mConstant.mBlueprint=bp[j].get();a.mConstant.mEntity.value=t.Id(j);
            bp[j]->mFootprint=space.main;
            lua_getglobal(L,names[j]);Check(a.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
            a.mVariable.mLayer=j==4 && t.air?LAYER_Air:LAYER_Land;
            a.mVariable.mTransform28={{1,0,0,0},{2.f+3*j,6,4.f+j}};
            a.mUnitVariable.mUnknown20=0xc00;a.mTransportLoad=3;
            bp[j]->mAir.mCanFly=t.fly>>j&1;a.mVariable.mUnknown115=t.dead>>j&1;a.mUnknown1A1=t.destroyed>>j&1;
            m[j]=std::make_unique<CUnitMotion>(a);
            m[j]->mVertical=VerticalMotion::Bottom;
            if (t.motion>>j&1) {
                a.mUnitMotion=m[j].get();
                if ((t.seed>>j)&1) {
                    auto& nav=agents[j];
                    a.mNavigationAgent=&nav;nav.mFlagsA0=1;nav.mRadius=.75f;
                    planner.ChangeAgentLayer(nav,0);
                    std::memcpy(&a.mVariable.mTransform28.rotation,t.rotation,16);
                }
            }
        }
        std::memcpy(&u.mVariable.mTransform28.rotation,t.rotation,16);
        auto p=std::make_unique<CAiTransportImpl>(u);u.mTransport=p.get();
        auto pose=std::make_shared<CAniPose>();pose->mSkeleton=skel.get();
        u.mActor=std::make_unique<CAniActor>(pose,pose);
        Observer observer;p->Subscribe(observer);
        if (t.seed&8) {
            p->mLaunching={{7,{}},{-1,{}},{8,{}}};
            u.mPendingCoords={{1,0,0,0},{3,5,7}};
            for (U j=0;j<4;++j) {
                auto& a=units[j];bp[j]->mTransport.mStorageSize=j+1;
                p->mPickup.Insert(&a);p->mReserved+=j+1;p->mPending.Insert(&a);
                p->AddToStorage(a);
                Show(p->mReserved);Show(p->mUsed);Show(a.mUnit77C.Get()==&u);Show(p->Contains(&a));
            }
            auto copy=p->Stored();
            for (auto* e:copy.mMembers) Show(e->mConstant.mEntity.value);
            for (U j=0;j<3;++j) {
                auto& a=units[j];
                if (t.seed>>(j+4)&1) {
                    auto launch=p->LaunchFromStorage(a);
                    U out[7];std::memcpy(out,&launch,sizeof out);
                    for (U x:out) Show(x);
                    Show(p->mLaunchIndex);
                } else p->RemoveFromStorage(a);
                Show(p->mUsed);Show(a.mUnit77C.Get()!=nullptr);
            }
            auto removed=p->EmptyStorage();
            for (auto* e:removed.mMembers) Show(e->mConstant.mEntity.value);
            Show(p->mUsed);Show(u.mAttachedEntities.empty());
        }
        for (int j=0;j<6;++j)
            p->mAttached.push_back({t.Bone(j%4),ScopedWeakPtr<Unit>(j==2?nullptr:&units[j%4]),55+j});
        Navigator navigator;p->mTeleporter=t.seed>>4&1;
        for (U j=0;j<4;++j) {
            auto& a=units[j];a.mNavigator=&navigator;
            if (t.pending>>j&1) p->mPending.Insert(&a);
            if ((t.seed>>(j+6))&1) Show(p->Attach(a));
            Show(a.mUnit77C.Get()==&u);Show(a.mParent.Get()!=nullptr);Show(a.mBone);
            if (!a.mUnit77C.Get()) a.mUnit77C.Set(&u);
            for (int k=0;k<2;++k) Show(AttachUnit(a,u,t.Bone(j),j,{{1,0,0,0},{float(j),0,0}}));
            Show(a.mUnitVariable.mUnknown20);
            if (auto* nav=a.mNavigationAgent) Show(nav->mBucketId);
            if (t.stored>>j&1) p->mStored.Insert(&a);
        }
        p->ActivatePending();
        if (t.direct) {
            for (U k=0;k<2;++k) Show(DetachUnit(units[0],u,t.grounded,t.preserve));
            p->RemovePending(&units[0],false);
        }
        if (t.single) Show(p->TryDetach(units[1]));
        auto out=p->DetachAll(t.dying);
        Show(out.mMembers.end()-out.mMembers.begin());
        for (auto* e:out.mMembers) Show(e->mConstant.mEntity.value);
        Show(rng.mTwister.mIndex);Show(p->mPendingActive);Show(u.mAttachedEntities.size());
        for (U j=0;j<4;++j) {
            auto& a=units[j];
            Show(p->HasPending(&a));Show(p->ActivePending(&a));
            Show(a.mUnitVariable.mUnknown20);Show(a.mParent.Get()!=nullptr);Show(a.mUnit77C.Get()!=nullptr);
            Show(a.mVariable.mLayer);Show(a.IsDead());Show(a.IsDestroyed());Show(Bits(a.mTransportLoad));
            Show(U(m[j]->mState));Show(m[j]->mUnknown90);
            for (auto v:{m[j]->mDestination,m[j]->mDirection}) { Show(Bits(v.x));Show(Bits(v.y));Show(Bits(v.z)); }
            if (auto* nav=a.mNavigationAgent) {
                for (auto v:{nav->mPosition.x,nav->mPosition.z,nav->mPosition.y,
                             nav->mDirection.x,nav->mDirection.z,nav->mHeading}) Show(Bits(v));
                U cell;std::memcpy(&cell,&nav->mIndexCell,4);Show(cell);Show(nav->mBucketId);
                for (U k=0;k<5;++k) if (nav->mIndex==&planner.Layer(k)) Show(k);
                NavigationPlanner::Unregister(*nav);
            }
        }
        Show(p->mAttached.size());
        for (const auto& entry:p->mAttached) {
            Show(entry.index);Show(entry.childBone);
            Show(entry.unit.Get()?entry.unit.Get()->mConstant.mEntity.value:0);
        }
        u.mTransport=nullptr;p.reset();
        Check(db.mEntitySets.Empty() && !observer.Subscribed());
        Show(sim.mDestroyed.size());
        for (auto* e:sim.mDestroyed) Show(e->mConstant.mEntity.value);
        Check(!lua_gettop(L));lua_getglobal(L,"result");std::puts(lua_tostring(L,-1));
        lua_settop(L,0);Check(!vm.Run("result=''","@reset"));
    }
};
} // namespace cargorelease
int main(int argc,char** argv) { return cargorelease::Run<cargorelease::Native>(argc,argv); }
