#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace Moho {

// The USM container uses big-endian packet sizes. Its @SBT data records use
// little-endian channel, time base, start, duration and UTF-8 byte count.
// Each channel has its own cue boundaries. The last cue need not end in NUL.
class UsmSubtitles {
    struct Cue {
        std::uint32_t channel,units,start,duration;
        std::string text;
    };
    std::vector<Cue> cues;
    static std::uint32_t Read(const std::uint8_t* p) {
        return std::uint32_t(p[0]) | (std::uint32_t(p[1])<<8) |
               (std::uint32_t(p[2])<<16) | (std::uint32_t(p[3])<<24);
    }

public:
    bool Add(const std::uint8_t* packet,std::size_t length) {
        if (!packet || length<20) return false;
        const auto id=Read(packet),units=Read(packet+4),start=Read(packet+8);
        const auto duration=Read(packet+12),size=Read(packet+16);
        if (!units || !duration || size>length-20) return false;
        const auto* data=reinterpret_cast<const char*>(packet+20);
        auto* end=std::find(data,data+size,'\0');
        cues.push_back({id,units,start,duration,std::string(data,end)});
        return true;
    }

    // Use the picture being shown, never the next picture in the worker.
    // An empty result also clears a previous caption during gaps and on stop.
    void Copy(int channel,unsigned frame,unsigned rateMilli,char* data,unsigned capacity) const {
        if (!data || !capacity) return;
        *data='\0';
        if (channel<0 || !rateMilli) return;
        for (auto pos=cues.rbegin();pos!=cues.rend();++pos) {
            if (pos->channel!=unsigned(channel)) continue;
            const long double stamp=static_cast<long double>(frame)*pos->units*1000;
            const auto first=std::uint64_t(pos->start);
            if (stamp<first*rateMilli || stamp>=(static_cast<long double>(first)+pos->duration)*rateMilli)
                continue;
            const auto& text=pos->text;
            auto n=std::min<std::size_t>(capacity-1,text.size());
            // Avoid returning the prefix of a multibyte character.
            while (n && n<text.size() && (static_cast<unsigned char>(text[n])&0xc0)==0x80) --n;
            if (n) std::memcpy(data,text.data(),n);
            data[n]='\0';
            return;
        }
    }
};
} // namespace Moho
