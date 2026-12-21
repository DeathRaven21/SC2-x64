#pragma once
#include "Blueprint.h"
#include "gpg/Geometry.h"
#include <vector>

namespace Moho {

class REntityCostumeOrnamentBlueprint {
public:
    std::string mBoneName,mOrnamentMesh;
    float mScale=1;
    gpg::Vector3 mOffset{};
    float mYaw=0,mPitch=0,mRoll=0;
};

class REntityCostumeBlueprint : public RBlueprint {
public:
    using RBlueprint::RBlueprint;                                             // 0x561600
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<REntityCostumeBlueprint>(); }
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
    void PostLoad() override {}                                               // 0x5617b0
    bool HasCategory(const std::string&) const;                               // 0x561750

    std::string mEntityMesh;
    std::vector<std::string> mCostumeCategories;
    std::vector<REntityCostumeOrnamentBlueprint> mOrnaments;
};

class REntityCostumeSetEntryBlueprint {
public:
    std::string mCostumeName;
    std::vector<std::string> mRequiredUnitCategories,mDisallowedUnitCategories,mBuffs;
};

class REntityCostumeSetBlueprint : public RBlueprint {
public:
    using RBlueprint::RBlueprint;                                             // 0x561db0
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<REntityCostumeSetBlueprint>(); }
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
    void PostLoad() override {}                                               // 0x561e40

    std::vector<REntityCostumeSetEntryBlueprint> mCostumes;
};

void COSTUME_RegisterReflection();
} // namespace Moho
