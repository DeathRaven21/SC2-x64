#pragma once
#include "AudioEvent.h"
#include <map>
#include <stdexcept>

namespace Moho::detail {
using AmbientSounds=std::map<std::string,SoundHandle>;

inline void CheckAmbientSize(std::size_t count) {
    if (count>=0x4444443) throw std::length_error("map/set<T> too long");      // 0xaa03e0
}

inline auto InsertAmbient(AmbientSounds& sounds,AmbientSounds::iterator hint,
                          const std::string& tag,const SoundHandle& handle) {  // 0xa9fb10
    if (sounds.size()>=0x4444443) {
        auto it=sounds.find(tag);
        if (it!=sounds.end()) return it;
        CheckAmbientSize(sounds.size());
    }
    return sounds.try_emplace(hint,tag,handle);
}
} // namespace Moho::detail
