#include "UnitReferences.h"
#include "AnimationManipulator.h"
#include "BlueprintType.h"
#include "ReconBlip.h"
#include "RWeakPtrType.h"
#include "gpg/RFastVectorType.h"

namespace Moho {
void UNIT_RegisterReferences() {
    Entity::RegisterReflection();
    BUILDERARM_RegisterTypes();
    static BlueprintType<ReconBlip> blip("ReconBlip",".?AVReconBlip@Moho@@",
        [](auto& t){ t.template Base<Entity>(); });                          // 0x67aef0, 0x6861f0
    static BlueprintType<CAnimationManipulator> player("CAnimationManipulator",
        ".?AVCAnimationManipulator@Moho@@",
        [](auto& t){ t.template Base<IAniManipulator>(); });                  // 0x716bd0, 0x71ad20
    gpg::RPointerType<ReconBlip>::Get();                                      // 0x683870
    gpg::RTYPE_RegisterFastVector<ReconBlip*>(                                // 0x7a7a00
        ".?AV?$fastvector@PAVReconBlip@Moho@@@gpg@@");
    static RWeakPtrType<CAnimationManipulator> link(                          // 0x7a7b60
        ".?AV?$WeakPtr@VCAnimationManipulator@Moho@@@Moho@@");
}

gpg::RType* ReconBlip::GetClass() const { return gpg::RTYPE_Of<ReconBlip>(); }
gpg::RRef ReconBlip::GetDerivedObjectRef() { return {this,GetClass()}; }
gpg::RType* CAnimationManipulator::GetClass() const {
    return gpg::RTYPE_Of<CAnimationManipulator>();
}
gpg::RRef CAnimationManipulator::GetDerivedObjectRef() { return {this,GetClass()}; }
} // namespace Moho
