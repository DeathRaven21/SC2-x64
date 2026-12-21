#include "build_progress.h"
#include "factorybuild_fixture.h"
#include "../src/moho/AiBuilder.h"
#include "../src/moho/CommandBuild.h"
#include "../src/moho/CommandTaskFactory.h"
#include "../src/moho/FactoryBuild.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/SimSpawn.h"
#include "../src/moho/UnitMotion.h"

namespace factorybuild {
struct Factory : CommandTaskFactory { using CommandTaskFactory::FactoryBuild; };
struct Driver : Native,SimSpawnService {
    CUnitGetBuiltTask parent;
    Factory factory;
    CUnitMotion motion{actor},producer{builder};
    struct Agent : NavigationAgent {
        void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
    } agent;
    CUnitCommand rally[2][orderCount];
    CAiBuilderImpl source[2];
    CUnitCommandQueue output{&actor};
    CFactoryBuildTask* task=nullptr;
    Driver(const Sample& q):Native(q) {
        parent.mUnit=&builder;parent.mSim=&sim;
        sim.mSpawn=this;
        dynamic_cast<TSimConVar<bool>&>(*CSimConCommand::Find("ai_InstaBuild")).Get(sim)=n&4;
        army.SetIgnoreUnitCap(true);
        actor.mConstant.mEntity.value=0x4321;builder.mConstant.mEntity.value=0x5678;
        if (n%17!=2) army.mVariable.mCategories[1].mSet.Add(1);
        if (n%11!=5) maker.mEconomy.mBuildable.mSet.Add(1);
        if (n%21==9) builder.GetAttributes().mCategory.mSet.Add(1);
        maker.mSizeY=6;
        if (n&32) maker.mDisplay.mBuildAttachBone="missing";
        builder.mPendingCoords.position={4,6,8};
        builder.GetAttributes().mFireState=EFireState(n%3);
        actor.GetAttributes().mFireState=FIRESTATE_ReturnFire;
        actor.mCommandQueue=&output;
        command.mUnknown14B=true;
        builder.mUnitMotion=n%9==4?&producer:nullptr;
        actor.mUnitMotion=n%9?&motion:nullptr;
        actor.mNavigationAgent=n%8?&agent:nullptr;
        agent.mSteering.mFlags80=8;
        for (U k=0;k<2;++k) {
            if (n%(k+11)) (k?guards[0]:builder).mBuilder=&source[k];
            for (U j=0;j<RallySize(n,k);++j) {
                auto& cmd=rally[k][j];
                cmd.mVariable.mType=EUnitCommandType(types[j]);
                cmd.mConstant.mId=101+10*k+j;
                source[k].Commands().emplace_back((n+j)%7?&cmd:nullptr);
            }
        }
        for (U j=0;j<3;++j) {
            guards[j].mConstant.mEntity.value=100+j;
            if (n&(1u<<j)) guards[j].mUnitVariable.mUnknown20|=1ll<<UNITSTATE_Ferrying;
            if (n&(8u<<j)) guards[j].mUnitVariable.mUnknown20|=1ll<<UNITSTATE_Moving;
        }
        if (n%13==8) {
            builder.mGuardTarget.Set(guards);
            guards[0].mGuardTarget.Set(&builder);
            guards[0].mGuards.mMembers.resize(2,&guards[1]);
            guards[0].mGuards.mMembers[1]=&guards[2];
        }
    }
    ~Driver() {
        builder.mGuardTarget.Set(nullptr);guards[0].mGuardTarget.Set(nullptr);
        output.mCommands.clear();source[0].Commands().clear();source[1].Commands().clear();
        actor.mCommandQueue=nullptr;actor.mUnitMotion=builder.mUnitMotion=nullptr;
        actor.mNavigationAgent=nullptr;builder.mBuilder=guards[0].mBuilder=nullptr;
    }
    Unit* ConstructUnit(const SUnitCreationData& c) override {
        Check(c.mBlueprint==&bp && c.mArmy==&army && c.mBuilder==&builder);
        Check(!c.mData.State() && !c.mFlag24 && c.mFlag25 && c.mMode==1);
        Show(0x100+c.mFlag30);
        Show(Bits(c.mPose.position.x));Show(Bits(c.mPose.position.y));Show(Bits(c.mPose.position.z));
        return n%19==4 ? nullptr:&actor;
    }
    void New() {
        auto* c=n&1?&command:nullptr;
        auto* u=n&2?guards:nullptr;
        task=static_cast<CFactoryBuildTask*>(factory.FactoryBuild(parent,bp,c,u));
        Check(task->mBlueprint==&bp && task->mBuild.mMode=="FactoryBuild" && task->mParent==&parent);
        Check(task->mCommand.Get()==c && task->mHadCommand==bool(c) && task->mAssistFactory.Get()==u);
        Check(task->mUnit==&builder && task->mSim==&sim && task->mResultOut==&parent.mResult);
    }
    int Execute(U tick) {
        if (tick==1 && n%13==1) task->mCommand.Set(nullptr);
        if (task->mUnknown24==2 && n%11==6) task->mResult=AIRESULT_Fail;
        if (tick%4==3) builder.mUnitVariable.mUnknown20|=1ll<<UNITSTATE_Busy;
        else builder.mUnitVariable.mUnknown20&=~(1ll<<UNITSTATE_Busy);
        builder.mUnitVariable.mFlags68[3]=(tick==0 && (n&2));
        builder.mUnitVariable.mFlags68[5]=(tick==1 && (n&8));
        actor.mVariable.mUnknown115=tick==2 && n%11==5;
        return task->Execute();
    }
    void Forward() { task->Forward(actor,n&1); }
    void Drop() { delete task;task=nullptr; }
    void Inspect() {
        if (task) { Show(task->mUnknown24);Show(task->mBuild.mTarget.Get()==&actor); }
        Show(parent.mResult);Show(command.mUnknown14B);
        Show(U(actor.GetAttributes().mFireState));Show(actor.mVariable.mUnknown116);
        Show(agent.mSteering.mFlags80);Show(output.mCommands.size());
        for (auto& cmd:output.mCommands) Show(cmd.Get()->mConstant.mId);
        State();
    }
};
} // namespace factorybuild
int main(int argc,char** argv) {
    return factorybuild::Cases<factorybuild::Driver>(argc,argv);
}
