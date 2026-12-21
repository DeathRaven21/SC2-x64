#include "transport_fixture.h"
#include "../src/moho/AiTransportImpl.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/ScmResource.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"

namespace transport {
using namespace Moho;
struct Rules : RRuleGameRules {
    int next=9;
    int NextBlueprintOrdinal() override { return next++; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    EntityCategory cats[8];
    const EntityCategory& LookupCategory(const char* name) const override { return cats[Key(name)]; }
};
static void Bones(const CAiTransportImpl::Bones& bones) {
    Show(U(bones.size()));
    for (auto& b:bones) {
        Show(b.index);
        Show(floats::Bits(b.position.x));Show(floats::Bits(b.position.y));Show(floats::Bits(b.position.z));
        Show(floats::Bits(b.value)&255);
    }
}
struct Native {
    std::shared_ptr<RScmResource> mesh;
    Native() {
        auto& data=scmtest::file;
        mesh=RScmResource::Create("cargo.scm",gpg::CopyMemBuffer(data.data(),unsigned(data.size())));
        Check(mesh!=nullptr);
    }
    void Test(const Trial& t) {
        Rules rules;
        EntityDB db;
        Sim sim;
        sim.mRules=&rules;sim.mEntities=&db;
        for (U k=0;k<8;++k)
            for (U j=0;j<=children;++j) if (t.masks[k]>>j&1) rules.cats[k].mSet.Add(j+9);
        RUnitBlueprint bp{"carrier",&rules};
        Unit u{&sim};
        u.mConstant.mEntity.value=1;u.mConstant.mBlueprint=&bp;
        Entity prop(&sim);
        std::unique_ptr<RUnitBlueprint> cargo[children];
        Unit units[children];
        CUnitMotion motion(u);
        for (U j=0;j<children;++j) {
            auto& d=t.data[j];
            auto& child=units[j];
            cargo[j]=std::make_unique<RUnitBlueprint>("child",&rules);
            // The original fixture assigns ordinals directly. The native
            // blueprint also constructs an embedded animation tree.
            cargo[j]->mBlueprintOrdinal=int(10+j);
            auto& info=cargo[j]->mTransport;
            info.mStorageSize=d.size;info.mAirClass=t.classes>>j&1;
            info.mTeleportTime=d.time;info.mAttachType=types[d.type];
            child.mConstant.mBlueprint=cargo[j].get();child.mConstant.mEntity.value=t.id[j];
            child.mSim=&sim;child.mUnitMotion=(t.motion>>j&1)?&motion:nullptr;
            child.mUnknown9AF=t.air>>j&1;
            child.mUnitVariable.mUnknown20=std::int64_t(t.skip>>j&1)<<31;
            u.mAttachedEntities.emplace_back(&child);
        }
        u.mAttachedEntities.emplace_back(&prop);u.mAttachedEntities.emplace_back(&units[1]);
        if (t.actor) {
            auto pose=std::make_shared<CAniPose>(.75f,mesh);
            u.mActor=std::make_unique<CAniActor>(pose,pose);
        }
        auto& b=bp.mTransport;
        b.mStorageSlots=t.first;
        b.mLandingBones={"joint_1","joint_3","unknown"};
        b.mLaunchingBones={"unknown"};
        b.mTransportBoneSets={{types[0],{"joint_1"}},{types[1],b.mLandingBones},{types[3],{}},
                              {types[0],{"joint_3"}}};
        auto owner=CreateAiTransport(u);
        auto& p=static_cast<CAiTransportImpl&>(*owner);
        u.mTransport=&p;
        auto* node=&db.mEntitySets;
        for (auto* set:{&p.mPending,&p.mWaiting,&p.mStored,&p.mPickup}) {
            Check(node->mNext==set && set->mPrev==node);node=set;
        }
        Check(node->mNext==&db.mEntitySets);
        Show(p.UseCommandGoal());Show(p.IsTeleporter());Show(p.IsTerminus());
        Show(U(p.mBones.size()));Bones(p.mLanding);Bones(p.mLaunching);
        Show(u.GetAttributes().mUnknownA4);Show(p.StorageSlots());
        p.SetStorageSlots(t.capacity);
        p.mUsed=t.used;p.mReserved=t.reserved;p.mLaunchIndex=U(-1);
        Show(u.GetAttributes().mUnknownA4);Show(p.FreeSlots());
        for (U i=0;i<children;++i) {
            if (t.stored>>i&1) p.mStored.Insert(&units[i]);
            p.mPickup.Insert(&units[i]);
        }
        p.ResetPickup();Show(p.FreeSlots());Show(p.mLaunchIndex);Show(!p.mPickup.mMembers.size());
        if (t.occupied) p.mAttached.push_back({1,{},0});
        Show(p.CanLoadUnit(nullptr));
        for (U i=0;i<children;++i) {
            Show(p.Contains(&units[i]));Show(p.CanLoad(cargo[i].get()));Show(p.CanLoadUnit(&units[i]));
        }
        p.mAttached.clear();
        for (bool flag:{false,true}) {
            auto set=p.GetCargo(flag);
            Show(U(set.mMembers.size()));
            for (auto* e:set.mMembers) Show(e->mConstant.mEntity.value);
        }
        UnitSet request;
        u.mVariable.mTransform28={{.8f,0,.6f,0},{0,-2.5f,0}};p.mMode=t.mode;
        auto pose=std::make_shared<CAniPose>(.75f,mesh);
        for (U i=0;i<children;++i) {
            auto& child=units[i];
            if (!t.single || !i) request.Insert(&child);
            child.mActor=std::make_unique<CAniActor>(pose,pose);
            child.mVariable.mTransform28.rotation={.5f,.5f,.5f,.5f};
            cargo[i]->mFootprint.mSizeX=1+i;cargo[i]->mFootprint.mSizeZ=2;
            cargo[i]->mAir.mCanFly=t.air>>i&1;
            cargo[i]->mTransport.mAttachBone=i&1?"joint_1":"";
            Show(p.Reserve(child,t.preferred[i]));
            Show(p.Reserve(child,t.preferred[i]));
            if (t.motion>>i&1) child.mUnit77C.Set(&u);
        }
        for (U i=0;i<23 && t.actor;++i) {
            U j=i%children;
            gpg::Vector3 point{},direction{};float height=0;
            Show(p.CanStore(*cargo[j]));
            Show(p.ReservePickup(units[j],point,direction,height));
            for (float x:{point.x,point.y,point.z,direction.x,direction.y,direction.z,height}) Show(floats::Bits(x));
            if (i%3==0) for (U k=0;k<2;++k) p.CancelPickup(units[j]);
            Show(p.mReserved);Show(p.mLandingIndex);Show(p.mPickupDelay);
        }
        p.PlanLoading(request,{t.point[0],t.point[1]});
        auto words=[](const void* ptr,U n){
            U raw[7];std::memcpy(raw,ptr,n*4);
            for (U i=0;i<n;++i) Show(raw[i]);
        };
        words(&p.mLoadCenter,2);words(&p.mLoadPose,7);words(&p.mLoadHeading,3);
        for (U i=0;i<children;++i) {
            auto& child=units[i];
            Show(p.ReservedBone(&child));
            if (t.actor) {
                auto loc=p.BoardingPoint(&child);words(&loc,3);
                auto target=p.BoardingPose(&child);words(&target,7);
                auto direction=p.BoardingDirection(&child);words(&direction,3);
                auto c=p.BoardingCell(child);words(&c,1);
                c=p.LoadingCell(child);words(&c,1);
            }
            if (t.skip>>i&1) child.mVariable.mUnknown115=true;
        }
        Show(p.CountPending());
        for (U pass:{0,1}) {
            if (pass) p.PruneReservations();
            Show(p.mAttached.size());
            for (auto& a:p.mAttached) { Show(a.index);Show(a.childBone);Show(a.unit.Get()->mConstant.mEntity.value); }
        }
        for (auto& child:units) child.mVariable.mUnknown115=true;
        u.mTransport=nullptr;owner.reset();Check(db.mEntitySets.Empty());
    }
};
} // namespace transport
int main(int argc,char** argv) { return transport::Run<transport::Native>(argc,argv); }
