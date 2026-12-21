#pragma once
#include "StrategicIcons.h"
#include <array>
#include <vector>

namespace Moho {
class BatchTextureCache;
class LuaObject;
namespace draw {
// Reuse the backing stores between frames. Records refer to the current
// frame only and are cleared before leaving the drawing pass.
struct StrategicIconState {
    StrategicIconState(BatchTextureCache& textures,const LuaObject& colorEnvironment);
    StrategicIconSet icons;
    StrategicIconColors colors;
    enum Layer { Surface,Air,Priority,Selected,Status,LayerCount };
    std::array<std::vector<StrategicIcon>,LayerCount> layers;
    void Clear() { for (auto& layer:layers) layer.clear(); }
};
} // namespace draw
} // namespace Moho
