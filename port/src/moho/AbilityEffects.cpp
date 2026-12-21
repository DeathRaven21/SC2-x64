#include "AbilityEffects.h"
#include "AbilityTypes.h"
#include "Sim.h"
#include "SimArmy.h"
#include "Unit.h"
#include <stdexcept>

namespace Moho {
namespace {
IEffectManager& Manager(Sim& sim) {
    if (!sim.mEffects) throw std::logic_error("ability requires an effect manager");
    return *sim.mEffects;
}
} // namespace

void EmitAbilityEffects(Sim& sim,Unit& unit,
                        const std::vector<RAbilityBlueprintEffectDefinition>& definitions,
                        AbilityEffects* saved) {
    for (const auto& source:definitions) {
        // Snapshot each entry before calling the effect service, as in 0x54ad00.
        auto def=source;
        int army=def.mUseOwnerArmy && unit.mArmy ? int(unit.mArmy->mConstant.mIndex) : -1;
        for (const auto& emitter:def.mEmitters) {
            auto create=[&](int bone) {
                auto& manager=Manager(sim);
                auto* effect=def.mAttached ?
                    manager.CreateAttached(unit,bone,emitter.c_str(),army,true):
                    manager.CreateDetached(unit,bone,emitter.c_str(),army,true);
                if (effect && def.mScale!=1.f) effect->SetParameter(0x12,def.mScale);
                if (saved) InsertWeak(*saved,saved->size(),1,ScopedWeakPtr<IEffect>(effect));
            };
            if (def.mBones.empty()) create(-2);
            else for (const auto& name:def.mBones) create(unit.FindBone(name.c_str()));
        }
    }
}

void RemoveAbilityEffects(Sim& sim,AbilityEffects& effects) {
    for (auto& effect:effects)
        if (auto* live=effect.Get()) Manager(sim).Destroy(*live);
    effects.clear();
}
} // namespace Moho
