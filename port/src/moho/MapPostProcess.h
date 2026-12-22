#pragma once
#include "BloomPass.h"
#include "MapSection.h"
#include "../gpg/FloatMath.h"
#include <array>
#include <cstring>

namespace Moho::draw::post {

// The map loader and the info.bdf reload handler copy the same parameters.
// The floats pass through the x87 stack, while flags and counts use dwords.
struct MapSettings {
    Looks paths;                                                              // +0x70, +0x8c
    Settings settings;                                                         // +0xa8
    std::array<float,6> parameters{};                                          // +0xe8

    bool Read(const gpg::Bdf& file) {
        if (!file.Count() || file.Size(0)<0x1fc) return false;
        MapSection section{file,file.Data(0),file.Size(0)};
        auto word=[&](unsigned offset) { return section.Read(section.base+offset); };
        auto value=[&](unsigned offset) {
            float result;
            std::memcpy(&result,section.base+offset,4);
            return gpg::LoadX87(result);
        };
        if (word(0)!=17) return false;
        auto path=[&](unsigned offset) {
            return word(offset)==~0u?"":section.String(section.base+offset);
        };
        auto* sight=path(0xfc);
        auto* fog=path(0x100);
        if (!sight || !fog) return false;
        paths={sight,"",fog};
        auto& s=settings;
        s.enabled=word(0x164)!=0;
        s.gain=value(0x168);
        s.sigma=value(0x16c);
        s.strength=value(0x170);
        s.iterations=int(word(0x174));
        s.spacing=value(0x178);
        s.spacingScale=value(0x17c);
        s.star={word(0x180)!=0,value(0x184),word(0x188),value(0x18c),value(0x190),
                value(0x194),value(0x198),value(0x19c),word(0x1a0)};
        for (unsigned i=0;i<parameters.size();++i) parameters[i]=value(0x1a8+i*4);
        s.focus={value(0x1c4),value(0x1c8),value(0x1cc),value(0x1d0),value(0x1d4),
                 value(0x1d8),value(0x1dc),word(0x1c0)!=0};
        return true;
    }
};

} // namespace Moho::draw::post
