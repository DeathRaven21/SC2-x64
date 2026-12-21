#pragma once
#include "IntelGrid.h"
#include "SimulationEnums.h"
#include <array>
#include <memory>

namespace Moho {
class Sim;
class IAiReconDB;
struct RUnitBlueprintIntel;

// One handle contributes to a shared grid. Removing the previous contribution
// must happen before overwriting its center or radius.
class CIntelPosHandle {                                                       // 0x1382fd8
public:
    using Vec=gpg::Vector3;
    CIntelPosHandle() : mRadius(0) {}                                         // 0x89f030
    CIntelPosHandle(std::shared_ptr<CIntelGrid>,unsigned);                     // 0x89d980
    CIntelPosHandle(const CIntelPosHandle&)=delete;
    CIntelPosHandle& operator=(const CIntelPosHandle&)=delete;
    virtual ~CIntelPosHandle();                                               // 0x89d9d0
    virtual void Add();                                                       // 0x89f1e0
    virtual void Remove();                                                    // 0x89f210
    void Enable();                                                            // 0x89dab0
    void Disable();                                                           // 0x89dad0
    void Set(const Vec&,unsigned);                                            // 0x89da50
    void Move(const Vec&,int tick);                                           // 0x89f270
    void Place(const Vec&,int tick);                                          // 0x89f320

    Vec mCenter{};
    unsigned mRadius;
    int mTick=0;
    bool mActive=false;
    float mDelay=0;
    std::shared_ptr<CIntelGrid> mGrid;
};

class CIntelCounterHandle final : public CIntelPosHandle {                    // 0x1382fe8
public:
    CIntelCounterHandle()=default;                                            // 0x89f070
    CIntelCounterHandle(Sim&,IAiReconDB&,EIntel,unsigned);                     // 0x89db60
    ~CIntelCounterHandle() override;                                           // 0x89dbd0
    void Add() override;                                                       // 0x89f650
    void Remove() override;                                                    // 0x89f780
    Sim* Simulation() const { return mSim; }
    IAiReconDB* Owner() const { return mOwner; }
    EIntel Type() const { return mType; }
private:
    friend struct IntelHandleArchive;
    void Apply(bool add);
    Sim* mSim=nullptr;
    IAiReconDB* mOwner=nullptr;
    EIntel mType=INTEL_None;
};

class CIntel {
public:
    CIntel()=default;                                                         // 0x89e050
    CIntel(Sim&,IAiReconDB&,const RUnitBlueprintIntel&);                      // 0x89dc50
    void Create(Sim&,IAiReconDB&,EIntel,unsigned radius);                      // 0x89e1d0
    void SetAvailable(EIntel,bool);                                            // 0x89e0c0
    bool Enabled(EIntel) const;                                                // 0x89e0d0
    void Enable(EIntel);                                                       // 0x89e0f0
    void Disable(EIntel);                                                      // 0x89e120
    void SetRadius(EIntel,unsigned);                                           // 0x89e150
    unsigned Radius(EIntel) const;                                             // 0x89e170
    void SetDelay(EIntel,float);                                               // 0x89e190
    float Delay(EIntel) const;                                                 // 0x89e1b0
    void Add();                                                                // 0x89e600
    void Move(const gpg::Vector3&,int);                                        // 0x89e620
    void Place(const gpg::Vector3&,int);                                       // 0x89e650

    std::array<std::unique_ptr<CIntelPosHandle>,9> mSensors;
    struct Flag { bool available=false,enabled=false; };
    std::array<Flag,5> mFlags{};
};
} // namespace Moho
