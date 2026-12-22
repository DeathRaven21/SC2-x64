#pragma once
#include "SkirmishTypes.h"
#include "Task.h"
#include "SimVectorCount.h"
#include <algorithm>
#include <functional>
#include <memory>

namespace Moho {
class CAiBrain;
class AiConstructionUtility;
class RAiSkirmishItemBlueprint;
class Unit;

// Both the reflected pointer array and the task's owning array use four-byte
// slots in the original. Preserve its insertion limit and growth at 0x92c050.
template<class Pointer>
void ReserveConditionSlots(std::vector<Pointer>& slots,std::size_t extra) {
    auto n=SimVectorCount<4>(slots.size()+SimVectorCount<4>(extra));
    if (n<=slots.capacity()) return;
    auto growth=slots.capacity()+slots.capacity()/2;
    slots.reserve(growth<=0x3fffffffu ? std::max(growth,n):n);
}

bool NextConditionUnitId(const std::string& ids,std::size_t& offset,std::string& token);

struct AiSkirmishConditionStatus {
    gpg::RType* GetClass() const { return gpg::RTYPE_Of<AiSkirmishConditionStatus>(); }
    gpg::RRef GetDerivedObjectRef() { return {this,GetClass()}; }
    ESkirmishConditionType GetType() const { return mType; }                 // 0x927850
    static bool OnDemand(ESkirmishConditionType);                              // 0x928310
    std::string Name() const;                                                 // 0x927860
    bool Evaluate(CAiBrain&,Unit*);
    bool EvaluateArea(CAiBrain&,Unit*) const;
    bool EvaluateRule(CAiBrain&,Unit*) const;                                 // 0x928c50
    bool Matches(const char* base,const RAiSkirmishCondition&,                 // 0x928530
                 const RAiSkirmishItemBlueprint&,const AiConstructionUtility&) const;

    RAiSkirmishCondition mSpec;                                               // +0x08
    ESkirmishConditionType mType=ESkirmishConditionType(68);                  // +0xe8
    bool mResult=false;                                                       // +0xec
    std::string mBase;                                                        // +0xf0
    const RAiSkirmishItemBlueprint* mItem=nullptr;                            // +0x10c
    bool mOnDemand=false;                                                     // +0x110
    std::function<bool(CAiBrain&,Unit*)> mEvaluate;                           // 0x928c50
};

class AiSkirmishConditions : public CTask {
public:
    using Evaluator=std::function<bool(CAiBrain&,Unit*)>;
    gpg::RType* GetClass() const { return gpg::RTYPE_Of<AiSkirmishConditions>(); }
    gpg::RRef GetDerivedObjectRef() { return {this,GetClass()}; }
    unsigned Add(const RAiSkirmishCondition&,const RAiSkirmishItemBlueprint&, // 0x927b90
                 Evaluator={});
    unsigned Register(const char* base,const RAiSkirmishCondition&,            // 0x927cd0
                      const RAiSkirmishItemBlueprint&,const AiConstructionUtility&,Evaluator={});
    bool Status(unsigned index,Unit* unit);                                   // 0x927f20
    AiSkirmishConditions();                                                   // 0x9278e0
    explicit AiSkirmishConditions(CAiBrain&);                                 // 0x927980
    int Execute() override;                                                   // 0x927fc0
    void QueryNext();                                                         // 0x928090

    CAiBrain* mBrain=nullptr;                                                 // +0x18
    std::vector<std::unique_ptr<AiSkirmishConditionStatus>> mEntries;          // +0x1c
    std::vector<unsigned> mCached,mQueries;                                   // +0x2c,+0x3c
    unsigned mPeriod=50;                                                      // +0x4c
    unsigned mNextCached=0,mNextQuery=0;                                      // +0x50,+0x54
private:
    unsigned Append(const char*,const RAiSkirmishCondition&,const RAiSkirmishItemBlueprint&,Evaluator);
};
} // namespace Moho
