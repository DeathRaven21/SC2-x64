#include "../src/moho/AniActorReflect.h"
#include "../src/moho/BuilderArm.h"
#include "../src/moho/Sim.h"
#include "../src/moho/Unit.h"
#include "blueprint_types.h"
#include "armser_fixture.h"

namespace armser {
using namespace Moho;
using namespace gpg;
struct Native {
    Unit unit;
    Sim sim;
    RType *actorType,*armType,*baseType;
    Native() {
        ANIACTOR_RegisterReflection();
        ANIACTOR_RegisterReflection();
        SER_RunHelpers();
        actorType=bptest::Describe<CAniActor>();
        baseType=bptest::Describe<IAniManipulator>();
        armType=bptest::Describe<CBuilderArmManipulator>();
        Check(baseType->mSerSave && baseType->mSerLoad && armType->mSerSave && armType->mSerLoad);
    }
    IAniManipulator* NewArm(CAniActor& actor,Sample s,U i) {
        auto* m=new CBuilderArmManipulator;
        m->mController=&actor;
        m->mSim=s.Bit(i,0)?&sim:nullptr;
        m->mEnabled=s.Bit(i,1);
        m->mSet=s.Bit(i,2);
        m->mPriority=s.Priority(i);
        for (U j=0;j<s.Bones(i);++j) {
            auto both=s.Data(i,j);
            SAniManipBinding record{s.Index(i,j),static_cast<unsigned short>(both),short(both>>16)};
            m->mBones.InsertRange(m->mBones.end(),&record,&record+1);
        }
        m->mUnit.Set(s.Bit(i,3)?&unit:nullptr);
        m->mYaw=s.Angle(i,0);m->mPitch=s.Angle(i,1);
        m->mYawCenter=s.Angle(i,2);m->mYawRange=s.Angle(i,3);m->mYawStep=s.Angle(i,4);
        m->mPitchCenter=s.Angle(i,5);m->mPitchRange=s.Angle(i,6);m->mPitchStep=s.Angle(i,7);
        m->mAimBone=s.Aim(i);
        m->mTracking=s.Bit(i,4);m->mReady=s.Bit(i,5);
        m->mLink.MoveToTailOf(&actor.mManipulators);
        return m;
    }
    template<class A> void Extra(A& a,IAniManipulator* m,Sample s) {
        RRef owner{};
        if (s.k%6<4) {
            auto* t=s.k%6<2 ? armType:baseType;
            if constexpr (std::is_same_v<A,BinaryReadArchive>) t->mSerLoad(&a,m,0,&owner);
            else t->mSerSave(&a,m,0,&owner);
        } else {
            auto* event=RTYPE_Of<CScriptEvent>();
            auto* binding=RTYPE_Of<fastvector<SAniManipBinding>>();
            if constexpr (std::is_same_v<A,BinaryReadArchive>) {
                a.Read(event,static_cast<CScriptEvent*>(m),&owner);
                a.Read(binding,&m->mBones,&owner);
            } else {
                a.Write(event,static_cast<CScriptEvent*>(m),&owner);
                a.Write(binding,&m->mBones,&owner);
            }
        }
    }
    void Save(FILE* file,actorser::Sample row) {
        Sample s(row);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        a.PreRegisterOwned(REF_MakeDynamic(&unit));
        a.PreRegisterOwned(REF_MakeDynamic(&sim));
        CAniActor actor;
        IAniManipulator* arms[5]{};
        for (U i=0;i<s.Count();++i) arms[i]=NewArm(actor,s,i);
        RRef owner{};
        if (!s.mode) a.WritePointer(REF_MakeDynamic(&actor),kTrackOwned,&owner);
        else {
            a.PreRegisterOwned(REF_MakeDynamic(&actor));
            if (s.mode==1) a.Write(actorType,&actor,nullptr);
            else {
                for (U i=0;i<s.Count();++i)
                    a.WritePointer(REF_MakeDynamic(arms[i]),kTrackOwned,&owner);
                a.WritePointer(RPointerType<IAniManipulator>::MakeRef(nullptr),kTrackOwned,&owner);
            }
        }
        for (U i=0;i<s.Count();++i) a.WritePointer(REF_MakeDynamic(arms[i]),kTrackUnowned,&owner);
        Extra(a,arms[0],s);
    }
    void Load(FILE* file,actorser::Sample row) {
        Sample s(row);
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        a.PreRegister(REF_MakeDynamic(&unit));
        a.PreRegister(REF_MakeDynamic(&sim));
        RRef owner{};
        if (!s.mode) {
            auto* info=a.ReadPointer(&owner);
            Check(info->mType==actorType);
            unit.mActor.reset(static_cast<CAniActor*>(info->mObj));
            info->mState=kTrackOwned;
        } else {
            unit.mActor=std::make_unique<CAniActor>();
            a.PreRegister(REF_MakeDynamic(unit.mActor.get()));
            if (s.mode==1) a.Read(actorType,unit.mActor.get(),nullptr);
            else for (;;) {
                auto* info=a.ReadPointer(&owner);
                if (!info->mObj) break;
                auto* m=static_cast<IAniManipulator*>(REF_UpcastStatic({info->mObj,info->mType},baseType).mObj);
                info->mState=kTrackOwned;
                m->mLink.MoveToTailOf(&unit.mActor->mManipulators);
            }
        }
        auto* head=&unit.mActor->mManipulators;
        auto* next=head->mNext;
        for (U i=0;i<s.Count();++i) {
            auto* info=a.ReadPointer(&owner);
            auto* m=static_cast<CBuilderArmManipulator*>(info->mObj);
            Check(&m->mLink==next && info->mType==armType && info->mState==kTrackOwned);
            Check(m->mController==unit.mActor.get() && m->mSim==(s.Bit(i,0)?&sim:nullptr));
            Check(m->mUnit.Get()==(s.Bit(i,3)?&unit:nullptr));
            Check(m->mBones.size()==s.Bones(i));
            for (U j=0;j<s.Bones(i);++j) {
                auto v=m->mBones[j];
                Check(v.index==s.Index(i,j) && (v.flags|(U(v.extra)<<16))==s.Data(i,j));
            }
            Check(m->mYaw==s.Angle(i,0) && m->mPitch==s.Angle(i,1));
            Check(m->mYawCenter==s.Angle(i,2) && m->mYawRange==s.Angle(i,3) && m->mYawStep==s.Angle(i,4));
            Check(m->mPitchCenter==s.Angle(i,5) && m->mPitchRange==s.Angle(i,6) && m->mPitchStep==s.Angle(i,7));
            Check(m->mPriority==s.Priority(i) && m->mAimBone==s.Aim(i));
            Check(m->mTracking==s.Bit(i,4) && m->mReady==s.Bit(i,5));
            Emit(m->mSet);Emit(m->mEnabled);Emit(m->mPriority);
            next=next->mNext;
        }
        Check(next==head);
        Extra(a,static_cast<IAniManipulator::Link*>(head->mNext)->owner,s);
        unit.mActor.reset();
        Check(CScriptEvent::InstanceCount()==0);
    }
};
} // namespace armser
int main(int argc,char** argv) { return actorser::Cases<armser::Native>(argc,argv,"armser64.tmp"); }
