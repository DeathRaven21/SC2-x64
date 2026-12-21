#include "STIStates.h"
#include "BlueprintType.h"
#include "SerializedEnum.h"

namespace Moho {

void STI_RegisterStates() {
    // 0x6087e0, 0x608910, 0x608930
    static BlueprintType<EntId> id("EntId",".?AVEntId@Moho@@",nullptr);
    static gpg::SerSaveLoadHelper<EntId> serializer(
        [](gpg::ReadArchive* a,void* p,int,gpg::RRef*) {
            a->ReadUInt(&static_cast<EntId*>(p)->value);
        },
        [](gpg::WriteArchive* a,void* p,int,gpg::RRef*) {
            a->WriteUInt(static_cast<EntId*>(p)->value);
        });

    using detail::RegisterSerializedEnum;
    // 0x6089e0, 0x608aa0, 0x60abe0, 0x60ac00
    static constexpr gpg::REnumValue entityState[]={
        {ENTITYSTATE_None,"ENTITYSTATE_None"},
        {ENTITYSTATE_DoNotTarget,"ENTITYSTATE_DoNotTarget"},
        {ENTITYSTATE_IsUsable,"ENTITYSTATE_IsUsable"}
    };
    RegisterSerializedEnum<EEntityState>("EEntityState",".?AW4EEntityState@Moho@@",
        "ENTITYSTATE_",entityState);

    // 0x612a30, 0x612af0, 0x612f50, 0x612f70
    static constexpr gpg::REnumValue targetType[]={
        {STITARGET_None,"STITARGET_None"},
        {STITARGET_Entity,"STITARGET_Entity"},
        {STITARGET_Position,"STITARGET_Position"}
    };
    RegisterSerializedEnum<ESTITargetType>("ESTITargetType",".?AW4ESTITargetType@Moho@@",
        "STITARGET_",targetType);

    // 0x613360, 0x613420, 0x616a60, 0x616a80
    static constexpr gpg::REnumValue jobType[]={
        {JOB_None,"JOB_None"},
        {JOB_Build,"JOB_Build"},
        {JOB_Repair,"JOB_Repair"},
        {JOB_Reclaim,"JOB_Reclaim"}
    };
    RegisterSerializedEnum<EJobType>("EJobType",".?AW4EJobType@Moho@@",
        "JOB_",jobType);

    UNIT_RegisterEnums();
}

} // namespace Moho
