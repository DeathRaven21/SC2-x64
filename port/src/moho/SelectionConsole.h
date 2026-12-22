#pragma once
#include "Console.h"
#include <map>
#include <memory>

namespace Moho {
struct SimConsoleContext;
class UserOrderContext;

class SelectionConsole {
public:
    SelectionConsole(Console&,SimConsoleContext&);
private:
    CConFunc mMake,mApply,mExpand,mCategory,mSkeleton;
};

// Each unit can belong to several groups. The view consumes this temporary
// shared table (+0x558) once its user entities exist after a restore.
using SavedSelectionSets=std::multimap<unsigned,std::string>;
void RestoreSelectionSets(UserOrderContext&,std::shared_ptr<SavedSelectionSets>&); // 0xa8b8a0
} // namespace Moho
