#pragma once
#include "UserCommand.h"
#include <stdexcept>

namespace Moho {
inline constexpr std::size_t UserEntityLimit=0x1ffffffeu;
inline void CheckUserEntitySize(std::size_t count) {                            // 0xa90a20
    if (count>=UserEntityLimit) throw std::length_error("map/set<T> too long");
}

// 0xa8f990. Lookup uses the full unsigned entity ID. Duplicate insertion
// leaves the original pointer intact, even when it is null.
inline auto InsertUserEntity(UserEntityMap& index,unsigned key,UserEntity* entity) {
    if (index.size()>=UserEntityLimit && !index.count(key))
        CheckUserEntitySize(index.size());
    return index.try_emplace(key,entity);
}
} // namespace Moho
