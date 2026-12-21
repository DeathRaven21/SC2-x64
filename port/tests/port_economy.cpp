#include "../src/moho/Economy.h"
#include "gpg/Archive.h"
#include "blueprint_types.h"
#include "economy_fixture.h"

namespace economy {
using namespace gpg;
using namespace Moho;

struct Native {
    EEconResource resource;
    SEconTotals totals;
    static void Init() {
        ECON_RegisterReflection();
        SER_RunHelpers();
        auto* resource=bptest::Describe<EEconResource>();
        bptest::Describe<SEconValue>();
        bptest::Describe<SEconTotals>();
        auto* recon=bptest::Describe<EReconFlags>();
        for (auto* t:{resource,recon}) {
            auto* type=static_cast<const REnumType*>(t->IsEnumType());
            Check(type);
            std::printf("%s",type->mPrefix);
            for (auto& token:type->mEnums) std::printf(" %u=%s",unsigned(token.mValue),token.mName);
            std::puts("");
        }
    }
    void Write(FILE* file) {
        BinaryWriteArchive writer(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        writer.Write(RTYPE_Of<EEconResource>(),&resource,nullptr);
        writer.Write(RTYPE_Of<SEconTotals>(),&totals,nullptr);
    }
    void Read(FILE* file) {
        BinaryReadArchive reader(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        reader.Read(RTYPE_Of<EEconResource>(),&resource,nullptr);
        reader.Read(RTYPE_Of<SEconTotals>(),&totals,nullptr);
    }
    static void Finish() {}
};
static_assert(sizeof(SEconValue)==12 && offsetof(SEconTotals,mValues)==24);
} // namespace economy

int main(int argc,char** argv) {
    return economy::Cases<economy::Native>(argc>1?std::atoi(argv[1]):512,"economy64.tmp");
}
