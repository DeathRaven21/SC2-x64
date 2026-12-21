#include "shieldlist_fixture.h"
#include "pointer_slot.h"
#include "sti_entity_support.h"
#include <stdexcept>
#include "../src/moho/ArchiveFields.h"
#include "../src/moho/Shield.h"
#include "../src/moho/ShieldListArchive.h"
#include "../src/moho/Sim.h"

namespace shieldlist {
using namespace Moho;
using namespace gpg;
struct Native : sti64::EntitySetup {
    Sim sim;
    Shield records[3]={Shield(sim),Shield(sim),Shield(sim)};
    RType* list;
    Native() {
        SHIELD_RegisterListArchive();
        SHIELD_RegisterListArchive();
        SER_RunHelpers();
        auto* ptr=bptest::Describe<Shield*>();
        list=bptest::Describe<std::list<Shield*>>();
        bptest::TestPointerSlot(ptr,records);
        Shield* value=records;
        Check(RPointerType<Shield>::FromRef(RPointerType<Shield>::MakeRef(&value))==&value);
        Check(REF_UpcastStatic(REF_MakeDynamic(records),RTYPE_Of<Shield>()).mObj==records);
    }
    void Save(FILE* f,U n) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        Moho::Entity other;
        sim.mShields.push_back(&other);
        try { WriteShields(a,sim); Check(false); }
        catch (const std::logic_error&) {}
        sim.mShields.clear();
        for (auto& obj:records) a.PreRegisterOwned(REF_MakeDynamic(&obj));
        for (U i=0;i<n;++i) {
            sim.mShields.clear();
            std::list<Shield*> refs;
            for (U j=0;j<Count(i);++j) {
                auto* s=Item(records,i,j);
                sim.mShields.push_back(s);
                refs.push_back(s);
            }
            bptest::Lexical(list,&refs);
            WriteShields(a,sim);
            archive_fields::TransferUnowned(a,Item(records,i,7));
        }
    }
    void Load(FILE* f,U n) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (auto& obj:records) a.PreRegister(REF_MakeDynamic(&obj));
        sim.mShields.push_back(records);
        for (U i=0;i<n;++i) {
            ReadShields(a,sim);
            Check(sim.mShields.size()==Count(i));
            U j=0;
            for (auto* s:sim.mShields) Check(s==Item(records,i,j++));
            auto* extra=records;
            archive_fields::TransferUnowned(a,extra);
            Check(extra==Item(records,i,7));
        }
        sim.mShields.clear();
    }
};
} // namespace shieldlist

int main(int argc,char** argv) {
    return anires::Run<shieldlist::Native>(argc>1?std::atoi(argv[1]):512,"shieldlist64.tmp");
}
