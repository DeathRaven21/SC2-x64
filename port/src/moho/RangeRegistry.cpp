#include "RangeRegistry.h"
#include "WeaponBlueprint.h"

namespace Moho {
std::unique_ptr<RangeExtractor>& RangeRegistry::Slot(Entries& values,const std::string& name) {
    auto at=values.lower_bound(name);
    if (at==values.end() || name<at->first) {
        CheckSize(values.size());
        at=values.try_emplace(at,name);
    }
    return at->second;
}

RangeRegistry::RangeRegistry() {
    Slot(entries,"AllMilitary")=std::make_unique<CombinedMilitaryExtractor>();
    Slot(entries,"DirectFire")=std::make_unique<WeaponExtractor>(UWRC_DirectFire);
    Slot(entries,"IndirectFire")=std::make_unique<WeaponExtractor>(UWRC_IndirectFire);
    Slot(entries,"AntiAir")=std::make_unique<WeaponExtractor>(UWRC_AntiAir);
    Slot(entries,"AntiNavy")=std::make_unique<WeaponExtractor>(UWRC_AntiNavy);
    Slot(entries,"Defense")=std::make_unique<CountermeasureExtractor>();
    Slot(entries,"Miscellaneous")=std::make_unique<MiscellaneousExtractor>();
    Slot(entries,"AllIntel")=std::make_unique<IntelExtractor>();
    Slot(entries,"Shields")=std::make_unique<ShieldExtractor>();
    Slot(entries,"Radar")=std::make_unique<RadarExtractor>();
    Slot(entries,"Sonar")=std::make_unique<SonarExtractor>();
    Slot(entries,"Omni")=std::make_unique<OmniExtractor>();
    Slot(entries,"CounterIntel")=std::make_unique<CounterIntelExtractor>();
    Slot(entries,"Maximum")=std::make_unique<WeaponExtractor>(UWRC_Maximum);
    Slot(entries,"WaypointAbility")=std::make_unique<WaypointAbilityExtractor>();
}

RangeRegistry::~RangeRegistry() {
    // Extractors are released in key order before freeing the tree nodes.
    for (auto& entry:entries) entry.second.reset();
}

const RangeRegistry& RangeRegistry::Get() {
    static const RangeRegistry registry;
    return registry;
}

const RangeExtractor* RangeRegistry::Find(const std::string& name) const {
    auto it=entries.find(name);
    return it!=entries.end()?it->second.get():nullptr;
}
} // namespace Moho
