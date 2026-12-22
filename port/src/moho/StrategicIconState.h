#pragma once
#include "StrategicIcons.h"
#include <array>
#include <vector>

namespace Moho {
class BatchTextureCache;
class LuaObject;
namespace draw {
using StrategicIconLayer=std::vector<StrategicIcon>;
gpg::Vector3 LoadIconPosition(gpg::Vector3);
void ReserveIcons(StrategicIconLayer&,std::size_t count);
StrategicIcon& InsertIcon(StrategicIconLayer&,std::size_t index,StrategicIcon);
void EraseIcons(StrategicIconLayer&,std::size_t first,std::size_t last);

// Reuse the backing stores between frames. Records refer to the current
// frame only and are cleared before leaving the drawing pass.
struct StrategicIconState {
    StrategicIconState(BatchTextureCache& textures,const LuaObject& colorEnvironment);
    StrategicIconSet icons;
    StrategicIconColors colors;
    enum Layer { Surface,Air,Priority,Selected,Status,LayerCount };
    std::array<StrategicIconLayer,LayerCount> layers;
    void Clear() { for (auto& layer:layers) EraseIcons(layer,0,layer.size()); }
};
} // namespace draw
} // namespace Moho
