#pragma once
#include "DrawBox.h"
#include "STIEntityVariable.h"

namespace Moho {
class REntityBlueprint;
class RUnitBlueprint;

// The render pose is cached per visible instance and invalidated by a new
// simulation transform. The current logical pose still controls picking offsets.
class UserBounds {
public:
    void SetScale(const SSTIEntityVariableData&,const RUnitBlueprint*);
    gpg::Vector3 Scale() const { return mScale; }
    void Invalidate() { mFraction=-1; }
    float Fraction() const { return mFraction; }
    VTransform Interpolate(const SSTIEntityVariableData&,float);               // 0xaaba30
    draw::Box3f Model(const SSTIEntityVariableData&,float,
                      const gpg::AxisAlignedBox* mesh);                        // 0xaac9f0
    draw::Box3f Selection(const SSTIEntityVariableData&,float,
                          const gpg::AxisAlignedBox* mesh,const REntityBlueprint*); // 0xaacb40
private:
    gpg::Vector3 mScale{1,1,1};
    float mFraction=-1;
    VTransform mTransform{};
};
} // namespace Moho
