#pragma once
#include <array>
#include <vector>

namespace quadfixture {
using U=std::uint32_t;
constexpr U maxQuads=16384;
static std::array<std::uint16_t,maxQuads*6> words;
struct UV { float u,v; };
static std::array<UV,maxQuads*4> coordinates;
static std::vector<Point> positions;

using device_test::Trace;
static void* Lock(U id,U first,U count,bool noOverwrite,bool discard) {
    Trace('L',id,first,count,noOverwrite,discard);
    if (id==1) return coordinates.data();
    if (id==2) return words.data();
    positions.assign(count,{});
    return positions.data();
}
static void Unlock(U id) {
    Trace('U',id);
    if (id==1) {
        for (U i=0;i<maxQuads*4;++i) {
            auto p=coordinates[i];
            if (p.u!=float(i%4==1 || i%4==2) || p.v!=float(i%4>=2)) std::abort();
        }
    } else if (id==2) {
        const U order[]{0,1,2,0,2,3};
        for (U i=0;i<maxQuads*6;++i) if (words[i]!=U(i/6*4+order[i%6])) std::abort();
    } else {
        for (const auto& v : positions) floats::Print(v);
    }
}
} // namespace quadfixture
