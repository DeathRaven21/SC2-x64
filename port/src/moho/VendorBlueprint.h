#pragma once
#include "Blueprint.h"
#include <vector>

namespace Moho {
class RVendorCostumeItemBlueprint : public RBlueprint {
public:
    using RBlueprint::RBlueprint;                                              // 0x6220f0
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<RVendorCostumeItemBlueprint>(); }
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
    std::string mCostumeSet,mDisplayName,mIcon;
    float mPrice=-1.f;
};

class RVendorWeaponItemBlueprint : public RBlueprint {
public:
    using RBlueprint::RBlueprint;                                              // 0x6226a0
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<RVendorWeaponItemBlueprint>(); }
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
    std::string mWeaponLabel,mDisplayName,mIcon;
    float mPrice=-1.f;
};

class RVendorBlueprint : public RBlueprint {
public:
    using RBlueprint::RBlueprint;                                              // 0x622c50
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<RVendorBlueprint>(); }
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
    std::string mDisplayName,mIcon;
    std::vector<std::string> mCostumeItems,mWeaponItems;
};

void VENDOR_RegisterReflection();
} // namespace Moho
