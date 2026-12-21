#pragma once
#include "AiLuaEnums.h"
#include "EntityCategory.h"
#include "gpg/managed_fastvector.h"
#include <string>

namespace Moho {
class CArmyStatItem;

struct SCondition {                                                            // x86 0x38
    CArmyStatItem* mItem=nullptr;                                              // +0x00
    ETriggerOperator mOperator{};                                             // +0x04
    EntityCategory mCategory;                                                 // +0x08
    float mValue=0;                                                           // +0x30
};

struct STrigger {                                                              // 0x821d60
    std::string mName;
    gpg::managed_fastvector_n<SCondition,2> mConditions;                      // +0x20

    bool Satisfied() const;
};
} // namespace Moho
