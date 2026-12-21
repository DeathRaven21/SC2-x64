#pragma once
#include "CommandTask.h"
#include "UnitCostumes.h"

namespace Moho {
class CUnitCostumeTask final : public CCommandTask {
public:
    using Names=std::vector<std::string>;
    CUnitCostumeTask()=default;                                               // 0x6da210
    CUnitCostumeTask(Unit*,const Names*,EUnitCostumeLayer,bool clear,bool refresh); // 0x6da290
    int Execute() override;                                                   // 0x6da380

    // This task constructs a blank command base and keeps a separate
    // borrowed unit pointer. It can execute as an independent root.
    Unit* mTarget=nullptr;                                                    // +0x30
    Names mSets;                                                             // +0x34
    EUnitCostumeLayer mLayer=UCL_Default;                                    // +0x44
    bool mClear=false,mRefresh=false;                                        // +0x48, +0x49
};

CUnitCostumeTask* CreateCostumeTask(Unit*,const CUnitCostumeTask::Names*,       // 0x6da540
                                     EUnitCostumeLayer,bool clear,bool refresh);
void COMMAND_RegisterCostumeTask();
} // namespace Moho
