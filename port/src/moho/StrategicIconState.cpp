#include "StrategicIconState.h"
#include "BatchCache.h"
#include "LuaTable.h"
#include "ScriptColor.h"
#include "SimulationEnums.h"
#include "SimVectorCount.h"
#include "../gpg/FloatMath.h"
#include <new>
#include <utility>

namespace Moho::draw {
gpg::Vector3 LoadIconPosition(gpg::Vector3 p) {                                // 0xa632a0, 0xa5fb10
    return {gpg::LoadX87(p.x),gpg::LoadX87(p.y),gpg::LoadX87(p.z)};
}

void ReserveIcons(StrategicIconLayer& layer,std::size_t count) {              // 0xa62370
    if (count<=layer.capacity()) return;
    layer.reserve(SimVectorCount<52>(count));
    for (auto& icon:layer) icon.position=LoadIconPosition(icon.position);
}

namespace {
// The entity and army are references in a native icon. Reconstruct the
// record when shifting it to rebind both references to the new owners.
void ReplaceIcon(StrategicIcon& slot,StrategicIcon value) {
    value.position=LoadIconPosition(value.position);
    slot.~StrategicIcon();
    ::new(static_cast<void*>(&slot)) StrategicIcon(std::move(value));
}
} // namespace

StrategicIcon& InsertIcon(StrategicIconLayer& layer,std::size_t index,
                          StrategicIcon value) {                              // 0xa627e0, 0xa62f00
    auto n=layer.size();
    if (n==layer.capacity()) ReserveIcons(layer,SimVectorAppendCapacity<52>(n));
    if (index==n) {
        value.position=LoadIconPosition(value.position);
        layer.push_back(std::move(value));
    } else {
        auto& tail=layer.emplace_back(std::move(layer.back()));
        tail.position=LoadIconPosition(tail.position);
        for (auto j=n-1;j>index;--j) ReplaceIcon(layer[j],std::move(layer[j-1]));
        ReplaceIcon(layer[index],std::move(value));
    }
    return layer[index];
}

void EraseIcons(StrategicIconLayer& layer,std::size_t first,std::size_t last) { // 0xa62840
    if (first==last) return;
    if (!first && last==layer.size()) {
        layer.clear();
        return;
    }
    auto kept=layer.size()-(last-first);
    while (last<layer.size()) ReplaceIcon(layer[first++],std::move(layer[last++]));
    while (layer.size()>kept) layer.pop_back();
}

StrategicIconState::StrategicIconState(BatchTextureCache& textures,
                                       const LuaObject& colorEnvironment) {    // 0xa5e7a0
    icons.white=textures.Solid(0xffffffffu);
    ReserveIcons(layers[Surface],512);
    ReserveIcons(layers[Air],512);
    ReserveIcons(layers[Priority],64);
    ReserveIcons(layers[Selected],128);
    ReserveIcons(layers[Status],128);
    auto palette=LuaRawField(colorEnvironment,"GameColors");
    auto team=LuaRawField(palette,"TeamColorMode");
    colors.self=SCR_Color(LuaRawField(team,"Self"));
    colors.alliance[ALLIANCE_Ally]=SCR_Color(LuaRawField(team,"Ally"));
    colors.alliance[ALLIANCE_Enemy]=SCR_Color(LuaRawField(team,"Enemy"));
    colors.alliance[ALLIANCE_Neutral]=SCR_Color(LuaRawField(team,"Neutral"));
    colors.unidentified=SCR_Color(LuaRawField(palette,"UnidentifiedColor"));
}
} // namespace Moho::draw
