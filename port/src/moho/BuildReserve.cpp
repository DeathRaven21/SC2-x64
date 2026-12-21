#include "BuildReserve.h"
#include "BlueprintType.h"
#include "CUnitCommand.h"
#include "Unit.h"
#include "gpg/RMapType.h"

namespace Moho {
namespace {
using namespace gpg;
void LoadReservation(ReadArchive* a,void* p,int,RRef*) {                      // 0x62b2d0, 0x637d90
    auto& info=*static_cast<SBuildReserveInfo*>(p);
    RRef unitOwner{},commandOwner{};
    a->Read(RTYPE_Of<WeakPtr<Unit>>(),static_cast<WeakPtr<Unit>*>(&info.mUnit),&unitOwner);
    a->Read(RTYPE_Of<WeakPtr<CUnitCommand>>(),static_cast<WeakPtr<CUnitCommand>*>(&info.mCommand),&commandOwner);
}
void SaveReservation(WriteArchive* a,void* p,int,RRef*) {                     // 0x62b2e0, 0x637e10
    auto& info=*static_cast<SBuildReserveInfo*>(p);
    RRef unitOwner{},commandOwner{};
    a->Write(RTYPE_Of<WeakPtr<Unit>>(),static_cast<WeakPtr<Unit>*>(&info.mUnit),&unitOwner);
    a->Write(RTYPE_Of<WeakPtr<CUnitCommand>>(),static_cast<WeakPtr<CUnitCommand>*>(&info.mCommand),&commandOwner);
}
} // namespace

void BUILD_RegisterReservations() {
    MATH_RegisterReflection();
    Unit::RegisterReflection();
    CUnitCommand::RegisterReflection();
    static BlueprintType<SBuildReserveInfo> info(                             // 0x62b1a0
        "SBuildReserveInfo",".?AUSBuildReserveInfo@Moho@@",nullptr);
    static SerSaveLoadHelper<SBuildReserveInfo> fields(LoadReservation,SaveReservation);
    static RMapType<Vector2i,SBuildReserveInfo,BuildCellLess> map(              // 0x639230
        ".?AV?$map@V?$IVector2@H@Wm3@@USBuildReserveInfo@Moho@@U?$less@V?$IVector2@H@Wm3@@@std@@"
        "V?$allocator@U?$pair@$$CBV?$IVector2@H@Wm3@@USBuildReserveInfo@Moho@@@std@@@6@@std@@");
}
} // namespace Moho
