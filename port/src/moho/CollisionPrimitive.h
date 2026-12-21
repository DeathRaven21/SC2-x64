#pragma once
#include "DrawBox.h"
#include "SpatialDB.h"

namespace Moho {

enum ECollisionShape : int { COLSHAPE_None=0, COLSHAPE_Box=1, COLSHAPE_Sphere=2 };

namespace draw {
gpg::AxisAlignedBox Enclose(const gpg::Sphere&);                              // 0x531d60
}

// The caller owns the enclosing result. Only the position and distance
// slots are written by the segment tests. The other overloads write depth.
struct CollisionHit {
    gpg::Vector3 position;
    float distance;
};

class CColPrimitiveBase : public SpatialBoundsSource {
public:
    using Vec=gpg::Vector3;
    using Box=draw::Box3f;
    using Sphere=gpg::Sphere;
    virtual gpg::AxisAlignedBox Bounds() const override=0;
    virtual const Sphere* GetSphere() const=0;
    virtual const Box* GetBox() const=0;
    virtual void SetPose(const draw::Pose&)=0;
    virtual Vec GetOffset() const=0;
    virtual void SetOffset(Vec)=0;
    virtual bool IntersectSegment(Vec start,Vec end,CollisionHit&) const=0;
    virtual bool IntersectBox(const Box&,float& depth) const=0;
    virtual bool IntersectSphere(const Sphere&,float& depth) const=0;
    virtual bool Contains(Vec point) const=0;
    virtual ~CColPrimitiveBase()=default;

    bool IntersectPrimitive(const CColPrimitiveBase& other,float& depth) const { // 0x76c040
        if (const auto* box=other.GetBox()) return IntersectBox(*box,depth);
        if (const auto* sphere=other.GetSphere()) return IntersectSphere(*sphere,depth);
        return false;
    }
};

template<class Shape>
class CColPrimitive : public CColPrimitiveBase {
public:
    CColPrimitive(const Shape&,Vec offset);
    gpg::AxisAlignedBox Bounds() const override;
    const Sphere* GetSphere() const override;
    const Box* GetBox() const override;
    void SetPose(const draw::Pose&) override;
    Vec GetOffset() const override;
    void SetOffset(Vec) override;
    bool IntersectSegment(Vec start,Vec end,CollisionHit&) const override;
    bool IntersectBox(const Box&,float& depth) const override;
    bool IntersectSphere(const Sphere&,float& depth) const override;
    bool Contains(Vec point) const override;
private:
    friend struct CollisionSerializer;
    struct ArchiveTag {};
    // 0x5303a0 and 0x530ee0 load the offset and sphere via scalar moves.
    // The serializer has already performed the x87 copy for a box.
    CColPrimitive(ArchiveTag,const Shape& shape,Vec offset) : mShape(shape),mOffset(offset) {}
    Shape mShape;
    Vec mOffset;
};

using DColPrimSphere=CColPrimitive<gpg::Sphere>;                               // 0x134c560
using DColPrimBox=CColPrimitive<draw::Box3f>;                                  // 0x134c5ec
extern template class CColPrimitive<gpg::Sphere>;
extern template class CColPrimitive<draw::Box3f>;

void COLLISION_RegisterReflection();

} // namespace Moho
