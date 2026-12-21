#include "SkirmishTypes.h"
#include "BlueprintType.h"
#include "gpg/RVectorType.h"

namespace Moho {
gpg::RType* RAiSkirmishCondition::GetClass() const {
    return gpg::RTYPE_Of<RAiSkirmishCondition>();
}
gpg::RRef RAiSkirmishCondition::GetDerivedObjectRef() { return {this,GetClass()}; }

namespace {
using namespace gpg;

// All six records add fields with flags 0 and no optional description.
// RType::Finish sorts them after registration.
#define FIELD(name) t.Field<decltype(T::m##name)>(#name,offsetof(T,m##name),nullptr,0)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
void Condition(BlueprintType<RAiSkirmishCondition>& t) {                       // 0x57b900
    using T=RAiSkirmishCondition;
    t.Defaults();
    t.mVersion=1;
    FIELD(ConditionType);
    FIELD(ConditionStringOne);
    FIELD(ConditionStringTwo);
    FIELD(ConditionIntegerOne);
    FIELD(ConditionIntegerTwo);
    FIELD(ConditionFloat);
    FIELD(ConditionBool);
    FIELD(ConditionCategoryStringOne);
    FIELD(ConditionCategoryStringTwo);
}
#pragma clang diagnostic pop
void Platoon(BlueprintType<RSkirmishFactoryPlatoon>& t) {                      // 0x57cad0
    using T=RSkirmishFactoryPlatoon;
    FIELD(UnitId);
    FIELD(NumToBuild);
}
void Event(BlueprintType<RAiSkirmishEventBlueprint>& t) {                      // 0x57d880
    using T=RAiSkirmishEventBlueprint;
    t.Defaults();
    FIELD(EventType);
    FIELD(RepeatType);
    FIELD(CategoryString);
    FIELD(Minimum);
    FIELD(Maximum);
    FIELD(NumRings);
    FIELD(ThreatValue);
    FIELD(ThreatType);
    FIELD(Alliance);
    FIELD(EventStrings);
    FIELD(ResType);
    t.mVersion=1;
}
void Research(BlueprintType<RArchetypeResearchPlan>& t) {                      // 0x57e850
    using T=RArchetypeResearchPlan;
    FIELD(ResearchItems);
    FIELD(ACUResearchPriority);
    FIELD(LandResearchPriority);
    FIELD(NavalResearchPriority);
    FIELD(StructureResearchPriority);
    FIELD(AirResearchPriority);
}
void Economy(BlueprintType<RArchetypeEconomyItem>& t) {                        // 0x57e930
    using T=RArchetypeEconomyItem;
    FIELD(ResourceType);
    FIELD(MassCap);
    FIELD(MassPercent);
    FIELD(EnergyCap);
    FIELD(EnergyPercent);
}
void Neural(BlueprintType<RArchetypeNeuralPlatoonItem>& t) {                  // 0x57eb00
    using T=RArchetypeNeuralPlatoonItem;
    FIELD(PlatoonTaskType);
    FIELD(Aggressiveness);
}
#undef FIELD

template<class T> void Read(ReadArchive* a,T& value) {
    RRef owner{};
    a->Read(RTYPE_Of<T>(),&value,&owner);
}
template<class T> void Write(WriteArchive* a,T& value) {
    RRef owner{};
    a->Write(RTYPE_Of<T>(),&value,&owner);
}

// 0x57b990/0x58de00 and 0x57b9a0/0x58df20. The condition serializer always
// transfers both parsed ordinal sets, including in a version-zero stream.
void LoadCondition(ReadArchive* a,void* p,int,RRef*) {
    auto& x=*static_cast<RAiSkirmishCondition*>(p);
    Read(a,x.mConditionType);
    a->ReadString(&x.mConditionStringOne);
    a->ReadString(&x.mConditionStringTwo);
    a->ReadInt(&x.mConditionIntegerOne);
    a->ReadInt(&x.mConditionIntegerTwo);
    a->ReadFloat(&x.mConditionFloat);
    a->ReadBool(&x.mConditionBool);
    a->ReadString(&x.mConditionCategoryStringOne);
    Read(a,x.mConditionCategoryOne);
    a->ReadString(&x.mConditionCategoryStringTwo);
    Read(a,x.mConditionCategoryTwo);
}
void SaveCondition(WriteArchive* a,void* p,int,RRef*) {
    auto& x=*static_cast<RAiSkirmishCondition*>(p);
    Write(a,x.mConditionType);
    a->WriteString(x.mConditionStringOne);
    a->WriteString(x.mConditionStringTwo);
    a->WriteInt(x.mConditionIntegerOne);
    a->WriteInt(x.mConditionIntegerTwo);
    a->WriteFloat(x.mConditionFloat);
    a->WriteBool(x.mConditionBool);
    a->WriteString(x.mConditionCategoryStringOne);
    Write(a,x.mConditionCategoryOne);
    a->WriteString(x.mConditionCategoryStringTwo);
    Write(a,x.mConditionCategoryTwo);
}

// 0x57d920/0x58e2a0 and 0x57d940/0x58e400. ResType came after the limits
// on the wire and is absent for nonpositive versions.
void LoadEvent(ReadArchive* a,void* p,int version,RRef*) {
    auto& x=*static_cast<RAiSkirmishEventBlueprint*>(p);
    Read(a,x.mEventType);
    Read(a,x.mRepeatType);
    a->ReadString(&x.mCategoryString);
    Read(a,x.mEventStrings);
    a->ReadInt(&x.mNumRings);
    a->ReadInt(&x.mThreatValue);
    Read(a,x.mThreatType);
    Read(a,x.mAlliance);
    a->ReadInt(&x.mMinimum);
    a->ReadInt(&x.mMaximum);
    if (version>0) a->ReadString(&x.mResType);
}
void SaveEvent(WriteArchive* a,void* p,int version,RRef*) {
    auto& x=*static_cast<RAiSkirmishEventBlueprint*>(p);
    Write(a,x.mEventType);
    Write(a,x.mRepeatType);
    a->WriteString(x.mCategoryString);
    Write(a,x.mEventStrings);
    a->WriteInt(x.mNumRings);
    a->WriteInt(x.mThreatValue);
    Write(a,x.mThreatType);
    Write(a,x.mAlliance);
    a->WriteInt(x.mMinimum);
    a->WriteInt(x.mMaximum);
    if (version>0) a->WriteString(x.mResType);
}
} // namespace

void SKIRMISH_RegisterTypes() {
    SIM_RegisterEnums();
    SKIRMISH_RegisterEnums();
    ENTITYCATEGORY_RegisterReflection();
    RTYPE_RegisterStringVector();
    static BlueprintType<RAiSkirmishCondition> condition(
        "RAiSkirmishCondition",".?AVRAiSkirmishCondition@Moho@@",Condition);
    static SerSaveLoadHelper<RAiSkirmishCondition> conditionSerializer(LoadCondition,SaveCondition);
    static BlueprintType<RSkirmishFactoryPlatoon> platoon(
        "RSkirmishFactoryPlatoon",".?AVRSkirmishFactoryPlatoon@Moho@@",Platoon);
    static BlueprintType<RAiSkirmishEventBlueprint> event(
        "RAiSkirmishEventBlueprint",".?AVRAiSkirmishEventBlueprint@Moho@@",Event);
    static SerSaveLoadHelper<RAiSkirmishEventBlueprint> eventSerializer(LoadEvent,SaveEvent);
    static BlueprintType<RArchetypeResearchPlan> research(
        "RArchetypeResearchPlan",".?AVRArchetypeResearchPlan@Moho@@",Research);
    static BlueprintType<RArchetypeEconomyItem> economy(
        "RArchetypeEconomyItem",".?AVRArchetypeEconomyItem@Moho@@",Economy);
    static BlueprintType<RArchetypeNeuralPlatoonItem> neural(
        "RArchetypeNeuralPlatoonItem",".?AVRArchetypeNeuralPlatoonItem@Moho@@",Neural);
}
} // namespace Moho
