#include "transportrecords_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/Unit.h"
#include "../src/moho/AiTransportImpl.h"
#include "../src/moho/AiTransportRecords.h"
#include "../src/moho/ArchiveFields.h"

namespace transportrecords {
using namespace Moho;
using namespace gpg;
using Attachment=CAiTransportImpl::Attachment;
using Bone=CAiTransportImpl::Bone;
struct Native {
    Unit actors[count];
    Native() {
        TRANSPORT_RegisterRecords();
        TRANSPORT_RegisterRecords();
        SER_RunHelpers();
        bptest::Describe<Attachment>();
        bptest::Describe<Bone>();
        bptest::Describe<STransportPickUpInfo>();
    }
    Unit* Link(Data d) { return d.Link()?actors+d.Link()-1:nullptr; }
    static VTransform Pose(Data d) {
        return {{d.Value(2),d.Value(3),d.Value(4),d.Value(5)},{d.Value(6),d.Value(7),d.Value(8)}};
    }
    void Save(FILE* file,U i) {
        Data d{i};
        Attachment r;
        Check(!r.index && !r.childBone && !r.unit.Get());
        r.index=int(d.Index());
        r.childBone=int(d.Child());
        r.unit.Set(Link(d));
        Bone point{int(d.Point()),{d.Value(9),d.Value(10),d.Value(11)}};
        Check(!point.value);
        point.value=d.Value(12);
        STransportPickUpInfo p;
        Check(!p.mPendingActive && !p.mLoadPose.rotation.w && p.mPending.mMembers.empty());
        p.mLoadCenter={d.Value(0),d.Value(1)};
        p.mLoadPose=Pose(d);
        p.mPending.mMembers.resize(d.Pending(),nullptr);
        for (U j=0;j<d.Pending();++j) p.mPending.mMembers[j]=actors+d.Member(j);
        p.mPendingActive=d.Active();
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (auto& actor:actors) a.PreRegisterOwned(REF_MakeDynamic(&actor));
        archive_fields::Field(a,r);
        archive_fields::Field(a,point);
        archive_fields::Field(a,p);
    }
    void Load(FILE* file,U i) {
        Data d{i};
        Attachment r;
        Bone point;
        STransportPickUpInfo p;
        r.unit.Set(actors+d.Link()%count);
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (auto& actor:actors) a.PreRegister(REF_MakeDynamic(&actor));
        archive_fields::Field(a,r);
        archive_fields::Field(a,point);
        archive_fields::Field(a,p);
        Check(U(r.index)==d.Index() && U(r.childBone)==d.Child() && r.unit.Get()==Link(d));
        Check(U(point.index)==d.Point() && point.position.x==d.Value(9) && point.position.y==d.Value(10));
        Check(point.position.z==d.Value(11) && point.value==d.Value(12));
        Check(p.mLoadCenter.x==d.Value(0) && p.mLoadCenter.z==d.Value(1));
        const auto& q=p.mLoadPose.rotation;
        const auto& v=p.mLoadPose.position;
        Check(q.w==d.Value(2) && q.x==d.Value(3) && q.y==d.Value(4) && q.z==d.Value(5));
        Check(v.x==d.Value(6) && v.y==d.Value(7) && v.z==d.Value(8));
        Check(p.mPendingActive==d.Active() && p.mPending.mMembers.size()==d.Pending());
        for (U j=0;j<d.Pending();++j) Check(p.mPending.mMembers[j]==actors+d.Member(j));
    }
};
} // namespace transportrecords
int main(int argc,char** argv) {
    return entityser::Run<transportrecords::Native>(argc>1?std::atoi(argv[1]):1024);
}
