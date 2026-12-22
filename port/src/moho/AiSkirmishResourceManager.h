#pragma once
#include "CommandUnits.h"
#include "Economy.h"
#include "SkirmishEnums.h"
#include "STIStates.h"
#include <map>
#include <memory>

namespace Moho {
class Sim;
class CAiBrain;

struct AiResourceTypeManager {                                                // 0x952ee0
    EEconResource mType=ECON_ENERGY;                                         // +0x04
    std::map<ESkirmishResourceType,float> mStored,mPercent,mCaps;              // +0x08,+0x14,+0x20
    bool MoreStored(ESkirmishResourceType,ESkirmishResourceType) const;         // 0x953360
    float mDemand=0,mProduction=0;                                               // +0x2c,+0x30
};

struct AiResourceReservation {
    ESkirmishResourceType mType=ESKIRMISHRES_Defense;
    float mMassSlush=0,mMass=0,mEnergySlush=0,mEnergy=0;
};

class AiSkirmishResourceManager {
public:
    using Type=ESkirmishResourceType;
    using Resource=EEconResource;
    AiSkirmishResourceManager()=default;                                      // 0x9533e0
    explicit AiSkirmishResourceManager(Sim& sim);                             // 0x953500
    AiSkirmishResourceManager(const AiSkirmishResourceManager&)=delete;
    AiSkirmishResourceManager& operator=(const AiSkirmishResourceManager&)=delete;

    void AddResource(Resource);                                               // 0x9538a0
    void AddType(Type,Resource,float percent,float cap);                       // 0x953920
    void SetPercent(Type,Resource,float);                                      // 0x9539d0
    void AdjustPercent(Type,Resource,float);                                   // 0x953c60
    void SetCap(Type,Resource,float);                                          // 0x953ca0
    void SetPercentFromCap(Type,Resource,float);                               // 0x953de0
    void Credit(float amount,Type,Resource);                                   // 0x953e20
    void DebitSlush(float amount,Resource);                                    // 0x953e90
    void Distribute(float amount,Resource);                                    // 0x953eb0
    float Spend(float amount,Type,Resource);                                   // 0x954180
    float Spend(float amount,Type,Resource,float& direct,float& slush);        // 0x9541b0
    float Stored(Type,Resource) const;                                         // 0x9548a0
    void Reconcile(float total,Resource);                                      // 0x954910
    void FillCaps(Resource);                                                  // 0x954a70
    void Reserve(const Unit&,float mass,float energy,Type);                    // 0x954ce0
    void Release(const Unit&);                                                // 0x954dd0
    void Release(EntId);                                                      // 0x954e70
    float Reserved(const Unit&,Resource) const;                                // 0x954f00
    void Prune();                                                             // 0x954f60
    void DrawResourceData(const CAiBrain&);                                   // 0x955d60
    void PrintResourceData() const;                                           // 0x955100
    void AddFactory(Unit&);                                                   // 0x955660
    void RemoveFactory(Unit&);                                                // 0x955680
    void RefreshFactoryDemand();                                              // 0x9556c0
    SEconValue FactoryDemand() const;                                          // 0x9557f0
    void AddProducer(Unit&);                                                  // 0x955840
    void RemoveProducer(Unit&);                                               // 0x955860
    void RefreshProduction();                                                 // 0x9558a0
    SEconValue Production() const;                                             // 0x955b80
    float Available(Type,Resource) const;                                      // 0x955bd0
    float Reserved(Resource) const;                                            // 0x955d00

    // Budgets are tracked separately in the archive. Each key owns its
    // original allocation, including when a borrowed reference loads first.
    std::map<Resource,std::unique_ptr<AiResourceTypeManager>> mBudgets;         // +0x08
    std::map<unsigned,AiResourceReservation> mReservations;                    // +0x14
    Sim* mSim=nullptr;                                                        // +0x20
    CommandUnits mFactories,mProducers;                                      // +0x28,+0x50
private:
    friend class AiSkirmishStrategicManager;
    void Initialize(Sim&);
};
} // namespace Moho
