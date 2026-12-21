#include "../src/moho/AnimationManipulator.h"
#include "../src/moho/AniActor.h"
#include "../src/moho/AniPose.h"
#include "../src/moho/AnimControl.h"
#include "../src/moho/LuaFactory.h"
#include "../src/moho/AnimBlueprint.h"
#include "../src/moho/ScaResource.h"
#include "../src/moho/ScmResource.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/AnimTree.h"
#include "../src/moho/UnitAnimationMap.h"
#include "../src/moho/RandomStream.h"
#include "animplayer_fixture.h"
extern "C" {
#include <lua.h>
}

namespace animplayer {
using namespace Moho;
struct Native {
    static void Setup() {
        SCA_RegisterReflection();
        CAnimationManipulator empty;
        Check(empty.mControlId==-1 && !empty.mRate && !empty.mFrame && !empty.mTime &&
              empty.mNextEvent==-1 && empty.mSerial==-1);
    }
    static void Done() { AnimControl::ClearBoneCache(); }
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    } spec;
    ScriptState vm;
    Sim sim;
    RUnitBlueprint bp{"fixture",&spec};
    std::shared_ptr<RScaResource> clip=std::make_shared<RScaResource>();
    Unit unit{&sim};
    std::unique_ptr<CAnimationManipulator> player;
    RAnimEventBlueprint event[6];
    RAnimEventsBlueprint events;
    void Alternate(U k) {
        auto* target=k&1?&unit:nullptr;
        auto* state=k&2?vm.Get():nullptr;
        auto* p=new CAnimationManipulator(target,*unit.mActor,state);
        Check(p->mController==unit.mActor.get() && !p->mSim && p->mEnabled);
        Check(p->mUnit.Get()==target && !unit.mActor->mManipulators.Empty());
        Check(p->mControlId==-1 && p->mRate==1 && p->mFrame==-1);
        Emit(p->mBoneMask.size());Emit(bool(p->Holder().State()));Emit(bool(p->Table().State()));
        for (U i=0;i<p->mBoneMask.size();++i) {
            Check(p->mBoneMask[i]);
            p->SetBoneEnabled(i,(i+k)%2);
            Emit(p->mBoneMask[i]);
        }
        delete static_cast<CScriptObject*>(p);
        Check(unit.mActor->mManipulators.Empty() && !unit.IUnit::mWeakHead);
        CAnimationManipulator probe;
        probe.mBoneMask.resize(143);
        for (U i=0;i<161;++i) probe.SetBoneEnabled((i*37+k)%143,((i+k)/3)%2);
        U words[5]{};
        for (U i=0;i<143;++i) if (probe.mBoneMask[i]) words[i/32]|=1u<<(i%32);
        for (auto word:words) Emit(word);
        Check(LuaRefMetatable(vm.Get()).State()==vm.Get());
    }
    explicit Native(U k) {
        auto mesh=RScmResource::Create("unit.scm",gpg::CopyMemBuffer(scmtest::file.data(),U(scmtest::file.size())));
        Check(mesh && clip->Load("clip.sca",gpg::CopyMemBuffer(scatest::file.data(),U(scatest::file.size()))));
        auto pose=std::make_shared<CAniPose>(1,mesh);
        unit.mActor=std::make_unique<CAniActor>(pose,CAniActor::Pose{});
        auto* state=sim.mLua=vm.Get();
        CScriptObject::Register(state);
        Check(!vm.Run(script,"@fixture"));
        lua_getglobal(state,"unit");
        Check(unit.CScriptObject::Attach(LuaObject(state,-1)));
        lua_settop(state,0);
        unit.mConstant.mBlueprint=&bp;
        bp.mPhysics.mMaxSpeed=float(3+k%5);
        unit.mVariable.mTransform28.rotation={1,0,0,0};
        unit.mVariable.mTransform44.rotation={k%3?1.f:0.f,0,0,0};
        unit.mVariable.mTransform28.position={k%3?.25f:0.f,0,k&1?-.75f:1.f};
        unit.mVariable.mTransform44.position={};
        unit.mVariable.mUnknown60=2.f;
        Alternate(k);
        player=std::make_unique<CAnimationManipulator>(unit,*unit.mActor,sim);
        Check(player->mUnit.Get()==&unit && player->Last());
        Emit(player->mBoneMask.size());
        if (player->mBoneMask.size()) Emit(player->mBoneMask.front());
        auto init=[&](int i,EAnimEventCommandType type,const char* a,const char* b,int value,float time=0) {
            auto& e=event[i];e.mTime=time;e.mType=type;e.mDirection=AED_Both;
            e.mArgs.mStringArg1=a;e.mArgs.mStringArg2=b;e.mArgs.mIntArg1=value;
        };
        init(0,AECT_LuaCallback,"OnClip","start",-1);
        init(1,AECT_LuaCallback,"OnClip","timed",-1,.25f);
        init(2,AECT_PlayEffect,"spark","bone",17,.5f);
        init(3,AECT_LuaCallback,"OnClip","loop",-1,-2);
        init(4,AECT_LuaCallback,"OnClip","end",-1);
        init(5,AECT_PlaySound,"sound","",-1);
        events.mOnStart={event};
        events.mTimed={event+1,event+2,event+3};
        events.mOnEnd={event+4};
    }
    void Play(bool loop,bool speed,float blend,const char* name) {
        player->Play(loop,speed,&events,name,blend,clip);
    }
    void Loop(bool on) { player->SetLooping(on); }
    void Rate(float rate) { player->SetRate(rate); }
    void Configure(bool byDir,bool paused,bool flag) {
        player->mByDirection=byDir;player->mPaused=paused;player->mFlagCC=flag;
    }
    void Time(float v) { player->SetTime(v); }
    void Step() { player->Update(); }
    void Fraction(float value) { player->SetFraction(value); }
    void DropFirst() { auto& pose=*unit.CurrentPose();pose.RemoveControl(pose.mControls.front()->mId); }
    void Show() {
        auto& p=*player;
        Trace(p.mSet,p.mControlId,p.mFading.size(),p.mLooping+(p.mFrameChanged<<8)+(p.mPaused<<16)+(p.mFlagCB<<24),
              Bits(p.mRate),Bits(p.mTime),Bits(p.mFrame),Bits(p.mPreviousTime),p.mNextEvent,p.mSerial);
        Emit(p.mFlagCC+(p.mByDirection<<8)+(p.mBySpeed<<16)+(p.mEnded<<24));
        for (auto& c:unit.CurrentPose()->mControls)
            Control(c->mId,U(c->mMode),c->mUnknown69,Bits(c->mFade.mTarget),Bits(c->mFade.mDuration),
                    Bits(c->mTime),Bits(c->mPreviousTime),Bits(c->mRate),c->mUsePreviousTime);
        std::printf(" ");
    }
    void Fire() {
        player->Fire(event[2],42);
        player->Fire(event[1],42);
        unit.mConstant.mBlueprint=nullptr;
        player->Fire(event[5],42);
        Check(sim.mSounds.size()==1 && sim.mSounds[0].mName=="sound");
        auto& s=sim.mSounds.front();
        Emit(s.mKind);Emit(Bits(s.mPosition.x));Emit(Bits(s.mPosition.z));Emit(s.mArmy);
    }
    void Tree(U k) {
        struct Host final : ResourceFactoryHost {
            std::shared_ptr<RScaResource> sca;
            void Register(ResourceFactoryBase&) override {}
            void Unregister(ResourceFactoryBase&) override {}
            std::shared_ptr<void> Get(const char* name,ResourceWatcher*,gpg::RType*) override {
                Check(std::string(name)=="clip.sca");
                return sca;
            }
        } host;
        host.sca=clip;
        CRandomStream random(k+124);
        sim.mRandom=&random;
        UnitAnimationMap map;
        RRawAnimBlueprint raw("clip",&spec);
        raw.mScaName="clip.sca";
        raw.mEvents.mOnStart=events.mOnStart;
        raw.mEvents.mTimed=events.mTimed;
        raw.mEvents.mOnEnd=events.mOnEnd;
        raw.mPlaybackSpeed=k&16?-.75f:1.2f;
        raw.mBlendInTime=.125f;
        map.mEntries["Idle"][0]={UnitAnimationSlot::Raw,nullptr,&raw};
        RAnimTreeBlueprint b("tree",&spec);
        auto& s=b.mAnimTreeStates.emplace_back();
        s.mStateName="Idle";s.mStateID=0;
        s.mTransitions.push_back({"Loop",0});
        s.mNodeData={bool(k&1),bool(k&2),bool(k&4),bool(k&8),k%4==0?-1:int(3+k%47)};
        b.mStartStateID=0;
        CAnimTree tree;
        unit.mUnitAnimation=&tree;
        unit.mConstant.mBlueprint=&bp;
        tree.Initialize(b,player.get(),map,&host);
        Show();
        Check(tree.Dispatch("SetStartFrame",-1,"Idle",k%17));
        Check(tree.Dispatch("Loop"));
        Step();
        Show();
        Emit(random.mTwister.mIndex);
        unit.mUnitAnimation=nullptr;
        sim.mRandom=nullptr;
        player->mEvents=nullptr;
    }
    void Finish() {
        auto state=vm.Get();
        Check(!vm.Run("log=unit.log","@fixture"));
        lua_getglobal(state,"log");
        std::printf("%s",lua_tostring(state,-1));
        lua_pop(state,1);
        player.reset();
    }
};
} // namespace animplayer
int main(int argc,char** argv) { return animplayer::Cases<animplayer::Native>(argc,argv); }
