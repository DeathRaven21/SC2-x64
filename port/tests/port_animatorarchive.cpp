#include "animarchive_native.h"
#include "animatorarchive_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/AnimationManipulator.h"
#include "../src/moho/AnimBlueprint.h"
#include "../src/moho/AniActor.h"
#include "../src/moho/ArchiveFields.h"
#include "../src/moho/Sim.h"
#include "../src/moho/Unit.h"

namespace animatorarchive {
using namespace Moho;
using namespace gpg;
using Player=CAnimationManipulator;

struct Native : animarchive::NativeRegistry {
    Unit unit;
    Sim sim;
    RAnimEventsBlueprint events;
    RType* playerType;
    Native() {
        ANIMATOR_RegisterArchive();
        ANIMATOR_RegisterArchive();
        SER_RunHelpers();
        playerType=bptest::Describe<Player>();
        Check(playerType->mSerLoadConstruct && playerType->mSerSave && playerType->mSerLoad);
        auto ref=Construct();
        ref.Delete();
    }
    RRef Construct() {
        SerConstructResult result;
        playerType->mSerLoadConstruct(nullptr,0,nullptr,&result);
        Check(result.mState==kTrackUnowned && result.mType==playerType);
        auto* p=static_cast<Player*>(result.mObj);
        Check(p && !p->mController && !p->mUnit.Get() && p->mControlId==-1 && p->mNextEvent==-1);
        CScriptObject& script=*p;
        auto ref=script.GetDerivedObjectRef();
        Check(script.GetClass()==playerType && ref.mObj==p && ref.mType==playerType);
        return {p,playerType};
    }
    template<class A> void Bind(A& a) {
        for (auto ref:{REF_MakeDynamic(&unit),REF_MakeDynamic(&sim),REF_Make(&events)}) {
            if constexpr (std::is_same_v<A,BinaryReadArchive>) a.PreRegister(ref);
            else a.PreRegisterOwned(ref);
        }
    }
    template<class A> void Extra(A& a,Player& m) {
        archive_fields::Field(a,m.mBoneMask);
        auto* bp=const_cast<RAnimEventsBlueprint*>(m.mEvents);
        if constexpr (std::is_same_v<A,BinaryReadArchive>) bp=nullptr;
        archive_fields::TransferUnowned(a,bp);
        auto ref=REF_MakeDynamic(bp);
        Check(bp==m.mEvents && ref.mObj==bp && ref.mType==RTYPE_Of<RAnimEventsBlueprint>());
    }
    void Fields(Player& p,Sample s,U i,bool reading) {
        auto slot=[&](auto& item,auto value) {
            if (reading) Check(item==value);
            else item=value;
        };
        slot(p.mSim,s.Bit(i,0)?&sim:nullptr);
        slot(p.mEnabled,s.Bit(i,1));
        slot(p.mSet,s.Bit(i,2));
        slot(p.mPriority,s.Priority(i));
        auto* builder=s.Bit(i,3) ? &unit:nullptr;
        if (reading) Check(p.mUnit.Get()==builder);
        else p.mUnit.Set(builder);
        if (reading) Check(p.mBoneMask.size()==s.MaskSize(i));
        else p.mBoneMask.resize(s.MaskSize(i));
        for (U k=0;k<s.MaskSize(i);++k) {
            if (reading) Check(p.mBoneMask[k]==s.Mask(i,k));
            else p.mBoneMask[k]=s.Mask(i,k);
        }
        U n=0;
        for (float* field:{&p.mRate,&p.mTime,&p.mFrame,&p.mPreviousTime}) slot(*field,s.Angle(i,n++));
        for (bool* field:{&p.mLooping,&p.mFrameChanged,&p.mPaused,&p.mFlagCB,&p.mFlagCC,
                          &p.mByDirection,&p.mBySpeed,&p.mEnded}) slot(*field,s.Bit(i,n++));
        slot(p.mControlId,s.Control(i));
        slot(p.mNextEvent,s.Next(i));
        slot(p.mSerial,s.Serial(i));
        slot(p.mEvents,s.Events(i)?&events:nullptr);
    }
    void Save(FILE* file,actorser::Sample row) {
        Sample s(row);
        anires::sequence=s.k;
        animtest::Generate(s.k);
        BinaryWriteArchive a(animarchive::File(file));
        ResourceArchiveContext context(a,files);
        Bind(a);
        CAniActor actor;
        std::shared_ptr<RScaResource> clip;
        if (s.Clip()) clip=LoadClip();
        Player* nodes[2]{};
        for (U i=0;i<2;++i) {
            auto* p=nodes[i]=static_cast<Player*>(Construct().mObj);
            p->mController=&actor;
            p->mAnimation=clip;
            p->mFading={123,456};
            p->mName="runtime animation name";
            Fields(*p,s,i,false);
            p->mLink.MoveToTailOf(&actor.mManipulators);
        }
        if (!s.mode) {
            RRef owner{};
            a.WritePointer(REF_MakeDynamic(&actor),kTrackOwned,&owner);
        } else {
            a.PreRegisterOwned(REF_MakeDynamic(&actor));
            if (s.mode==1) archive_fields::Field(a,actor);
            else for (auto* p:nodes) playerType->mSerSave(&a,p,0,nullptr);
        }
        Extra(a,*nodes[0]);
    }
    void Load(FILE* file,actorser::Sample row) {
        Sample s(row);
        anires::sequence=s.k;
        animtest::Generate(s.k);
        BinaryReadArchive a(animarchive::File(file));
        ResourceArchiveContext context(a,manager);
        Bind(a);
        std::unique_ptr<CAniActor> actor;
        if (!s.mode) archive_fields::TransferOwned(a,actor);
        else {
            actor=std::make_unique<CAniActor>();
            a.PreRegister(REF_MakeDynamic(actor.get()));
            if (s.mode==1) archive_fields::Field(a,*actor);
            else for (U i=0;i<2;++i) {
                auto* p=static_cast<Player*>(Construct().mObj);
                p->mBoneMask.assign(63,true);
                p->mFading={789};
                p->mName="old";
                playerType->mSerLoad(&a,p,0,nullptr);
                p->mLink.MoveToTailOf(&actor->mManipulators);
            }
        }
        auto* head=&actor->mManipulators;
        auto* node=head->mNext;
        Player* first=nullptr;
        for (U i=0;i<2;++i) {
            Check(node!=head);
            auto* p=dynamic_cast<Player*>(static_cast<IAniManipulator::Link*>(node)->owner);
            Check(p && p->mController==actor.get() && bool(p->mAnimation)==s.Clip());
            Check(p->mName==(s.mode<2?"":"old") && p->mFading.size()==unsigned(s.mode>=2));
            if (!i) first=p;
            else Check(first->mAnimation==p->mAnimation && !first->mAnimation.owner_before(p->mAnimation) &&
                       !p->mAnimation.owner_before(first->mAnimation));
            Fields(*p,s,i,true);
            node=node->mNext;
        }
        Check(node==head);
        Extra(a,*first);
        actor.reset();
        Check(!unit.IUnit::mWeakHead && std::fgetc(file)==EOF);
    }
};
} // namespace animatorarchive

int main(int argc,char** argv) {
    return actorser::Cases<animatorarchive::Native>(argc,argv,"animatorarchive64.tmp");
}
