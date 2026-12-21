#include "sti_unit_variable.h"

namespace unitvar {
using namespace unit64;

struct Native : VariableSetup {
    void Save(FILE* f,U n) {
        gpg::BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        Bind(a);
        attrs.Bind(a);
        Variable v,dest;
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            FillVariable(v,i);
            Variable copy(v);
            VerifyVariable(copy,i,false);
            dest=v;
            VerifyVariable(dest,i,false);
            if (i%5==1 || i%5==2) type->mSerSave(&a,&v,0,nullptr);
            else a.Write(type,&v,nullptr);
            a.Write(gpg::RTYPE_Of<EJobType>(),&v.mJob,nullptr);
            a.Write(gpg::RTYPE_Of<SEconValue>(),&v.mEconomy[0],nullptr);
            a.Write(gpg::RTYPE_Of<ERuleBPUnitMovementType>(),&v.mMovement,nullptr);
            a.Write(gpg::RTYPE_Of<EPathMoveType>(),&v.mPathMove,nullptr);
            a.WriteInt64(v.mUnknown20);
            gpg::SER_WriteShared(a,v.mPoses[0]);
        }
    }
    void Read(gpg::BinaryReadArchive& a,U n) {
        Bind(a);
        attrs.Bind(a);
        Variable v,dest;
        Pose extra;
        Local(v,13);
        v.mFlags68[4]=false;
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            if (i%5==1 || i%5==2) type->mSerLoad(&a,&v,0,nullptr);
            else a.Read(type,&v,nullptr);
            VerifyVariable(v,i,true);
            Variable copy(v);
            dest=v;
            VerifyVariable(copy,i,true);
            VerifyVariable(dest,i,true);

            EJobType job{};
            SEconValue value{};
            ERuleBPUnitMovementType move{};
            EPathMoveType path{};
            a.Read(gpg::RTYPE_Of<EJobType>(),&job,nullptr);
            a.Read(gpg::RTYPE_Of<SEconValue>(),&value,nullptr);
            a.Read(gpg::RTYPE_Of<ERuleBPUnitMovementType>(),&move,nullptr);
            a.Read(gpg::RTYPE_Of<EPathMoveType>(),&path,nullptr);
            auto& expected=v.mEconomy[0];
            Check(job==v.mJob && move==v.mMovement && path==v.mPathMove);
            Check(value.mMass==expected.mMass && value.mEnergy==expected.mEnergy && value.mResearch==expected.mResearch);
            long long wide=0;
            a.ReadInt64(&wide);
            Check(wide==v.mUnknown20);
            gpg::SER_ReadShared(a,extra);
            Check(extra==v.mPoses[0]);
            Pose assigned;
            assigned=extra;
            assigned=extra;
            VerifyPose(assigned,PoseId(i,0),true);
        }
    }
    void Load(FILE* f,U n) {
        {
            gpg::BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            Read(a,n);
        }
        for (auto& p:controls) Check(p.expired());
    }
};
} // namespace unitvar

int main(int argc,char** argv) {
    return anires::Run<unitvar::Native>(argc>1 ? std::atoi(argv[1]) : 128,"stiunitvariable64.tmp");
}
