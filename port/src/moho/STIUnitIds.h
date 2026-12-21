#pragma once
#include "STIStates.h"
#include "gpg/fastvector.h"

namespace Moho {

// Three lists in SSTIUnitVariableData at +0xf0, +0x120 and +0x150.
using STIUnitIds=gpg::fastvector_n<EntId,8>;

inline void AppendUnitId(STIUnitIds& out,EntId id) {                         // 0x7a1f40
    if (out.mEnd==out.mCapacity) out.InsertRange(out.end(),&id,&id+1);
    else *out.mEnd++=id;
}

// 0x79f150. The caller supplies the entity ID accessor (+0x40 on x86).
// Each weak link is resolved at the point of use. Keep order and duplicates.
template<class Links,class GetId>
void AppendUnitIds(STIUnitIds& out,const Links& links,GetId getId) {
    for (const auto& link:links)
        if (auto* target=link.Get()) AppendUnitId(out,getId(*target));
}

} // namespace Moho
