#pragma once
#include "GameSort.h"
#include "SimVectorCount.h"
#include <vector>

namespace Moho {
class RUnitBlueprint;
struct UnitCount {
    const RUnitBlueprint* blueprint;
    int count;
};

// DumpUnits stores one pair per distinct blueprint pointer, initially in
// first-encounter order. Each pair occupied eight bytes on x86.
inline void InsertUnitCount(std::vector<UnitCount>& rows,std::size_t index,UnitCount value) {
    if (rows.size()==rows.capacity()) rows.reserve(SimVectorAppendCapacity<8>(rows.size()));
    rows.insert(rows.begin()+index,value);                                    // 0x89b250
}
inline void SortUnitCounts(std::vector<UnitCount>& rows,int budget) {          // 0x89b840
    GameSort(rows.begin(),rows.end(),budget,[](const UnitCount& a,const UnitCount& b) {
        return a.count>b.count;
    });
}
} // namespace Moho
