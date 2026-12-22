#pragma once
#include "UserCommand.h"
#include <stdexcept>

namespace Moho {
inline constexpr std::size_t UserSelectionLimit=0x15555554u;
inline void CheckUserSelectionSize(std::size_t count) {                         // 0xa304e0
    if (count>=UserSelectionLimit) throw std::length_error("map/set<T> too long");
}

// 0xa303f0, 0xa306c0, 0xa30780. A duplicate keeps the existing weak link.
// The x86 count check runs only when the search found an insertion point.
inline auto InsertUserSelection(UserSelection& selection,const UserEntity* key,UserEntity* entity) {
    if (selection.size()>=UserSelectionLimit && !selection.count(key))
        CheckUserSelectionSize(selection.size());
    return selection.try_emplace(key,entity);
}
} // namespace Moho