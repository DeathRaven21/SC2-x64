#pragma once
#include "UserFrame.h"
#include "WeaponBlueprint.h"

namespace Moho {
struct MauiKeyInput;

struct RangeRing {
    float x=0,z=0,minRadius=0,maxRadius=0;
};

// All references are borrowed for one query. The frame supplies both
// endpoints and attached entities, the unit supplies current attributes.
struct RangeSource {
    const UserUnit& unit;
    const UserFrameReceiver::Record& record;
    const UserOrderContext& orders;
    float fraction;
    const MauiKeyInput* keys=nullptr;

    gpg::Vector3 Position() const;                                            // 0x9ee4a0
    bool Weapon(WeaponRangeCategory,float& minimum,float& maximum) const;       // 0xab60a0
    bool Intel(float& omni,float& radar,float& sonar) const;                   // 0xab63f0
    bool Shield(float& radius) const;                                         // 0xab64d0
};

class RangeExtractor {
public:
    virtual ~RangeExtractor()=default;
    virtual bool Extract(RangeRing&,const RUnitBlueprint&,const gpg::Vector3&) const=0;
    virtual bool Extract(RangeRing&,const RangeSource&) const=0;
};

class WeaponExtractor final : public RangeExtractor {
public:
    explicit WeaponExtractor(WeaponRangeCategory kind) : category(kind) {}
    bool Extract(RangeRing&,const RUnitBlueprint&,const gpg::Vector3&) const override;
    bool Extract(RangeRing&,const RangeSource&) const override;
    WeaponRangeCategory category;
};

class CombinedMilitaryExtractor final : public RangeExtractor {
public:
    bool Extract(RangeRing&,const RUnitBlueprint&,const gpg::Vector3&) const override;
    bool Extract(RangeRing&,const RangeSource&) const override;
};

class CountermeasureExtractor final : public RangeExtractor {
public:
    bool Extract(RangeRing&,const RUnitBlueprint&,const gpg::Vector3&) const override;
    bool Extract(RangeRing&,const RangeSource&) const override;
};

class MiscellaneousExtractor final : public RangeExtractor {
public:
    bool Extract(RangeRing&,const RUnitBlueprint&,const gpg::Vector3&) const override;
    bool Extract(RangeRing&,const RangeSource&) const override;
};

class IntelExtractor final : public RangeExtractor {
public:
    bool Extract(RangeRing&,const RUnitBlueprint&,const gpg::Vector3&) const override;
    bool Extract(RangeRing&,const RangeSource&) const override;
};

class ShieldExtractor final : public RangeExtractor {
public:
    bool Extract(RangeRing&,const RUnitBlueprint&,const gpg::Vector3&) const override;
    bool Extract(RangeRing&,const RangeSource&) const override;
};

class RadarExtractor final : public RangeExtractor {
public:
    bool Extract(RangeRing&,const RUnitBlueprint&,const gpg::Vector3&) const override;
    bool Extract(RangeRing&,const RangeSource&) const override;
};

class SonarExtractor final : public RangeExtractor {
public:
    bool Extract(RangeRing&,const RUnitBlueprint&,const gpg::Vector3&) const override;
    bool Extract(RangeRing&,const RangeSource&) const override;
};

class OmniExtractor final : public RangeExtractor {
public:
    bool Extract(RangeRing&,const RUnitBlueprint&,const gpg::Vector3&) const override;
    bool Extract(RangeRing&,const RangeSource&) const override;
};

class CounterIntelExtractor final : public RangeExtractor {
public:
    bool Extract(RangeRing&,const RUnitBlueprint&,const gpg::Vector3&) const override;
    bool Extract(RangeRing&,const RangeSource&) const override;
};

class WaypointAbilityExtractor final : public RangeExtractor {
public:
    bool Extract(RangeRing&,const RUnitBlueprint&,const gpg::Vector3&) const override;
    bool Extract(RangeRing&,const RangeSource&) const override;
};
} // namespace Moho