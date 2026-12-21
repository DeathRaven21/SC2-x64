#include "AiReconDB.h"
#include "EntitySet.h"
#include "ReconBlip.h"
#include "SimArmy.h"
#include "Unit.h"

namespace Moho {
SReconKey::SReconKey(Entity& source) : mSource(&source),mId(source.mConstant.mEntity) {}

ReconBlip* CAiReconDBImpl::FindBlip(Unit* unit) const {
    ScopedWeakPtr<Entity> guard(unit);
    auto id=unit ? unit->GetId().value:0u;
    auto it=mBlips.lower_bound(id);                                            // 0x681b00
    return it==mBlips.end() || it->first.mId.value!=id ? nullptr : it->second;
}

EntitySet CAiReconDBImpl::BlipsFor(Unit* unit) const {
    ScopedWeakPtr<Entity> guard(unit);
    EntitySet result;
    auto [first,last]=mBlips.equal_range(unit ? unit->GetId().value:0u);
    unsigned i=mArmy->mConstant.mIndex;
    for (auto it=first;it!=last;++it) {
        auto* b=it->second;
        if (b && (i>=b->mPerArmy.size() || !(b->mPerArmy[i].mFlags&32))) result.Insert(b);
    }
    return result;
}
} // namespace Moho
