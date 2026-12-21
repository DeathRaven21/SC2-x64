#pragma once
#include "DrawMath.h"
#include "RandomStream.h"
#include "gpg/RType.h"
#include "gpg/fastvector.h"
#include <cstdint>

namespace Moho {

class REmitterCurveKey : public gpg::RObject {
public:
    float mX=0, mY=0, mZ=0;
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<REmitterCurveKey>(); } // 0x567550
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }            // 0x567570
};

class REmitterBlueprintCurve : public gpg::RObject {
public:
    float mXRange=0;
    std::vector<REmitterCurveKey> mKeys;
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<REmitterBlueprintCurve>(); } // 0x55ba00
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }            // 0x55ba20
};

// Runtime keys hold the sample time, central value and full random spread.
struct SEfxCurve {
    draw::Point2 mMinimum{},mMaximum{};
    gpg::fastvector_n<gpg::Vector3,1> mKeys;                                  // 0x73f520 / 0x73f540

    void Assign(const REmitterBlueprintCurve&);                                // 0x567d90
    double Evaluate(float x,CMersenneTwister& random) const;                    // 0x567870
    double Evaluate(float x) const;
    bool IsConstant() const;                                                   // 0x567820
    float Peak() const;                                                        // 0x567a70
    draw::Point2 Range() const { return mMaximum-mMinimum; }                    // 0x567a00
    void RecalculateBounds();                                                   // 0x567a20
    void SetRange(float lo,float hi);                                           // 0x567ab0
    void Replace(unsigned index,gpg::Vector3);                                  // 0x567b90
    void Erase(unsigned index);                                                 // 0x567c30
    void Insert(gpg::Vector3);                                                  // 0x567c90
    const gpg::Vector3* Nearest(draw::Point2) const;                            // 0x567ce0
};

// This generator is independent of the UI and sound shared stream.
CMersenneTwister EFX_CreateRandom(int64_t unixSeconds,uint32_t ticks);          // 0x1063100
void EFX_RegisterCurveReflection();

} // namespace Moho
