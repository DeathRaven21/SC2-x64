#include "transportser_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/Unit.h"
#include "../src/moho/AiTransportImpl.h"
#include "../src/moho/AiTransportReflect.h"
#include "../src/moho/ArchiveFields.h"

namespace transportser {
using namespace Moho;
using namespace gpg;
using Transport=CAiTransportImpl;

struct Native {
    Unit actors[count];
    IFormationInstance formation;
    RType* type;
    Native() {
        TRANSPORT_RegisterReflection();
        TRANSPORT_RegisterReflection();
        SER_RunHelpers();
        type=bptest::Describe<Transport>();
        Check(type->mSerLoadConstruct!=nullptr);
    }
    std::unique_ptr<Transport> Make() {
        SerConstructResult result;
        type->mSerLoadConstruct(nullptr,0,nullptr,&result);
        Check(result.mType==type && result.mState==kTrackUnowned && result.mLoadFields);
        auto* p=static_cast<Transport*>(result.mObj);
        Check(p && !p->mUnit && !p->LinkedUnit() && !p->WaitingFormation() && p->mBones.empty());
        return std::unique_ptr<Transport>(p);
    }
    static void Finish(Transport& t) {
        t.SetLinkedUnit(nullptr);
        t.ClearWaiting();
        t.mStored.mMembers.ResetStorage();
    }
    void Register(WriteArchive& a) {
        for (auto& actor:actors) a.PreRegisterOwned(REF_MakeDynamic(&actor));
        a.PreRegisterOwned(REF_MakeDynamic(&formation));
    }
    void Register(ReadArchive& a) {
        for (auto& actor:actors) a.PreRegister(REF_MakeDynamic(&actor));
        a.PreRegister(REF_MakeDynamic(&formation));
    }
    template<class T> static void Field(bool read,T& target,T value) {
        if (read) Check(target==value);
        else target=value;
    }
    static void Points(Transport::Bones& v,Sample s,U list,bool read) {
        if (!read) v.resize(s.PointCount(list));
        Check(v.size()==s.PointCount(list));
        for (U j=0;j<v.size();++j) {
            auto d=s.At(list,j);
            Field(read,v[j].index,int(d.Point()));
            Field(read,v[j].position.x,d.Value(0));
            Field(read,v[j].position.y,d.Value(1));
            Field(read,v[j].position.z,d.Value(2));
            Field(read,v[j].value,d.Value(3));
        }
    }
    Unit* Actor(U index) { return index?actors+index-1:nullptr; }
    void State(Transport& t,Sample s,bool read) {
        Field(read,t.mUnit,Actor(s.Unit()));
        if (!read) t.SetLinkedUnit(Actor(s.Link()));
        Check(t.LinkedUnit()==Actor(s.Link()));
        Field(read,t.mStaging,s.Flag(0));
        Field(read,t.mTeleporter,s.Flag(1));
        Field(read,t.mTerminus,s.Flag(2));
        Field(read,t.mMode,s.Number(0));
        Field(read,t.mLandingIndex,unsigned(s.Number(1)));
        Field(read,t.mLaunchIndex,unsigned(s.Number(2)));
        Field(read,t.mPickupDelay,s.Number(3));
        Field(read,t.mUsed,s.Number(4));
        Field(read,t.mReserved,s.Number(5));
        Field(read,t.mSlots,s.Number(6));
        UnitSet* sets[]{&t.mWaiting,&t.mStored,&t.mPickup,&t.mPending};
        for (U k=0;k<4;++k) {
            auto& members=sets[k]->mMembers;
            if (!read) members.resize(s.Slots(k),nullptr);
            Check(members.size()==s.Slots(k));
            for (U j=0;j<members.size();++j) Field<Entity*>(read,members[j],actors+s.Cargo(k,j));
        }
        if (!read) t.mAttached.resize(s.ReservationCount());
        Check(t.mAttached.size()==s.ReservationCount());
        for (U j=0;j<t.mAttached.size();++j) {
            auto d=s.At(0,j);
            auto& r=t.mAttached[j];
            Field(read,r.index,int(d.Index()));
            Field(read,r.childBone,int(d.Child()));
            if (!read) r.unit.Set(Actor(s.Reservation(j)));
            Check(r.unit.Get()==Actor(s.Reservation(j)));
        }
        Field(read,t.mLoadCenter.x,s.F(0));
        Field(read,t.mLoadCenter.z,s.F(1));
        auto& q=t.mLoadPose.rotation;
        Field(read,q.w,s.F(2));
        Field(read,q.x,s.F(3));
        Field(read,q.y,s.F(4));
        Field(read,q.z,s.F(5));
        auto& p=t.mLoadPose.position;
        Field(read,p.x,s.F(6));
        Field(read,p.y,s.F(7));
        Field(read,p.z,s.F(8));
        Field(read,t.mPendingActive,s.Flag(3));
        Field(read,t.mBorrowedFormation,s.Flag(4)?&formation:nullptr);
        Check(t.WaitingFormation()==t.mBorrowedFormation && !t.mWaitingFormation);
        Field(read,t.mLoadHeading.x,s.F(9));
        Field(read,t.mLoadHeading.y,s.F(10));
        Field(read,t.mLoadHeading.z,s.F(11));
        for (U j=1;j<=s.i%4;++j) {
            auto key=entityser::Name(j);
            Points(read?t.mBones.at(key):t.mBones[key],s,2+j,read);
        }
        Check(t.mBones.size()==s.i%4);
        Points(t.mLanding,s,1,read);
        Points(t.mLaunching,s,2,read);
    }
    void Save(FILE* file,U i) {
        Sample s{i};
        std::unique_ptr<IAiTransport> object=Make();
        auto& t=static_cast<Transport&>(*object);
        State(t,s,false);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        Register(a);
        if (!s.Mode()) archive_fields::TransferOwned(a,object);
        else if (s.Mode()==1) archive_fields::Field(a,t);
        else type->mSerSave(&a,&t,0,nullptr);
        archive_fields::TransferUnowned(a,t.WaitingFormation());
        Finish(t);
    }
    void Load(FILE* file,U i) {
        Sample s{i};
        std::unique_ptr<IAiTransport> object;
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        Register(a);
        if (!s.Mode()) archive_fields::TransferOwned(a,object);
        else {
            object=Make();
            auto& target=static_cast<Transport&>(*object);
            target.mWaitingFormation=std::make_unique<IFormationInstance>();
            if (s.Mode()==1) archive_fields::Field(a,target);
            else type->mSerLoad(&a,&target,0,nullptr);
        }
        auto* t=dynamic_cast<Transport*>(object.get());
        IFormationInstance* link=nullptr;
        archive_fields::TransferUnowned(a,link);
        Check(t && link==t->WaitingFormation());
        State(*t,s,true);
        Finish(*t);
    }
};
} // namespace transportser
int main(int argc,char** argv) {
    return entityser::Run<transportser::Native>(argc>1?std::atoi(argv[1]):512);
}
