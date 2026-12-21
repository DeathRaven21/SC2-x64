#include "CommandDBReflect.h"
#include "CommandDB.h"
#include "CommandDBArchive.h"
#include "DispatchMap.h"

namespace Moho {
using namespace gpg;
using UnitCommandArchive=detail::CommandDBArchive<CCommandDB,CUnitCommand>;

WriteArchive& WriteOwnedCommand(WriteArchive& a,CUnitCommand* command,RRef* owner) {
    return UnitCommandArchive::WriteOwned(a,command,owner);                    // 0x7ed770, 0x7ed7a0
}

ReadArchive& ReadOwnedCommand(ReadArchive& a,CUnitCommand*& command,RRef* owner) {
    return UnitCommandArchive::ReadOwned(a,command,owner);                      // 0x7ed7d0
}

void COMMANDDB_RegisterReflection() {
    UnitCommandArchive::Register("CCommandDB",".?AVCCommandDB@Moho@@");
}
} // namespace Moho
