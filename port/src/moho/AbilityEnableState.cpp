#include "AbilityEnableState.h"
#include "BlueprintType.h"
#include "gpg/RVectorType.h"

namespace Moho {
namespace {
using namespace gpg;

void LoadState(ReadArchive* a,void* p,int,RRef*) {                             // 0x6b2ba0
    auto& state=*static_cast<AbilityEnableState*>(p);
    a->ReadString(&state.mAbilityId);
    a->ReadBool(&state.mEnabled);
}
void SaveState(WriteArchive* a,void* p,int,RRef*) {                            // 0x6b2bd0
    auto& state=*static_cast<AbilityEnableState*>(p);
    a->WriteString(state.mAbilityId);
    a->WriteBool(state.mEnabled);
}
} // namespace

void ABILITY_RegisterEnableState() {
    static BlueprintType<AbilityEnableState> type("AbilityEnableState",
        ".?AUAbilityEnableState@Moho@@",[](auto& t) { t.Copyable(); });
    static SerSaveLoadHelper<AbilityEnableState> fields(LoadState,SaveState);
    RTYPE_RegisterVector<AbilityEnableState>(
        ".?AV?$vector@UAbilityEnableState@Moho@@V?$allocator@UAbilityEnableState@Moho@@@std@@@std@@");
}
} // namespace Moho
