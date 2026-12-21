#include "UnitAnimationMap.h"
#include "AnimBlueprint.h"
#include "GameRules.h"

namespace Moho {
void UnitAnimationMap::Declare(const std::string& name) {
    // 0x71c960 owns a copy up to the first NUL. A sized input can
    // carry extra bytes that the original ByteString comparison ignores.
    mEntries.try_emplace(name.c_str());
}
UnitAnimationMap::Layers* UnitAnimationMap::Find(const std::string& name) {
    auto it=mEntries.find(name.c_str());
    return it!=mEntries.end()?&it->second:nullptr;
}
const UnitAnimationMap::Layers* UnitAnimationMap::Find(const std::string& name) const {
    auto it=mEntries.find(name.c_str());
    return it!=mEntries.end()?&it->second:nullptr;
}
void UnitAnimationMap::Bind(const std::string& name,const std::string& asset,
                            unsigned layer,RRuleGameRules& rules) {
    auto* entry=Find(name);
    if (!entry) return;
    auto& slot=entry->at(layer);
    if (slot.mKind!=UnitAnimationSlot::Empty) return;
    RResId key(asset.c_str());
    if (auto* pack=rules.FindAnimPack(key))
        slot={UnitAnimationSlot::Pack,pack,nullptr};
    else
        // A raw lookup miss still occupies this layer and masks the one below.
        slot={UnitAnimationSlot::Raw,nullptr,rules.FindRawAnim(key)};
}
void UnitAnimationMap::Clear(unsigned layer) {
    for (auto& entry:mEntries) entry.second.at(layer)={};
}
void UnitAnimationMap::Clear(const std::string& name,unsigned layer) {
    if (auto* entry=Find(name)) entry->at(layer)={};
}
RRawAnimBlueprint* UnitAnimationMap::Select(const std::string& name,CMersenneTwister* random) const {
    auto* entry=Find(name);
    if (!entry) return nullptr;
    const auto& slot=(*entry)[1].mKind!=UnitAnimationSlot::Empty?(*entry)[1]:(*entry)[0];
    if (slot.mKind==UnitAnimationSlot::Pack) return slot.mPack->Select(random);
    return slot.mKind==UnitAnimationSlot::Raw?slot.mRaw:nullptr;
}
} // namespace Moho
