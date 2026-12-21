#pragma once
#include "UnitCommand.h"
#include "CommandVectors.h"
#include <string>

namespace Moho {

// The ID is supplied by the caller on restore. The blueprint is borrowed
// from the rules catalog and the Lua value is stored as a binary string.
struct SSTICommandConstantData {
    SSTICommandConstantData()=default;                                         // 0x602f70
    explicit SSTICommandConstantData(const SUnitCommand&);                      // 0x602fc0
    SSTICommandConstantData(const SSTICommandConstantData&);                    // 0x7f9950
    SSTICommandConstantData& operator=(const SSTICommandConstantData&);         // 0x7f88c0
    int mId=-1,mFormationId=-1;
    Quaternionf mOrientation{1,0,0,0};
    float mScale=0;
    REntityBlueprint* mBlueprint=nullptr;
    std::string mData;
};

struct SSTICommandVariableData {
    SSTICommandVariableData()=default;                                         // 0x6031f0
    explicit SSTICommandVariableData(const SUnitCommand&);                      // 0x603270
    SSTICommandVariableData(const SSTICommandVariableData&);                   // 0x61de70
    SSTICommandVariableData& operator=(const SSTICommandVariableData&);         // 0x7f8980
    gpg::fastvector_n<EntId,2> mEntities;
    EUnitCommandType mType=UNITCOMMAND_None;
    SSTITarget mTarget{STITARGET_None,{0xf0000000u},{}};
    SSTITarget mSecondaryTarget{STITARGET_None,{0xf0000000u},{}};
    gpg::fastvector_n<SOCellPos,2> mCells;
    int mUnknown60=-1,mUnknown64=-1;
    float mUnknown68=-1,mUnknown6C=-1;
    unsigned mUnknown70=0;
};

void STI_RegisterCommands();
} // namespace Moho
