#include "motionsymbols_fixture.h"
#include "../src/moho/UnitMotionTypes.h"
#include "gpg/Archive.h"

namespace motionsymbols {
using namespace Moho;
using namespace gpg;
struct Native {
    RType* types[6]{};
    Native() {
        UNITMOTION_RegisterEnums();
        UNITMOTION_RegisterEnums();
        SER_RunHelpers();
        unsigned j=0;
        for (auto* t:{RTYPE_Of<MotionState>(),RTYPE_Of<EUnitMotionCarrierEvent>(),RTYPE_Of<HorizontalMotion>(),
                      RTYPE_Of<VerticalMotion>(),RTYPE_Of<TurnMotion>(),RTYPE_Of<EAirCombatState>()}) {
            Check(t && t->mSize==4 && t->mSerLoad && t->mSerSave);
            Check(t->IsEnumType() && static_cast<REnumType*>(t)->mEnums.empty());
            std::puts(t->GetName());
            types[j++]=t;
        }
    }
    void Save(FILE* file,U i) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (U j=0;j<6;++j) {
            int v=WordValue(i,j);
            a.Write(types[j],&v,nullptr);
        }
    }
    void Load(FILE* file,U i) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (U j=0;j<6;++j) {
            int v=~WordValue(i,j);
            a.Read(types[j],&v,nullptr);
            Check(v==WordValue(i,j));
        }
    }
};
} // namespace motionsymbols
int main(int argc,char** argv) {
    return entityser::Run<motionsymbols::Native>(argc>1?std::atoi(argv[1]):1024);
}
