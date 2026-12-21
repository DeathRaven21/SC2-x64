#pragma once

namespace Moho {
class RProjectileBlueprint;
enum EProjectileImpactEvent : int {};

class CProjectileAttributes {                                                 // 0x1550cf8
public:
    CProjectileAttributes()=default;                                          // 0x789470
    explicit CProjectileAttributes(const RProjectileBlueprint& bp)
        : mBlueprint(&bp) {}                                                  // 0x7894a0
    static void RegisterReflection();

    float MaxZigZag() const;                                                  // 0x7894c0
    float ZigZagFrequency() const;                                            // 0x7894e0
    float DetonateAboveHeight() const;                                        // 0x789500
    float DetonateBelowHeight() const;                                        // 0x789520

    const RProjectileBlueprint* mBlueprint=nullptr;
    float mMaxZigZag=-1,mZigZagFrequency=-1;
    float mDetonateAboveHeight=-1,mDetonateBelowHeight=-1;
};
} // namespace Moho
