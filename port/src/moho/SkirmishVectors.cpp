#include "SkirmishVectors.h"
#include "gpg/RVectorType.h"

namespace Moho {
namespace {
template<class T,bool nested=false>
void Register(const char* name) {
    const auto item=std::string("V")+name+"@Moho@@";
    const auto vector="V?$vector@"+item+"V?$allocator@"+item+"@std@@@std@@";
    gpg::RTYPE_RegisterVector<T>((".?A"+vector).c_str());
    if constexpr (nested) {
        const auto outer=".?AV?$vector@"+vector+"V?$allocator@"+vector+"@2@@std@@";
        gpg::RTYPE_RegisterVector<std::vector<T>>(outer.c_str());
    }
}
} // namespace

void SKIRMISH_RegisterVectors() {
    SKIRMISH_RegisterTypes();
    Register<RAiSkirmishCondition,true>("RAiSkirmishCondition");               // 0x589170, 0x5891e0
    Register<RSkirmishFactoryPlatoon,true>("RSkirmishFactoryPlatoon");         // 0x5892c0, 0x589330
    Register<RAiSkirmishEventBlueprint>("RAiSkirmishEventBlueprint");          // 0x5893a0
    Register<RArchetypeResearchPlan>("RArchetypeResearchPlan");                // 0x589410
    Register<RArchetypeEconomyItem>("RArchetypeEconomyItem");                  // 0x589480
    Register<RArchetypeNeuralPlatoonItem>("RArchetypeNeuralPlatoonItem");      // 0x5894f0
}
} // namespace Moho
