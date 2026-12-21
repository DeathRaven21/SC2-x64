#pragma once

namespace Moho {

enum EEconResource : int { ECON_ENERGY=0, ECON_MASS=1, ECON_RESEARCH=2 };
struct SEconValue {
    float mEnergy=0,mMass=0,mResearch=0;
    float& operator[](int i) { return i==0 ? mEnergy : i==1 ? mMass : mResearch; }
    float operator[](int i) const { return i==0 ? mEnergy : i==1 ? mMass : mResearch; }
};
struct SEconTotals {
    unsigned long long mTotals[3]{};
    SEconValue mValues[5]{};

    // Adding the sign bit back on x87 rounds the unsigned result to 53 bits.
    double Total(EEconResource r) const {                                      // 0x651af0
        return unsigned(r)<3 ? double(mTotals[r]) : 0.;
    }
};

enum EReconFlags : int {
    RECON_None=0,RECON_Radar=1,RECON_Sonar=2,RECON_Omni=4,RECON_LOSNow=8,
    RECON_LOSEver=16,RECON_KnownFake=32,RECON_MaybeDead=64,
    RECON_Exposed=28,RECON_AnyPing=7,RECON_RadarSonar=3,RECON_AnySense=15
};

void ECON_RegisterReflection();
} // namespace Moho
