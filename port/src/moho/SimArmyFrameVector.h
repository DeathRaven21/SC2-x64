#pragma once
#include "ArmyVariableData.h"
#include "ScopedWeakPtr.h"

namespace Moho {
constexpr std::size_t ArmyFrameWidth(const SSTIArmyConstantData*) { return 0x80; }
constexpr std::size_t ArmyFrameWidth(const SSTIArmyVariableData*) { return 0x1e0; }

// The STL insertion paths use the same old capacity and aliased source
// handling as the entity frame vectors. The slot widths are from x86.
template<class T>
void InsertArmyFrame(std::vector<T>& v,std::size_t index,std::size_t count,
                     const T& value) {                                        // 0x882880, 0x882bf0
    constexpr auto stride=ArmyFrameWidth(static_cast<const T*>(nullptr));
    InsertWeakRecords<0xffffffffu/stride>(v,index,count,value);
}

template<class T>
void EraseArmyFrame(std::vector<T>& v,std::size_t first,std::size_t last) {    // 0x882820, 0x882b90
    if (first>last || last>v.size()) throw std::out_of_range("army frame range");
    if (first==last) return;
    std::copy(v.begin()+last,v.end(),v.begin()+first);
    v.resize(v.size()-(last-first));
}

template<class T>
void ResizeArmyFrame(std::vector<T>& v,std::size_t n,T value={}) {             // 0x881660, 0x8816e0
    if (n>v.size()) InsertArmyFrame(v,v.size(),n-v.size(),value);
    else if (n<v.size()) EraseArmyFrame(v,n,v.size());
}
} // namespace Moho
