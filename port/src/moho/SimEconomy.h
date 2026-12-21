#pragma once
#include "Economy.h"
#include "gpg/DListNode.h"
#include <memory>

namespace Moho {
class CEconomy;
class Sim;

class CEconStorage {
public:
    CEconStorage(CEconomy&,SEconValue);                                       // 0x8a4e50
    CEconStorage(const CEconStorage&)=delete;
    ~CEconStorage();                                                          // 0x8a4e80
    const SEconValue& Get() const { return mValue; }                          // 0x8a34e0
    void Set(SEconValue);                                                     // 0x8a4e90
private:
    friend struct SimEconomyArchive;
    CEconStorage() : mOwner(nullptr) {}                                       // 0x8a5100
    void Adjust(int sign);                                                    // 0x8a4ed0
    CEconomy* mOwner;
    SEconValue mValue;
};

class CEconomy {
public:
    CEconomy()=default;                                                       // 0x8a2f60
    CEconomy(Sim*,unsigned index,SEconValue stored);                          // 0x8a3020
    ~CEconomy() { mRequests.Unlink(); }                                       // 0x8a31b0
    CEconomy(const CEconomy&)=delete;

    void Update();                                                             // 0x8a3530
    SEconValue StorageLimits() const;                                          // 0x72bfb0
    void Give(SEconValue,bool alsoRecord);                                    // 0x8a31f0
    void Refund(SEconValue,bool built);                                       // 0x8a3260
    SEconValue Take(SEconValue);                                               // 0x8a33c0
    void AddValue50(SEconValue);                                              // 0x8a34b0
    void SetStorage(SEconValue);                                              // 0x8a34f0
    void SetMaxStorage(EEconResource,unsigned long long);                     // 0x8a33a0
    static unsigned long long StorageAmount(float);

    Sim* mSim=nullptr;
    unsigned mArmyIndex=~0u;
    SEconValue mGiven,mRecorded;                                              // +0x08, +0x14
    SEconTotals mTotals;                                                      // +0x20
    std::unique_ptr<CEconStorage> mStorage;                                   // +0x74
    bool mSharing=true;                                                       // +0x78
    gpg::DListNode mRequests;                                                 // +0x7c
};
} // namespace Moho
