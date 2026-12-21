#pragma once
#include <stdexcept>
#include <string>
#include <vector>

namespace Moho {
class CAiBrain;
class RAiSkirmishItemBlueprint;
class Unit;

class AiSkirmishItemActions {
public:
    virtual ~AiSkirmishItemActions()=default;
    virtual bool CanApply(Unit&)=0;                                          // +0x08
    virtual void Form(CAiBrain&) { throw std::logic_error("not a skirmish form action"); } // +0x0c
    virtual void Apply(Unit&,CAiBrain&)=0;                                   // +0x10
};

// Active instances are either private to one skirmish item or counted
// against the shared key in the owning brain's manager.
class AiSkirmishItem {
public:
    AiSkirmishItem()=default;
    virtual ~AiSkirmishItem()=default;
    AiSkirmishItem(CAiBrain&,const char* base,const RAiSkirmishItemBlueprint&); // 0x9478f0,0x9493f0
    bool ConditionsMet(Unit& unit) { return ConditionsMet(&unit); }
    bool ConditionsMet(Unit*);                                                // 0x947ab0
    bool CanApply(Unit&);
    void Apply(Unit&,CAiBrain&);
    void Form(CAiBrain&);
    void AddInstance();                                                       // 0x947fa0
    void RemoveInstance();                                                    // 0x947ff0

    CAiBrain* mBrain=nullptr;                                                 // +0x04
    bool mShared=false;                                                      // +0x45
    const RAiSkirmishItemBlueprint* mBlueprint=nullptr;                       // +0x48
    int mCount=0;                                                            // +0x5c
    std::string mName;                                                        // +0x08
    int mPriority=-1;                                                        // +0x40
    bool mValid=false;                                                       // +0x44
    std::vector<std::vector<unsigned>> mConditions;                           // +0x4c
    int mStarts=0;                                                            // +0x60
    AiSkirmishItemActions* mActions=nullptr;                                  // borrowed
    std::string mBaseName;                                                    // +0x24
};

// The three item classes add no fields. Their distinct dynamic types travel
// with the owning manager and with borrowed unit and platoon links.
class AiSkirmishEngineerItem : public AiSkirmishItem {
public:
    using AiSkirmishItem::AiSkirmishItem;
};
class AiSkirmishFactoryItem : public AiSkirmishItem {
public:
    using AiSkirmishItem::AiSkirmishItem;
};
class AiSkirmishFormItem : public AiSkirmishItem {
public:
    using AiSkirmishItem::AiSkirmishItem;
};
} // namespace Moho
