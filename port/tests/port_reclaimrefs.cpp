#include "../src/moho/ArchiveFields.h"
#include "../src/moho/CommandActionReflect.h"
#include "../src/moho/CommandReclaim.h"
#include "../src/moho/Unit.h"
#include "guardser_fixture.h"

namespace reclaimrefs {
using namespace guardser;
using namespace Moho;
using namespace gpg;
struct Native {
    CEconomy economy;
    static void Init() {
        COMMAND_RegisterActionTasks();
        SER_RunHelpers();
        auto* type=RTYPE_Of<CUnitReclaimTask>();
        Check(type && type->mSerLoad && type->mSerSave);
    }
    static void Finish() {}
    std::unique_ptr<CEconRequest> Make(U n) {
        auto request=std::make_unique<CEconRequest>(economy,SEconValue{});
        for (U i=0;i<3;++i) {
            request->mRequested[i]=X(n+i*17);
            request->mAvailable[i]=X(n+(3+i)*17);
        }
        return request;
    }
    void Save(FILE* file,U n) {
        auto slot=n&1?Make(n):nullptr;
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        archive_fields::TransferOwned(a,slot);
    }
    void Load(FILE* file,U n) {
        DListNode head;
        auto slot=n&2?Make(n+512):nullptr;
        if (slot) slot->MoveToTailOf(&head);
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        archive_fields::TransferOwned(a,slot);
        Check(head.Empty() && head.mPrev==&head && bool(slot)==bool(n&1));
        if (slot) {
            Check(slot->Empty() && slot->mPrev==slot.get());
            for (U i=0;i<3;++i)
                Check(slot->mRequested[i]==X(n+i*17) && slot->mAvailable[i]==X(n+(3+i)*17));
        }
    }
};
} // namespace reclaimrefs
int main(int argc,char** argv) {
    return reclaimrefs::Cases<reclaimrefs::Native>(argc,argv,"reclaimrefs64.tmp");
}
