#include "blueprint_types.h"
#include "buildhelperser_fixture.h"
#include "../src/moho/Unit.h"
#include "../src/moho/Sim.h"
#include "../src/moho/BuildTaskHelper.h"
#include "../src/moho/BuildTaskArchive.h"
#include "gpg/Archive.h"

namespace buildhelperser {
using namespace Moho;
using namespace gpg;
struct Native {
    Sim sim;
    Unit builder{&sim},target{&sim};
    static void Init() {
        COMMAND_RegisterBuildHelpers();
        SER_RunHelpers();
        bptest::Describe<CBuildTaskHelper>();
        bptest::Describe<CRepairTaskHelper>();
    }
    static void Finish() {}
    Native() { builder.mVariable.mUnknown115=true; }
    template<class Helper> void Fill(Helper& h,U n) {
        h.mUnit=&builder;h.mSim=n&8?nullptr:&sim;
        h.mIncrement=Radius(n);h.mActive=n&4;
        if (n&2) h.mTarget.Set(&target);
    }
    template<class Helper> void CheckBase(Helper& h,U n) {
        Check(h.mUnit==&builder && h.mSim==(n&8?nullptr:&sim));
        Check(h.mTarget.Get()==(n&2?&target:nullptr));
        Check(h.mActive==bool(n&4) && floats::Bits(h.mIncrement)==Increment(n));
    }
    void Save(FILE* file,U n) {
        Check(!builder.IUnit::mWeakHead && !target.IUnit::mWeakHead);
        CBuildTaskHelper build;CRepairTaskHelper repair;
        Fill(build,n);Fill(repair,n+3);
        build.mBonus=-0.f;build.mPrevious=X(n);build.mRelease=Y(n);build.mMode=Mode(n);
        BinaryWriteArchive w(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (RRef ref:{REF_Make(&builder),REF_Make(&sim),REF_Make(&target)}) w.PreRegisterOwned(ref);
        for (RRef ref:{REF_Make(&build),REF_Make(&repair)}) {
            if (n%3) ref.mType->mSerSave(&w,ref.mObj,-1,nullptr);
            else w.Write(ref.mType,ref.mObj,nullptr);
        }
    }
    void Load(FILE* file,U n) {
        Check(!builder.IUnit::mWeakHead && !target.IUnit::mWeakHead);
        CBuildTaskHelper build;CRepairTaskHelper repair;
        Check(!build.mIncrement && build.mRelease==1 && repair.mIncrement==1);
        build.mTarget.Set(&builder);repair.mTarget.Set(&builder);
        BinaryReadArchive r(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (RRef ref:{REF_Make(&builder),REF_Make(&sim),REF_Make(&target)}) r.PreRegister(ref);
        for (RRef ref:{REF_Make(&build),REF_Make(&repair)}) {
            if (n%3) ref.mType->mSerLoad(&r,ref.mObj,-1,nullptr);
            else r.Read(ref.mType,ref.mObj,nullptr);
        }
        Check(!builder.IUnit::mWeakHead);
        CheckBase(build,n);CheckBase(repair,n+3);
        Check(floats::Bits(build.mBonus)==0x80000000u && build.mPrevious==X(n));
        Check(build.mRelease==Y(n) && build.mMode==Mode(n));
    }
};
} // namespace buildhelperser

int main(int argc,char** argv) {
    return cmdmoveser::Cases<buildhelperser::Native>(argc,argv,"buildhelperser64.tmp");
}
