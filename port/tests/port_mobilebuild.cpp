#include "build_actor.h"
#include "mobilebuild_fixture.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/CommandMobileBuild.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/SimSpawn.h"

namespace mobilebuild {
struct Factory : CommandTaskFactory {
    using CommandTaskFactory::MobileBuild;
    CCommandTask* Guard(CCommandTask&,const SCommandTarget& target) override {
        Check(target.mEntity.Get()!=nullptr);
        Show(0xa00);
        return nullptr;
    }
};
struct Catalog : Rules {
    RUnitBlueprint* seed=nullptr;
    RUnitBlueprint* FindUnit(const RResId& id) override {
        Check(id.mName=="seed");
        Show(0xa01);
        return seed;
    }
    const EntityCategory& LookupCategory(const char* key) const override {
        if (!std::strcmp(key,"RECLAIMABLE") || !std::strcmp(key,"INVULNERABLE") ||
            !std::strcmp(key,"FERRYBEACON") || !std::strcmp(key,"PODSTAGINGPLATFORM")) return data[0];
        return Rules::LookupCategory(key);
    }
};
struct Output : CAiBuilderImpl {
    bool IsEnabled() const override { return true; }
    void Insert(CUnitCommand& c,int index) override {
        Check(index==-1 && c.mVariable.mType==UNITCOMMAND_Move);
        auto p=c.mTarget.mPosition;
        Show(0xa02);Show(Bits(p.x));Show(Bits(p.y));Show(Bits(p.z));
    }
};
struct Driver : NativeBuild,SimSpawnService {
    Factory factory;
    Catalog catalog;
    SpatialDB space{32,32};
    Output output;
    CCommandDB commands{&sim};
    CUnitMobileBuildTask* task=nullptr;
    int spawns=0;
    explicit Driver(const Sample& q):NativeBuild(q) {
        sim.mSpawn=this;
        sim.mCommandManager=&commands;
        sim.mCommandTasks=&factory;
        sim.mRules=&catalog;
        for (U j=0;j<12;++j) catalog.data[j]=rules.data[j];
        catalog.seed=&eng;
        grid.db=&space;
        map.SetPlayableArea({0,0,32,32});
        dynamic_cast<TSimConVar<bool>&>(*CSimConCommand::Find("ai_InstaBuild")).Get(sim)=n&4;
        army.SetIgnoreUnitCap(true);
        bp.mFootprint={2,2,1,0,0,0,0};
        bp.mPhysics.mBuildOnLayerCaps=LAYER_Land;
        bp.mPhysics.mMotionType=n&1 ? RULEUMT_Land:RULEUMT_None;
        bp.mPhysics.mSkirtSizeX=Size(n);bp.mPhysics.mSkirtSizeZ=2;
        bp.mCollisionOffsetY=.25f;
        if (n%25==3) bp.mPhysics.mBuildRestriction=RULEUBR_OnMassDeposit;
        if (Seed(n)) bp.mGeneral.mSeedUnit.Assign("seed");
        maker.mEconomy.mMaxBuildDistance=Reach(n);
        maker.mEconomy.mNeedToFaceTargetToBuild=(n&2) && n%11==0;
        if (n%7==4) builder.mNavigationAgent=nullptr;
        command.mUnknown14B=true;
        if (n%6==2) command.mVariable.mUnknown68=command.mVariable.mUnknown6C=-1;
        if (n%3==0) actor.mBuilder=&output;
        actor.mVariable.mTransform28.position={19,4,18};
        Check(!vm.Run(seedTrace,"@seed"));
        if (Crowd(n)) {
            auto& u=guards[1];
            u.mConstant.mBlueprint=&bp;
            u.mVariable.mUnknown114=SameSite(n);
            gpg::Vector3 p{X(n),0,Z(n)};
            u.mVariable.mTransform28.position=p;
            u.mSpatial=std::make_unique<EntitySpatialState>();
            u.mSpatial->bounds={{p.x-1,-1,p.z-1},{p.x+1,1,p.z+1}};
            u.mSpatial->collision=std::make_unique<DColPrimSphere>(gpg::Sphere{p,.9f},gpg::Vector3{});
            u.mSpatial->entry=std::make_unique<SpatialEntry>(space,0x100,&u);
            u.mSpatial->entry->Update(u.mSpatial->bounds);
        }
    }
    ~Driver() {
        guards[1].mSpatial.reset();actor.mBuilder=nullptr;
    }
    Unit* ConstructUnit(const SUnitCreationData& c) override {
        Check(c.mArmy==&army && c.mBuilder==&builder && c.mFlag24 && c.mFlag25 && c.mMode==1);
        Check(c.mBlueprint==(Seed(n)?&eng:&bp));
        Show(0x100+c.mFlag30);
        auto& p=c.mPose.position;
        Show(Bits(p.x));Show(Bits(p.y));Show(Bits(p.z));
        Show(Bits(c.mPose.rotation.w));
        return n%23==1 && !spawns++ ? nullptr:&actor;
    }
    void New() {
        gpg::Vector3 rally=n%6 ? gpg::Vector3{3,4,5}:gpg::Vector3{};
        task=static_cast<CUnitMobileBuildTask*>(factory.MobileBuild(parent,bp,{X(n),4,Z(n)},
                                                {.8f,0,.6f,0},rally));
        Check(task->mCommand==&command && task->Subscribed() && task->mResultOut==&parent.mResult);
        Check(thread->mTaskTop==task);
    }
    void Retarget() {
        thread->StartWaiting();thread->mPending=4;
        command.mTarget=SCommandTarget(gpg::Vector3{12,1,17});
        command.Notify(ECommandEvent(1));
        Show(0x990);
    }
    int Execute(U tick) {
        arm.SetArmReady(tick!=4 || n%4!=0);
        builder.mUnitVariable.mFlags68[3]=tick==4 && n%5==1;
        builder.mUnitVariable.mFlags68[5]=tick==5 && n%5==2;
        int result=task->Execute();
        MoveChild(task);
        return result;
    }
    void Drop() { delete task;task=nullptr;Check(!command.First()); }
    void Inspect() {
        if (task) {
            Show(task->mUnknown24);Show(task->mTarget.Get()==&actor);
            auto& p=task->mPosition;Show(Bits(p.x));Show(Bits(p.y));Show(Bits(p.z));
            Show(task->mBlocked);Show(task->mRetries);
            Show(task->mArea.x0);Show(task->mArea.y0);Show(Bits(task->mSkirt.x1));
            Show(task->mBuild.mActive);Show(Bits(task->mBuild.mIncrement));
        }
        Show(parent.mResult);Show(command.mUnknown14B);
        Show(builder.mReservedArea.x0);Show(builder.mReservedArea.y1);Show(builder.mUnknown9B3);
        ChildState();
    }
};
} // namespace mobilebuild
int main(int argc,char** argv) {
    return mobilebuild::Cases<mobilebuild::Driver>(argc,argv);
}
