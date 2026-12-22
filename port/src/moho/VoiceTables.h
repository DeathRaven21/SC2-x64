#pragma once
#include "VoiceBuffer.h"
#include <map>
#include <memory>
#include <stdexcept>

namespace Moho {
class INetConnection;

struct PlayerVoiceConfig {
    long long id;
    unsigned uid;
    INetConnection* connection;
    bool active=true,hasVoice=true,muted=false,remoteMuted=false;
};

namespace detail {
using VoicePlayers=std::map<unsigned,PlayerVoiceConfig>;
using VoiceBuffers=std::map<unsigned,std::unique_ptr<VoiceBuffer>>;

inline void CheckVoiceSize(std::size_t size,std::size_t limit) {
    if (size>=limit) throw std::length_error("map/set<T> too long");
}

inline auto AddVoicePlayer(VoicePlayers& players,const PlayerVoiceConfig& value) { // 0xa9bd20
    auto it=players.lower_bound(value.uid);
    if (it!=players.end() && it->first==value.uid) return std::pair{it,false};
    CheckVoiceSize(players.size(),0xaaaaaa9);
    return std::pair{players.emplace_hint(it,value.uid,value),true};
}

inline auto& VoiceBufferSlot(VoiceBuffers& buffers,unsigned uid) {              // 0xa9b8d0
    auto it=buffers.lower_bound(uid);
    if (it==buffers.end() || it->first!=uid) {
        CheckVoiceSize(buffers.size(),0x1ffffffe);
        it=buffers.try_emplace(it,uid);
    }
    return it->second;
}
} // namespace detail
} // namespace Moho
