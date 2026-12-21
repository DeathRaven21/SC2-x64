#include "EntityHull.h"
#include "Entity.h"
#include "EntitySpatial.h"
#include "../gpg/FloatMath.h"

namespace Moho {
namespace {
using gpg::Sphere;
Sphere Load(const Sphere& s) {
    using gpg::LoadX87;
    return {{LoadX87(s.center.x),LoadX87(s.center.y),LoadX87(s.center.z)},LoadX87(s.radius)};
}

// Both growth copies and forward shifts load each component through x87.
Sphere* Copy(const Sphere* first,const Sphere* last,Sphere* dest) {             // 0x765f90, 0x766f30
    while (first!=last) *dest++=Load(*first++);
    return dest;
}
} // namespace

void EntityHull::GrowInsert(std::size_t capacity,Sphere* pos,const Sphere* first,const Sphere* last) {
    // The three source ranges may refer to the old storage. Apply the x87
    // conversions to the destination after fastvector has copied all three.
    gpg::fastvector<Sphere>::GrowInsert(capacity,pos,first,last);
    Copy(mStart,mEnd,mStart);
}
void EntityHull::reserve(std::size_t n) {
    if (n>capacity()) GrowInsert(n,mStart,mStart,mStart);
}
Sphere* EntityHull::EraseRange(Sphere* first,Sphere* last) {
    if (first!=last) mEnd=Copy(last,mEnd,first);
    return first;
}
void EntityHull::resize(std::size_t n,const Sphere& fill) {
    if (n<size()) EraseRange(mStart+n,mEnd);
    else if (n>size()) {
        auto value=Load(fill);
        reserve(n);
        while (size()<n) *mEnd++=value;
    }
}

// Local samples of the hull before rotation by the body transform. The
// order of the corners affects the sum of the contact impulses.
void EntityHull::Sample(const Entity& entity) {
    auto* shape=entity.mSpatial ? entity.mSpatial->collision.get():nullptr;
    if (!shape) return;
    auto offset=shape->GetOffset();
    if (auto* box=shape->GetBox()) {
        auto lo=offset-box->extent;
        auto hi=box->extent+offset;
        resize(8);
        for (unsigned i=0;i<8;++i)
            (*this)[i]={{i&1?hi.x:lo.x,i&2?hi.y:lo.y,i&4?hi.z:lo.z},0};
        return;
    }
    if (auto* sphere=shape->GetSphere()) {
        resize(1);
        (*this)[0]={offset,sphere->radius};
    }
}

} // namespace Moho
