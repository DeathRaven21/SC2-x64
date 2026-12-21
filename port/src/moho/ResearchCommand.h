#pragma once

namespace Moho {
enum EResearchCommandType : int { RESEARCHCOMMAND_None, RESEARCHCOMMAND_AddResearch };
struct SResearchSyncInfo {
    unsigned mWord0=0,mWord4=0;                                                // 0x62a960
};
struct ResearchCmdId {
    unsigned value=~0u;                                                        // 0x629840
    unsigned Index() const { return value&0xffffffu; }                         // 0x8be960
    static ResearchCmdId Make(unsigned source,unsigned index) {                // 0x8be970
        return {(source<<24)|index};
    }
    bool Valid() const { return value>>24!=0xff; }                             // 0x8c18e0
    bool operator<(ResearchCmdId id) const { return value<id.value; }          // 0x8be950
    bool operator==(ResearchCmdId id) const { return value==id.value; }        // 0x8c1900
};

// The transient command is split into two records in the simulation snapshot.
// Unknown fields retain their original offsets until their consumers are known.
struct SResearchCommand {
    SResearchCommand(unsigned first,unsigned second)                            // 0x629850
        : mWord8(first),mWordC(second) {}
    ResearchCmdId mId;
    int mUnknown04=-1;
    unsigned mWord8,mWordC;
    EResearchCommandType mType=RESEARCHCOMMAND_AddResearch;
};
struct SSTIResearchCommandConstantData {
    SSTIResearchCommandConstantData()=default;
    explicit SSTIResearchCommandConstantData(const SResearchCommand& command)    // 0x6299d0
        : mId(command.mId),mWord4(command.mWord8),mWord8(command.mWordC) {}
    ResearchCmdId mId;
    unsigned mWord4=0,mWord8=0;
};
struct SSTIResearchCommandVariableData {
    SSTIResearchCommandVariableData()=default;                                   // 0x629bf0
    explicit SSTIResearchCommandVariableData(const SResearchCommand& command)    // 0x629c00
        : mUnknown00(command.mUnknown04),mType(command.mType) {}
    int mUnknown00=-1;
    EResearchCommandType mType=RESEARCHCOMMAND_None;
    unsigned mWord8=0;
};

void RESEARCH_RegisterCommands();
} // namespace Moho
