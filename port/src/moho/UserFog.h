#pragma once
#include "gpg/Rect.h"
#include <cstddef>
#include <cstdint>
#include <vector>

namespace Moho {
class UserArmy;
struct UserArmyContext;

struct UserFog {
    static inline int intensity=100;                                         // 0x1526544
    // The cell arrays are borrowed from the armies' shared vision grids.
    using Sources=std::vector<const std::int8_t*>;
    static unsigned Gather(const UserArmyContext&,unsigned focus,Sources&);   // 0xaa2dd0
    static void Insert(Sources&,std::size_t index,const std::int8_t*);        // 0xaa5070
    static void Mask(const UserArmyContext&,unsigned focus,gpg::Rect2i area,
                     int width,int height,std::vector<std::uint8_t>& image); // 0xa8bf80
    static void Write(const UserArmy&,gpg::Rect2i area,unsigned pitch,
                      std::vector<std::uint8_t>& image);                      // 0xaa2f50
};
} // namespace Moho
