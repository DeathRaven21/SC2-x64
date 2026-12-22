#pragma once
#include "SimVectorCount.h"
#include <utility>
#include <vector>

namespace Moho {
// The registry holds 4-byte camera pointers on x86. Take the incoming
// value before shifting the suffix or replacing the old allocation.
template<class T>
inline void InsertCameraEntry(std::vector<T>& cameras,std::size_t at,T value) { // 0x9c7b00
    if (cameras.size()==cameras.capacity())
        cameras.reserve(SimVectorAppendCapacity<4>(cameras.size()));
    cameras.insert(cameras.begin()+at,std::move(value));
}
} // namespace Moho