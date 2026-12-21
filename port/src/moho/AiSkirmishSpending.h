#pragma once
#include "AiSkirmishResourceManager.h"
#include "CommandCosts.h"
#include "gpg/Geometry.h"

namespace Moho {
class AiSkirmishBase;
class CAiBrain;
class RAiSkirmishArchetypeBlueprint;

// The spending methods of the strategic manager. The map indexes bases
// owned by the planner, and the army's economy remains authoritative.
class AiSkirmishSpending : public ICommandSpending {
public:
    using Type=ESkirmishResourceType;
    using Resource=EEconResource;
    AiSkirmishSpending(CAiBrain&,Sim&);
    void ApplyPlan(const RAiSkirmishArchetypeBlueprint&);                      // 0x95fb60
    AiSkirmishBase* FindBase(const char* name) const;                          // 0x960bd0
    bool HasBaseAt(const gpg::Vector3&) const;                                 // 0x960c70
    void GiveRemainder(AiSkirmishBase* base=nullptr);                         // 0x965c50, 0x965d70

    void RecordIncome(const SEconValue&) override;                             // 0x965e90
    void Record(Unit&,const SEconValue&) override;                             // 0x965fc0
    void AdjustPercent(Type,Resource,float);                                   // 0x966140
    void SetPercentFromCap(Type,Resource,float);                               // 0x966200
    void SetPercent(Type,Resource,float);                                      // 0x9662c0
    void SetCap(Type,Resource,float);                                          // 0x966320
    void AdjustWeight(const char* name,float delta);                           // 0x966370
    void PrintResourceData() const;                                           // 0x966400
    bool MatchesEconomy(float tolerance) const;                                // 0x966420

    CAiBrain* mBrain=nullptr;                                                          // +0x4c
    std::map<std::string,AiSkirmishBase*> mBases;                              // +0x54
    std::unique_ptr<AiSkirmishResourceManager> mResources;                    // +0x7c
protected:
    AiSkirmishSpending()=default;
    explicit AiSkirmishSpending(CAiBrain& brain)
        : mBrain(&brain),mResources(std::make_unique<AiSkirmishResourceManager>()) {}
private:
    const SEconValue& Stored() const;
};
} // namespace Moho
