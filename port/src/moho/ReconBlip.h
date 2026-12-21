#pragma once
#include "Unit.h"
#include <vector>

namespace Moho {
// Native ownership for the original 52-byte record at 0x1544cd0.
struct SPerArmyReconInfo {
    unsigned mFlags=0;                                                        // +0x04
    bool mVisible=false;                                                      // +0x00
    RMeshBlueprint* mMesh=nullptr;                                            // +0x08
    std::shared_ptr<RScmResource> mScmResource{};                              // +0x0c
    std::array<std::shared_ptr<CAniPose>,2> mPoses{};                          // +0x14, +0x1c
    float mHealth=0,mMaxHealth=0,mBuildProgress=0;                                    // +0x24..0x2c
    bool mDead=false;                                                         // +0x30
};

class ReconBlip : public Entity {                                              // 0x136715c
public:
    gpg::RType* GetClass() const override;                                    // 0x67a7c0
    gpg::RRef GetDerivedObjectRef() override;                                 // 0x67a7e0
    using Entity::Entity;
    ReconBlip()=default;
    explicit ReconBlip(Sim&);                                                 // 0x67b6f0
    ReconBlip(Sim&,Unit&,bool fake);                                          // 0x67afd0
    ~ReconBlip() override;                                                    // 0x67b610
    static int InstanceCount();                                               // 0x682610
    bool IsFake() const { return mUnitConstant.mUnknown0C; }                   // +0x2f0
    void CheckForRemoval();                                                  // 0x67c1c0
    ReconBlip* AsBlip() override { return this; }                              // 0x67a800
    bool SelectTargetBone(int& index,TargetWaterSide) const;                 // 0x67bfc0, 0x67c040
    bool SelectTargetBone(int& index) const;                                  // 0x67bf80
    gpg::Vector3 TargetPosition(int index) const;                             // 0x67c0c0
    bool Flag2(unsigned index) const {                                        // 0x82c700
        return index<mPerArmy.size() && (mPerArmy[index].mFlags&4)!=0;
    }
    bool Flag4(unsigned index) const {                                        // 0x82c720
        return index<mPerArmy.size() && (mPerArmy[index].mFlags&16)!=0;
    }
    void RefreshIntel(const class CAiReconDBImpl&,const Unit&);              // 0x67eb40
    void SyncFromSource();                                                    // 0x67c320
    ScopedWeakPtr<Unit> mSource;                                               // +0x2cc
    gpg::Vector3 mOffset{};                                                    // +0x2d8
    bool mAttachedMobile=false;                                               // +0x372
    bool mFlags754[3]{};                                                      // +0x754
    std::vector<SPerArmyReconInfo> mPerArmy;                                  // +0x758
    bool mSourceMobile=false;                                                // +0x2d4
    SSTIUnitVariableData mUnitVariable;                                       // +0x308
    SSTIUnitConstantData mUnitConstant;                                       // +0x2e4
private:
    bool mCounted=false;
};
void SyncReconBlips(Sim&);                                                    // 0x680950
} // namespace Moho
