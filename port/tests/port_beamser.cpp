#include "beamser_fixture.h"
#include "../src/moho/CollisionBeam.h"
#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/UnitWeapon.h"
#include "../src/moho/RWeakPtrType.h"
#include "gpg/Archive.h"

namespace beamser {
using namespace Moho;
using namespace gpg;
struct Army final : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
using Channel=ManyToOneBroadcaster<ECollisionBeamEvent>;
struct Native {
    SpatialDB grid{32,32};
    STIMap terrain{32,32};
    BitArray2D mask{32,32};
    BuildOccupancy map{terrain,mask,mask,&grid};
    Sim sim;
    Army army;
    IEffect effect;
    UnitWeapon weapon;
    CAcquireTargetTask receiver;
    Native() {
        BEAM_RegisterArchive();
        BEAM_RegisterArchive();
        SER_RunHelpers();
        RTYPE_Register(&typeid(Army),RTYPE_Of<SimArmy>());
        sim.mOccupancy=&map;
        Check(!std::strcmp(RTYPE_Of<CollisionBeam>()->GetName(),"CollisionBeamEntity"));
        Check(!std::strcmp(RTYPE_Of<WeakPtr<IEffect>>()->GetName(),"WeakPtr<IEffect>"));
        Check(RTYPE_Of<CollisionBeam>()->mSerSave && RTYPE_Of<CollisionBeam>()->mSerLoad);
    }
    void Fill(CollisionBeam& b,const Data& d) {
        Check(!b.mInterval && !b.mLength && !b.mUnknown2D0 && !b.mEnabled && !b.mMonitoring &&
              !b.mTicks && b.mHitsPerCheck==1 && !b.mSpread && !b.mWeapon.Get() && !b.mEmitter.Get());
        b.mConstant.mEntity.value=d.Id();
        b.mUnknown1D8=1;
        if (d.Listen()) b.Set(&receiver);
        b.mUnknown2D0=Scalar(d.i);
        b.mInterval=d.Number(1);
        b.mLength=Scalar(d.i+7);
        if (d.Effect()) b.mEmitter.Set(&effect);
        if (d.Weapon()) b.mWeapon.Set(&weapon);
        b.mTicks=d.Number(2);
        b.mHitsPerCheck=d.Number(3);
        b.mSpread=d.Number(4);
        b.mEnabled=d.Enabled();
        b.mMonitoring=d.Monitor();
    }
    void Verify(CollisionBeam& b,const Data& d) {
        Check(CollisionBeam::InstanceCount()==1 && b.mSim==&sim && b.mConstant.mEntity.value==d.Id());
        Check(b.GetClass()==RTYPE_Of<CollisionBeam>() && b.Channel::Get()==(d.Listen()?&receiver:nullptr));
        Check(b.mUnknown2D0==Scalar(d.i) && b.mInterval==d.Number(1) && b.mLength==Scalar(d.i+7));
        Check(b.mEmitter.Get()==(d.Effect()?&effect:nullptr) && b.mWeapon.Get()==(d.Weapon()?&weapon:nullptr));
        Check(b.mEnabled==d.Enabled() && b.mMonitoring==d.Monitor());
        Check(b.mTicks==d.Number(2) && b.mHitsPerCheck==d.Number(3) && b.mSpread==d.Number(4));
        auto* weak=RTYPE_Of<WeakPtr<IEffect>>();
        auto* index=weak->IsIndexed();
        Check(index && index==weak->IsPointer() && index->GetCount(&b.mEmitter)==int(d.Effect()));
        auto target=index->SubscriptIndex(&b.mEmitter,0);
        Check(target.mObj==b.mEmitter.Get() && target.mType==RTYPE_Of<IEffect>());
        d.Lexical(weak->GetLexical({&b.mEmitter,weak}));
        Channel other;
        {
            Channel first;
            first.Set(&receiver);
            other.Set(&receiver);
        }
        Check(other.Get()==&receiver && b.Channel::Get()==(d.Listen()?&receiver:nullptr));
    }
    static void Extras(WriteArchive& a,CollisionBeam& b) {
        RRef owner{};
        RWeakPtrType<Channel::Recipient>::WriteTarget(&a,b.Channel::Get(),&owner);
        RWeakPtrType<IEffect>::WriteTarget(&a,b.mEmitter.Get(),&owner);
    }
    static void Extras(ReadArchive& a,CollisionBeam& b) {
        RRef owner{};
        Check(RWeakPtrType<Channel::Recipient>::ReadTarget(&a,&owner)==b.Channel::Get());
        Check(RWeakPtrType<IEffect>::ReadTarget(&a,&owner)==b.mEmitter.Get());
    }
    void Save(FILE* f,U i) {
        Data d{i};
        CollisionBeam s(sim);
        Fill(s,d);
        Verify(s,d);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegisterOwned(REF_MakeDynamic(&sim));
        a.PreRegisterOwned(REF_MakeDynamic<SimArmy>(&army));
        a.PreRegisterOwned(REF_MakeDynamic(&effect));
        a.PreRegisterOwned(REF_MakeDynamic(&receiver));
        a.PreRegisterOwned(REF_MakeDynamic(&weapon));
        auto ref=REF_MakeDynamic(&s);
        RRef owner{};
        if (i%3==1) a.WritePointer(ref,kTrackOwned,&owner);
        else {
            SerSaveConstructResult result;
            ref.mType->mSerSaveConstructArgs(&a,&s,d.Version(),&owner,&result);
            Check(result.mState==kTrackUnowned && result.mSaveFields);
            a.PreRegisterOwned(ref);
            ref.mType->mSerSave(&a,&s,d.Version(),&owner);
            Extras(a,s);
        }
    }
    void Load(FILE* f,U i) {
        Data d{i};
        Check(!CollisionBeam::InstanceCount());
        {
            std::unique_ptr<CollisionBeam> beam;
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            a.PreRegister(REF_MakeDynamic(&sim));
            a.PreRegister(REF_MakeDynamic<SimArmy>(&army));
            a.PreRegister(REF_MakeDynamic(&effect));
            a.PreRegister(REF_MakeDynamic(&receiver));
            a.PreRegister(REF_MakeDynamic(&weapon));
            auto* type=RTYPE_Of<CollisionBeam>();
            RRef owner{};
            if (i%3==1) {
                auto* info=a.ReadPointer(&owner);
                Check(info->mObj && info->mType==type);
                info->mState=kTrackOwned;
                beam.reset(static_cast<CollisionBeam*>(info->mObj));
            } else {
                SerConstructResult result;
                type->mSerLoadConstruct(&a,d.Version(),&owner,&result);
                Check(result.mObj && result.mType==type && result.mState==kTrackUnowned && result.mLoadFields);
                beam.reset(static_cast<CollisionBeam*>(result.mObj));
                a.PreRegister(REF_MakeDynamic(beam.get()));
                type->mSerLoad(&a,beam.get(),d.Version(),&owner);
                Verify(*beam,d);
                Extras(a,*beam);
            }
            Verify(*beam,d);
        }
        Check(!CollisionBeam::InstanceCount());
    }
};
} // namespace beamser
int main(int argc,char** argv) {
    return entityser::Run<beamser::Native>(argc>1?std::atoi(argv[1]):512);
}
