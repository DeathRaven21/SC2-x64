#pragma once
#include "CommandUnits.h"
#include "gpg/RPointerType.h"
#include <algorithm>

namespace Moho {
struct EntitySet : EntitySetBase {
    Entity** LowerBound(Entity* entity) {                                    // 0x689060
        return std::lower_bound(mMembers.begin(),mMembers.end(),entity,Before);
    }
    bool Contains(Entity* entity) const {                                      // 0x6ee6a0
        auto it=std::lower_bound(mMembers.begin(),mMembers.end(),entity,Before);
        return it!=mMembers.end() && *it==entity;
    }
    std::pair<Entity**,bool> Insert(Entity* entity) {                          // 0x681f00
        if (!entity) throw std::invalid_argument("null entity set entry");
        auto pos=LowerBound(entity);
        if (pos!=mMembers.end() && *pos==entity) return {pos,false};
        auto offset=pos-mMembers.begin();
        mMembers.InsertRange(pos,&entity,&entity+1);
        return {mMembers.begin()+offset,true};
    }
};
struct WeakEntitySet : EntitySet {};
using UnitSet=CommandUnits;
struct WeakUnitSet : UnitSet {};

// Registers EntitySetBase, EntitySet, UnitSet, both weak forms and the two
// nested vectors. Members are unowned and must be registered independently.
void ENTITYSET_RegisterReflection();
} // namespace Moho

namespace gpg {
template<> inline constexpr const char* PointerDescriptor<Moho::Entity> = ".PAVEntity@Moho@@";
} // namespace gpg
