#include "../src/moho/AniActorReflect.h"
#include "../src/moho/AniActor.h"
#include "../src/moho/BuilderArm.h"
#include "blueprint_types.h"
#include "actorser_fixture.h"

namespace actorser {
using namespace Moho;
using namespace gpg;
struct Native {
    RType* type;
    Native() {
        std::vector<Vector3> joints(23);
        Check(joints.size()==23 && &joints[17]==joints.data()+17);
        ANIACTOR_RegisterReflection();
        ANIACTOR_RegisterReflection();
        SER_RunHelpers();
        type=bptest::Describe<CAniActor>();
        Check(type->mSerLoadConstruct && !type->mSerSaveConstructArgs && !type->mFuncs[0]);
    }
    CAniActor* New() {
        SerConstructResult result;
        type->mSerLoadConstruct(nullptr,0,nullptr,&result);
        Check(result.mType==type && result.mObj && result.mLoadFields && result.mState==kTrackUnowned);
        return static_cast<CAniActor*>(result.mObj);
    }
    void Save(FILE* file,const Sample& s) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        auto* actor=New();
        actor->mPose->mScale=s.Scale(0);
        actor->mPose->mBoundingRadius=s.Time(0);
        if (s.Previous()) {
            if (s.Same()) actor->mPrevious=actor->mPose;
            else {
                actor->mPrevious=std::make_shared<CAniPose>();
                actor->mPrevious->mScale=s.Scale(1);
                actor->mPrevious->mBoundingRadius=s.Time(1);
            }
        }
        if (!s.Current()) actor->mPose.reset();
        RRef owner{};
        if (!s.mode) a.WritePointer(REF_MakeDynamic(actor),kTrackOwned,&owner);
        else {
            a.PreRegisterOwned(REF_MakeDynamic(actor));
            if (s.mode==1) a.Write(type,actor,nullptr);
            else type->mSerSave(&a,actor,0,nullptr);
        }
        for (auto* slot:{&actor->mPose,&actor->mPrevious}) {
            a.WritePointer(REF_MakeDynamic(slot),kTrackUnowned,&owner);
            for (int j=0;j<3;++j) a.WritePointer(REF_MakeDynamic(slot->get()),kTrackUnowned,&owner);
        }
        for (int j=0;j<3;++j) a.WritePointer(REF_MakeDynamic(actor),kTrackUnowned,&owner);
        RRef{actor,type}.Delete();
    }
    void Load(FILE* file,const Sample& s) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        CAniActor* actor=nullptr;
        RRef owner{};
        if (!s.mode) {
            auto* info=a.ReadPointer(&owner);
            Check(info->mType==type);
            actor=static_cast<CAniActor*>(info->mObj);
            info->mState=kTrackOwned;
        } else {
            actor=New();
            a.PreRegister(REF_MakeDynamic(actor));
            if (s.mode==1) a.Read(type,actor,nullptr);
            else type->mSerLoad(&a,actor,0,nullptr);
        }
        Check(actor->mManipulators.Empty());
        Check(bool(actor->mPose)==s.Current() && bool(actor->mPrevious)==s.Previous());
        Check((actor->mPose && actor->mPrevious==actor->mPose)==s.Same());
        U i=0;
        for (auto* slot:{&actor->mPose,&actor->mPrevious}) {
            auto* p=slot->get();
            Check(a.ReadPointer(&owner)->mObj==slot);
            for (int j=0;j<3;++j) Check(a.ReadPointer(&owner)->mObj==p);
            Emit(slot->use_count());
            if (p) {
                U source=s.Same()?0:i;
                Check(p->mScale==s.Scale(source) && p->mBoundingRadius==s.Time(source));
            }
            ++i;
        }
        for (int j=0;j<3;++j) Check(a.ReadPointer(&owner)->mObj==actor);
        RRef{actor,type}.Delete();
    }
};
} // namespace actorser
int main(int argc,char** argv) { return actorser::Cases<actorser::Native>(argc,argv,"actorser64.tmp"); }
