#pragma once
#include "StatValues.h"
#include "Task.h"
#include "gpg/RPointerType.h"
#include <list>
#include <map>
#include <memory>

namespace Moho {
class RUnitBlueprint;
class CAiBrain;
class CScriptObject;
struct EntityCategory;
struct STrigger;
enum ETriggerOperator : int;

class CArmyStatItem : public StatItem {
public:
    explicit CArmyStatItem(const char* name="Root") : StatItem(name) {}       // 0x63d980
    ~CArmyStatItem() override=default;                                       // 0x63da00, 0x63da50
    using StatItem::Add;
    void Add(float delta);                                                   // 0x651930
    float GetBlueprintStat(const EntityCategory&) const;                      // 0x822110

    void WriteBlueprintFields(StatTableSink&) const;                         // 0x821fa0

    // Blueprint keys belong to the simulation's rules.
    std::map<const RUnitBlueprint*,float> mByBlueprint;                        // +0xa8
};

class CArmyStats final : public Stats<CArmyStatItem> {
public:
    explicit CArmyStats(CAiBrain* owner=nullptr);                             // 0x80ae40
    ~CArmyStats();                                                             // 0x8119a0, 0x80af00, 0x80aed0
    void Remove(const char* path) override;                                    // 0x822510, 0x817630
    CAiBrain* Owner() const;
    // GetItem is the integer lookup inherited from Stats.
    CArmyStatItem* GetFloatItem(const char* path);                            // 0x64fac0
    CArmyStatItem* GetStringItem(const char* path);                           // 0x81a750, 0x81b070
    CArmyStatItem* CachedInt(const char* path);                               // 0x64fbe0
    CArmyStatItem* CachedFloat(const char* path);                             // 0x64fd20
    CArmyStatItem* CachedString(const char* path);                            // 0x819810
    CArmyStatItem* Find(const char* path);                                    // 0x8223f0
    void Set(const char* path,int value);                                    // 0x64e0b0
    void Set(const char* path,float value);                                  // 0x64e0f0
    void Set(const char* path,const std::string& value);                      // 0x817a70
    void Add(const char* path,int delta);                                    // 0x64e130
    void Add(const char* path,float delta);                                  // 0x64e160
    void SetGreaterOf(const char* path,int value);                           // 0x64e190
    void SetGreaterOf(const char* path,float value);                         // 0x64e1e0

    // Blueprint and trigger operations run on the simulation thread.
    void AddBlueprintStat(const char* path,const RUnitBlueprint*,float delta); // 0x8223b0
    float GetBlueprintStat(const char* path,const EntityCategory&);             // 0x822610
    std::string ToXML(const std::string& prefix);                              // 0x8241c0
    std::shared_ptr<STrigger> FindTrigger(const char* name) const;              // 0x822640
    void EnsureTrigger(const char* name);                                     // 0x8226d0
    void AddTriggerCondition(const char* name,const char* path,ETriggerOperator,
                             float threshold,const EntityCategory&);          // 0x822880
    void RemoveTrigger(const char* name);                                     // 0x822a20
    void PollTriggers();                                                       // 0x822a80
    const auto& Triggers() const { ValidateCache(); return mTriggers; }

private:
    friend struct ArmyStatsSerializer;
    void ValidateCache() const;
    CArmyStatItem* Lookup(const char* path,EStatType type,bool create,bool cache);
    WeakPtr<CScriptObject> mOwner;                                             // +0x10
    mutable std::map<std::string,CArmyStatItem*> mCache;                              // +0x14
    mutable std::list<std::shared_ptr<STrigger>> mTriggers;                            // +0x20
    mutable std::uint64_t mCachedGeneration=0;
};

void ARMY_STATS_RegisterReflection();
} // namespace Moho

namespace gpg {
template<> inline constexpr const char* PointerDescriptor<Moho::CArmyStatItem> = ".PAVCArmyStatItem@Moho@@";
} // namespace gpg
