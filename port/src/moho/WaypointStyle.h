#pragma once
#include <array>
#include <memory>

namespace Moho {
struct ID3DTextureSheet;
class CD3DBatchTexture;

struct WaypointStyle {
    std::shared_ptr<ID3DTextureSheet> line;
    float aspect=1,rate=.1f;
    // Lua fields and original record order are normal, selected, highlighted.
    std::array<unsigned,3> lineColor{};
    std::array<float,3> glow{};
    std::array<unsigned,3> nodeColor{};
    std::array<float,3> scale{1,1,1};
    float arrowOffset=0;
    std::shared_ptr<CD3DBatchTexture> node,arrow;
};

using CommandStyles=std::array<WaypointStyle,46>;
} // namespace Moho
