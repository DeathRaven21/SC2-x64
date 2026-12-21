#include "reconfwd_fixture.h"
#include "../src/moho/ArmyImpl.h"
#include "../src/moho/ArchiveFields.h"
#include "../src/moho/Economy.h"
#include "../src/moho/InfluenceMap.h"
#include "../src/moho/ReconArchive.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/Sim.h"

namespace reconfwd {
using namespace Moho;
using namespace gpg;
struct Native {
    Sim sim;
    ReconBlip blips[3];
    CInfluenceMap maps[2];
    static void Register() {
        CArmyImpl::RegisterArchive();
        RECON_RegisterArchive();
        RECON_RegisterDBArchive();
        ECON_RegisterReflection();
        SER_RunHelpers();
    }
    static void Finish() {}
    void CheckRefs(U i) {
        auto flags=EReconFlags(i&127);
        SPerArmyReconInfo info;
        auto* p=blips+i%3;
        auto a=REF_MakeDynamic(p),b=REF_Make(&flags),c=REF_Make(&info);
        Require(a.mObj==p && a.mType==RTYPE_Of<ReconBlip>());
        Require(b.mObj==&flags && b.mType==RTYPE_Of<EReconFlags>());
        Require(c.mObj==&info && c.mType==RTYPE_Of<SPerArmyReconInfo>());
    }
    void Sync(U,U v) { sim.mSync.Update(&v,sizeof v); }
    void ShowSync() {
        auto& x=sim.mSync;
        std::printf(" %u",x.mCount);
        for (auto k:x.mState) std::printf(":%x",k);
        for (U j=0;j<x.mCount;++j) std::printf("%02x",x.mBuffer[j]);
    }
    ReconBlip* B(U i,U j) { U k=Blip(i,j);return k?&blips[k-1]:nullptr; }
    CInfluenceMap* M(U i,U j) { U k=Map(i,j);return k?&maps[k-1]:nullptr; }
    void Write(FILE* f,U i) {
        CheckTypes(*this,i);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (auto& b:blips) a.PreRegisterOwned(REF_Make(&b));
        for (auto& m:maps) a.PreRegisterOwned(REF_Make(&m));
        for (U j=0;j<pairs;++j) {
            archive_fields::TransferUnowned(a,B(i,j));
            archive_fields::TransferUnowned(a,M(i,j));
        }
    }
    void Read(FILE* f,U i) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (auto& b:blips) a.PreRegister(REF_Make(&b));
        for (auto& m:maps) a.PreRegister(REF_Make(&m));
        for (U j=0;j<pairs;++j) {
            auto* b=blips;
            auto* m=maps;
            archive_fields::TransferUnowned(a,b);
            archive_fields::TransferUnowned(a,m);
            Require(b==B(i,j) && m==M(i,j));
        }
    }
};
} // namespace reconfwd

int main(int argc,char** argv) {
    return simarmy::Cases<reconfwd::Native>(argc>1?std::atoi(argv[1]):512,"reconfwd64.tmp");
}
