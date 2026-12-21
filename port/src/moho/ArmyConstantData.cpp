#include "ArmyConstantData.h"
#include "BlueprintType.h"
#include "IntelReflect.h"
#include "SerializedEnum.h"
#include "gpg/RSharedPointerType.h"

namespace Moho {
namespace {
using namespace gpg;

void LoadConstantData(ReadArchive* a,void* obj,int,RRef*) {                    // 0x5fe9f0, 0x5fffd0
    auto& data=*static_cast<SSTIArmyConstantData*>(obj);
    a->ReadUInt(&data.mIndex);
    a->ReadString(&data.mArmyName);
    a->ReadString(&data.mPlayerName);
    a->ReadBool(&data.mCivilian);
    for (auto& grid:data.mGrids) {
        RRef owner{};
        SER_ReadShared(*a,grid,&owner);                                       // 0x6010d0
    }
}

void SaveConstantData(WriteArchive* a,void* obj,int,RRef*) {                   // 0x5fea00, 0x6000d0
    auto& data=*static_cast<SSTIArmyConstantData*>(obj);
    a->WriteUInt(data.mIndex);
    a->WriteString(data.mArmyName);
    a->WriteString(data.mPlayerName);
    a->WriteBool(data.mCivilian);
    for (auto& grid:data.mGrids) {
        RRef owner{};
        SER_WriteShared(*a,grid,&owner);                                      // 0x600b50, 0x601250
    }
}
} // namespace

void ARMY_RegisterConstants() {
    INTELGRID_RegisterReflection();
    static constexpr REnumValue commands[]={
        {ARMYCOMMAND_None,"ARMYCOMMAND_None"},{ARMYCOMMAND_Ability,"ARMYCOMMAND_Ability"}};
    detail::RegisterSerializedEnum<EArmyCommandType>("EArmyCommandType",".?AW4EArmyCommandType@Moho@@",
                                                      nullptr,commands);
    static BlueprintType<SSTIArmyConstantData> type("SSTIArmyConstantData",
                                                     ".?AUSSTIArmyConstantData@Moho@@",nullptr);
    static SerSaveLoadHelper<SSTIArmyConstantData> fields(LoadConstantData,SaveConstantData);
}
} // namespace Moho
