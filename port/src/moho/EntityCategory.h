// BVSet<const RBlueprint*,EntityCategoryHelper> (0x606980), x86 size 0x28.
// The helper's rules pointer is borrowed. Set operations preserve the left
// operand's helper, even when one or both sets have no members.
#pragma once
#include "BVIntSet.h"

namespace Moho {
class RBlueprint;
class RRuleGameRules;

struct EntityCategoryHelper {
    RRuleGameRules* mRules=nullptr;
};

struct EntityCategory {
    EntityCategoryHelper mHelper;
    BVIntSet mSet;

    struct Iterator {
        EntityCategoryHelper mHelper;
        BVIntSet::Iterator mOrdinal;
        bool operator!=(const Iterator& other) const { return mOrdinal!=other.mOrdinal; }
    };
    struct InsertResult { Iterator mIt; bool mInserted; };

    EntityCategory()=default;                                                  // 0x590a80
    EntityCategory(const EntityCategory&)=default;                             // 0x5909c0, 0x7d96c0
    EntityCategory& operator=(const EntityCategory&);                           // 0x590a20
    bool empty() const { return mSet.empty(); }                                // 0x606de0
    Iterator begin() { return {mHelper,mSet.begin()}; }                        // 0x606db0
    Iterator end() { return {mHelper,mSet.end()}; }                            // 0x606df0
    InsertResult Add(const RBlueprint&);                                       // 0x606e10
    EntityCategory& operator-=(const EntityCategory&);                          // 0x606d80
    EntityCategory& operator*=(const EntityCategory&);                          // 0x606da0
    EntityCategory operator+(const EntityCategory&) const;                     // 0x6081b0
    EntityCategory operator-(const EntityCategory&) const;                     // 0x608250
    EntityCategory operator*(const EntityCategory&) const;                     // 0x6082f0
};

void ENTITYCATEGORY_RegisterReflection();
} // namespace Moho
