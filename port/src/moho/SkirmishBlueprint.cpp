#include "SkirmishBlueprint.h"
#include "BlueprintType.h"
#include "GameRules.h"
#include "LuaTable.h"
#include "LuaTransfer.h"
#include <mutex>
extern "C" {
#include <lua.h>
}

namespace Moho {
using namespace gpg;

#define SKIRMISH_OBJECT(T) \
    RType* T::GetClass() const { return RTYPE_Of<T>(); } \
    RRef T::GetDerivedObjectRef() { return {this,GetClass()}; }
SKIRMISH_OBJECT(RAiSkirmishItemBlueprint)
SKIRMISH_OBJECT(RAiSkirmishEngineerBlueprint)
SKIRMISH_OBJECT(RAiSkirmishFactoryBlueprint)
SKIRMISH_OBJECT(RAiSkirmishFormBlueprint)
SKIRMISH_OBJECT(RAiSkirmishResponseBlueprint)
SKIRMISH_OBJECT(RAiSkirmishBaseBlueprint)
SKIRMISH_OBJECT(RAiSkirmishArchetypeBlueprint)
#undef SKIRMISH_OBJECT

// 0x57bbb0 is called by the engineer, factory and form registrations after
// normal reflected loading. Empty expressions preserve an existing set.
void RAiSkirmishItemBlueprint::ParseConditions(RRuleGameRules& rules) {
    for (auto& group:mConditions) {
        for (auto& condition:group) {
            if (!condition.mConditionCategoryStringOne.empty())
                condition.mConditionCategoryOne=rules.ParseCategory(condition.mConditionCategoryStringOne.c_str());
            if (!condition.mConditionCategoryStringTwo.empty())
                condition.mConditionCategoryTwo=rules.ParseCategory(condition.mConditionCategoryStringTwo.c_str());
        }
    }
}

void RAiSkirmishResponseBlueprint::LoadResponseData(const LuaObject& table) {
    auto field=LuaRawField(table,"ResponseData");
    if (!field.Push()) return;
    const bool assign=lua_toboolean(field.State(),-1)!=0;
    lua_pop(field.State(),1);
    if (assign) mResponseData=std::make_unique<LuaObject>(field);
}
void RAiSkirmishResponseBlueprint::CopyResponseData(LuaObject& target) const {
    std::lock_guard<gpg::TimedMutex> lock(mSpec->GetMutex());
    if (mResponseData) target=LuaCopyObject(*mResponseData,target.State());
}

namespace {
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
#define FIELD(name) t.Field<decltype(T::m##name)>(#name,offsetof(T,m##name),nullptr,0)
void Item(BlueprintType<RAiSkirmishItemBlueprint>& t) {                        // 0x57bed0
    using T=RAiSkirmishItemBlueprint;
    t.Base<RBlueprint>();
    FIELD(BasePriority);
    FIELD(AnnounceItem);
    FIELD(InstanceCount);
    FIELD(MaxInstanceCount);
    FIELD(MinDifficultyLevel);
    FIELD(AnnounceFail);
    FIELD(SkirmishResourceType);
    FIELD(DebugItem);
    FIELD(ItemGroups);
    FIELD(SharedInstanceCount);
    FIELD(Conditions);
}
void Engineer(BlueprintType<RAiSkirmishEngineerBlueprint>& t) {                // 0x57c670
    using T=RAiSkirmishEngineerBlueprint;
    t.Base<RAiSkirmishItemBlueprint>();
    FIELD(BuilderIds);
    FIELD(UnitToBuild);
    FIELD(PlatoonBehavior);
    FIELD(BuildLocation);
    FIELD(ThreatType);
    FIELD(NumThreatRings);
    FIELD(ThreatMinimum);
    FIELD(ThreatMaximum);
    FIELD(CategoryCheck);
    FIELD(CategoryCheckRadius);
    FIELD(CategoryCheckMinimum);
    FIELD(CategoryCheckMaximum);
    FIELD(Alliance);
    FIELD(UnitBuildDistanceMaximum);
    FIELD(BuildRelative);
    FIELD(ThreatCheckType);
    FIELD(NumJumps);
    FIELD(JumpSize);
    FIELD(BufferSize);
    FIELD(UnitIds);
    FIELD(UnitIdsMaximumCount);
    FIELD(UnitIdsMinimumCount);
    FIELD(StartupItem);
}
void Factory(BlueprintType<RAiSkirmishFactoryBlueprint>& t) {                  // 0x57cd60
    using T=RAiSkirmishFactoryBlueprint;
    t.Base<RAiSkirmishItemBlueprint>();
    FIELD(FactoryType);
    FIELD(Platoons);
}
void Form(BlueprintType<RAiSkirmishFormBlueprint>& t) {                        // 0x57d270
    using T=RAiSkirmishFormBlueprint;
    t.Base<RAiSkirmishItemBlueprint>();
    FIELD(PlatoonTemplate);
    FIELD(PlatoonBehavior);
    FIELD(AlternatePlatoonBehavior);
}
void Response(BlueprintType<RAiSkirmishResponseBlueprint>& t) {                // 0x57ddd0
    using T=RAiSkirmishResponseBlueprint;
    t.Base<RBlueprint>();
    FIELD(Events);
    FIELD(ResponseType);
    FIELD(AnnounceResponse);
    FIELD(ResponseScope);
    FIELD(ResponseCountMaximum);
    FIELD(ResponseGroups);
}
void Base(BlueprintType<RAiSkirmishBaseBlueprint>& t) {                        // 0x57e320
    using T=RAiSkirmishBaseBlueprint;
    t.Base<RBlueprint>();
    FIELD(BaseItemGroups);
    FIELD(ListItems);
    FIELD(MaxEngineers);
    FIELD(MinMassPercentFull);
}
void Archetype(BlueprintType<RAiSkirmishArchetypeBlueprint>& t) {              // 0x57ef60
    using T=RAiSkirmishArchetypeBlueprint;
    t.Base<RBlueprint>();
    FIELD(ArchetypeResponseGroups);
    FIELD(StartingBases);
    FIELD(ExpansionBases);
    FIELD(ResearchPlans);
    FIELD(ExpansionRange);
    FIELD(EconomyPlan);
    FIELD(UseStartEngineerItems);
    FIELD(PlatoonPlan);
}
#undef FIELD
#pragma clang diagnostic pop

// The item has a field serializer in addition to its catalog lookup.
// Its base RBlueprint fields are not part of this record.
void LoadItem(ReadArchive* a,void* object,int,RRef*) {                         // 0x58e050
    auto& item=*static_cast<RAiSkirmishItemBlueprint*>(object);
    a->ReadInt(&item.mBasePriority);
    a->ReadBool(&item.mAnnounceItem);
    a->ReadBool(&item.mAnnounceFail);
    a->ReadBool(&item.mDebugItem);
    RRef resource{},groups{},conditions{};
    a->Read(RTYPE_Of<ESkirmishResourceType>(),&item.mSkirmishResourceType,&resource);
    a->ReadInt(&item.mInstanceCount);
    a->ReadInt(&item.mMaxInstanceCount);
    a->ReadInt(&item.mMinDifficultyLevel);
    a->ReadString(&item.mSharedInstanceCount);
    a->Read(RTYPE_Of<std::vector<std::string>>(),&item.mItemGroups,&groups);
    a->Read(RTYPE_Of<SkirmishConditions>(),&item.mConditions,&conditions);
}
void SaveItem(WriteArchive* a,void* object,int,RRef*) {                        // 0x58e170
    auto& item=*static_cast<RAiSkirmishItemBlueprint*>(object);
    a->WriteInt(item.mBasePriority);
    a->WriteBool(item.mAnnounceItem);
    a->WriteBool(item.mAnnounceFail);
    a->WriteBool(item.mDebugItem);
    RRef resource{},groups{},conditions{};
    a->Write(RTYPE_Of<ESkirmishResourceType>(),&item.mSkirmishResourceType,&resource);
    a->WriteInt(item.mInstanceCount);
    a->WriteInt(item.mMaxInstanceCount);
    a->WriteInt(item.mMinDifficultyLevel);
    a->WriteString(item.mSharedInstanceCount);
    a->Write(RTYPE_Of<std::vector<std::string>>(),&item.mItemGroups,&groups);
    a->Write(RTYPE_Of<SkirmishConditions>(),&item.mConditions,&conditions);
}
} // namespace

void SKIRMISH_RegisterReflection() {
    BLUEPRINT_RegisterReflection();
    SKIRMISH_RegisterVectors();
#define REGISTER(kind) \
    static BlueprintType<RAiSkirmish##kind##Blueprint> type##kind( \
        "RAiSkirmish" #kind "Blueprint",".?AVRAiSkirmish" #kind "Blueprint@Moho@@",kind); \
    RegisterBlueprintArchive<RAiSkirmish##kind##Blueprint,&RRuleGameRules::FindSkirmish##kind>()
    REGISTER(Item);
    static SerSaveLoadHelper<RAiSkirmishItemBlueprint> itemSerializer(LoadItem,SaveItem);
    REGISTER(Engineer);
    REGISTER(Factory);
    REGISTER(Form);
    REGISTER(Response);
    REGISTER(Base);
    REGISTER(Archetype);
#undef REGISTER
}
} // namespace Moho
