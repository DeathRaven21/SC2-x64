#pragma once
#include "D3DFont.h"
#include <memory>
#include <string>

struct lua_State;
namespace Moho {
class BatchTextureCache;
namespace draw {
struct EconomyOverlayParams {
    std::uint32_t positiveColor=0xff00d800u,negativeColor=0xffd80000u;         // 0x1526774, 70
    std::shared_ptr<CD3DBatchTexture> left,mid,right;                         // 0x18efeac..bc
    std::string fontName;                                                    // 0x152a964
    int fontSize=12;                                                         // 0x1526778
    float energyTopOffset=0,massTopOffset=14;                                 // 0x18ca5e0, 0x152677c
    CD3DFont::Ptr font;                                                       // 0x18efec4

    void Load(lua_State*,BatchTextureCache&);                                // 0xa5a440
};
} // namespace draw
} // namespace Moho
