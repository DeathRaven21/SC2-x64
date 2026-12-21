#include "ResearchCommand.h"
#include "BlueprintType.h"
#include "SerializedEnum.h"

namespace Moho {
namespace {
using namespace gpg;
void LoadSync(ReadArchive* a,void* p,int,RRef*) {                               // 0x629340
    auto& v=*static_cast<SResearchSyncInfo*>(p);
    a->ReadUInt(&v.mWord4);
    a->ReadUInt(&v.mWord0);
}
void SaveSync(WriteArchive* a,void* p,int,RRef*) {                             // 0x629370
    auto& v=*static_cast<SResearchSyncInfo*>(p);
    a->WriteUInt(v.mWord4);
    a->WriteUInt(v.mWord0);
}
void LoadId(ReadArchive* a,void* p,int,RRef*) {                                 // 0x629640
    a->ReadUInt(&static_cast<ResearchCmdId*>(p)->value);
}
void SaveId(WriteArchive* a,void* p,int,RRef*) {                               // 0x629660
    a->WriteUInt(static_cast<ResearchCmdId*>(p)->value);
}
void LoadConstant(ReadArchive* a,void* p,int version,RRef*) {                  // 0x6299f0, 0x62a5c0
    auto& v=*static_cast<SSTIResearchCommandConstantData*>(p);
    if (version<1) {
        RRef owner;
        a->Read(RTYPE_Of<ResearchCmdId>(),&v.mId,&owner);
    }
    a->ReadUInt(&v.mWord4);
    a->ReadUInt(&v.mWord8);
}
void SaveConstant(WriteArchive* a,void* p,int version,RRef*) {                 // 0x629a10, 0x62a630
    auto& v=*static_cast<SSTIResearchCommandConstantData*>(p);
    if (version<1) {
        RRef owner;
        a->Write(RTYPE_Of<ResearchCmdId>(),&v.mId,&owner);
    }
    a->WriteUInt(v.mWord4);
    a->WriteUInt(v.mWord8);
}
void LoadVariable(ReadArchive* a,void* p,int,RRef*) {                          // 0x629c20, 0x62a6a0
    auto& v=*static_cast<SSTIResearchCommandVariableData*>(p);
    RRef owner;
    a->Read(RTYPE_Of<EResearchCommandType>(),&v.mType,&owner);
    a->ReadInt(&v.mUnknown00);
    a->ReadUInt(&v.mWord8);
}
void SaveVariable(WriteArchive* a,void* p,int,RRef*) {                        // 0x629c30, 0x62a700
    auto& v=*static_cast<SSTIResearchCommandVariableData*>(p);
    RRef owner;
    a->Write(RTYPE_Of<EResearchCommandType>(),&v.mType,&owner);
    a->WriteInt(v.mUnknown00);
    a->WriteUInt(v.mWord8);
}
} // namespace

void RESEARCH_RegisterCommands() {
    static BlueprintType<SResearchSyncInfo> sync("SResearchSyncInfo",".?AUSResearchSyncInfo@Moho@@",
        [](auto& t) { t.Copyable(); });                                         // 0x629220
    static SerSaveLoadHelper<SResearchSyncInfo> syncSer(LoadSync,SaveSync);
    static constexpr REnumValue tokens[]={
        {RESEARCHCOMMAND_None,"RESEARCHCOMMAND_None"},{RESEARCHCOMMAND_AddResearch,"RESEARCHCOMMAND_AddResearch"}};
    detail::RegisterSerializedEnum<EResearchCommandType>("EResearchCommandType",
        ".?AW4EResearchCommandType@Moho@@","RESEARCHCOMMAND_",tokens);
    static BlueprintType<ResearchCmdId> id("ResearchCmdId",".?AVResearchCmdId@Moho@@",nullptr);
    static SerSaveLoadHelper<ResearchCmdId> idSer(LoadId,SaveId);
    static BlueprintType<SSTIResearchCommandConstantData> constant("SSTIResearchCommandConstantData",
        ".?AUSSTIResearchCommandConstantData@Moho@@",[](auto& t) { t.mVersion=1; });
    static SerSaveLoadHelper<SSTIResearchCommandConstantData> constantSer(LoadConstant,SaveConstant);
    static BlueprintType<SSTIResearchCommandVariableData> variable("SSTIResearchCommandVariableData",
        ".?AUSSTIResearchCommandVariableData@Moho@@",nullptr);
    static SerSaveLoadHelper<SSTIResearchCommandVariableData> variableSer(LoadVariable,SaveVariable);
}
} // namespace Moho
