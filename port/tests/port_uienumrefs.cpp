#include "blueprint_types.h"
#include "uienumrefs_fixture.h"
#include "../src/moho/STIStates.h"
#include "../src/moho/UnitCommand.h"
#include "../src/moho/Economy.h"
#include "../src/moho/UnitEnums.h"
#include "../src/moho/ArmyConstantData.h"
#include "../src/moho/UIState.h"
#include "../src/moho/SpecialDirectories.h"
#include "gpg/Archive.h"

namespace uienumrefs {
using namespace Moho;
struct Native {
    gpg::RType* types[7]{};
    EUIState state=UIS_none;
    Native() {
        UNIT_RegisterEnums();
        ARMY_RegisterConstants();
        UNITCOMMAND_RegisterEnums();
        STI_RegisterStates();
        ECON_RegisterReflection();
        RegisterUIState();
        SPECIAL_RegisterFileType();
        gpg::SER_RunHelpers();
        types[0]=bptest::Describe<ESTITargetType>();
        types[1]=bptest::Describe<EUnitCommandType>();
        types[2]=bptest::Describe<EEconResource>();
        types[3]=bptest::Describe<ERuleBPUnitToggleCaps>();
        types[4]=bptest::Describe<EArmyCommandType>();
        types[5]=bptest::Describe<EUIState>();
        types[6]=bptest::Describe<ESpecialFileType>();
    }
    template<class T> void Inspect(U k,T* ptr) {
        auto ref=gpg::REF_MakeDynamic<T>(ptr);
        Check(ref.mObj==ptr && ref.mType==types[k]);
        if (ref.mObj) std::printf(" %x",U(*static_cast<T*>(ref.mObj)));
        else std::printf(" -");
    }
    void Test(U k,U value,bool empty) {
        auto inspect=[&](auto v){ Inspect(k,empty?nullptr:&v); };
        switch (k) {
        case 0: return inspect(ESTITargetType(value));
        case 1: return inspect(EUnitCommandType(value));
        case 2: return inspect(EEconResource(value));
        case 3: return inspect(ERuleBPUnitToggleCaps(value));
        case 4: return inspect(EArmyCommandType(value));
        case 5: state=EUIState(value);return Inspect(k,&state);
        case 6: return inspect(ESpecialFileType(value));
        }
    }
};
} // namespace uienumrefs
int main(int argc,char** argv) { return uienumrefs::Run<uienumrefs::Native>(argc,argv); }
