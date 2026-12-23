#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>

namespace cargo {
using U=std::uint32_t;
inline void Check(bool value) { if (!value) std::abort(); }
struct Plan {
    U n;
    U Size() const { return (n*13)%35; }
    std::string Key(U i) const {
        U code=(n*(13+i)+i*5)%29;
        return std::string(code&1?"slot":"unit_blueprint_id_long_")+std::to_string(code);
    }
    U Count(U i) const { return (n+17*i)*19; }
    bool Passenger(U i,U k) const { return ((i+n*5)>>k)&1; }
    std::pair<U,U> Range(U size) const {
        switch (n%6) {
        case 0:return {0,size};
        case 1:return {0,size/2};
        case 2:return {size/2,size};
        case 3:return {size/2,size/2};
        case 4:return {size/3,size-size/4};
        default:return {size?size-1:0,size};
        }
    }
};
inline void Value(const char* key,U count,U links) {
    std::printf(" %s:%u:%u",key,count,links);
}
} // namespace cargo
