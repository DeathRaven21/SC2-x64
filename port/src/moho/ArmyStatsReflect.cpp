#include "ArmyStats.h"
#include "ArmyTriggers.h"
#include "BlueprintType.h"
#include "BuilderSites.h"
#include "CAiBrain.h"
#include "StatReflect.h"
#include "StatsRType.h"
#include "gpg/RFastVectorType.h"
#include "gpg/RSharedPointerType.h"
#include "../gpg/FloatMath.h"

namespace Moho {
namespace {
using namespace gpg;
using BlueprintMap=decltype(CArmyStatItem::mByBlueprint);
using Tree=Stats<CArmyStatItem>;
using Cache=std::map<std::string,CArmyStatItem*>;
using Triggers=std::list<std::shared_ptr<STrigger>>;
using Conditions=managed_fastvector<SCondition>;

template<class T> T* Borrow(ReadArchive* a,RRef* owner) {
    auto* info=a->ReadPointer(owner);
    if (!info->mObj) return nullptr;
    auto ref=REF_UpcastStatic({info->mObj,info->mType},RTYPE_Of<T>());
    return static_cast<T*>(ref.mObj);
}

template<class T> void ReadField(ReadArchive* a,T& field) {
    RRef owner{};
    a->Read(RTYPE_Of<T>(),&field,&owner);
}
template<class T> void WriteField(WriteArchive* a,T& field) {
    RRef owner{};
    a->Write(RTYPE_Of<T>(),&field,&owner);
}

void LoadCondition(ReadArchive* a,void* p,int,RRef*) {                        // 0x829900
    auto& c=*static_cast<SCondition*>(p);
    RRef owner{};
    c.mItem=Borrow<CArmyStatItem>(a,&owner);                                   // 0x82b810
    ReadField(a,c.mOperator);
    ReadField(a,c.mCategory);
    a->ReadFloat(&c.mValue);
}
void SaveCondition(WriteArchive* a,void* p,int,RRef*) {                        // 0x8299a0
    auto& c=*static_cast<SCondition*>(p);
    RRef owner{};
    a->WritePointer(REF_MakeDynamic(c.mItem),kTrackUnowned,&owner);
    WriteField(a,c.mOperator);
    WriteField(a,c.mCategory);
    a->WriteFloat(LoadX87(c.mValue));
}

void LoadTrigger(ReadArchive* a,void* p,int,RRef*) {                          // 0x829a60
    auto& trigger=*static_cast<STrigger*>(p);
    a->ReadString(&trigger.mName);
    ReadField<Conditions>(a,trigger.mConditions);
}
void SaveTrigger(WriteArchive* a,void* p,int,RRef*) {                          // 0x829ab0
    auto& trigger=*static_cast<STrigger*>(p);
    a->WriteString(trigger.mName);
    WriteField<Conditions>(a,trigger.mConditions);
}

void LoadArmyItem(ReadArchive* a,void* p,int,RRef*) {                         // 0x82bcd0
    auto& item=*static_cast<CArmyStatItem*>(p);
    ReadField<StatItem>(a,item);
    ReadField(a,item.mByBlueprint);
}
void SaveArmyItem(WriteArchive* a,void* p,int,RRef*) {                         // 0x82bd50
    auto& item=*static_cast<CArmyStatItem*>(p);
    WriteField<StatItem>(a,item);
    WriteField(a,item.mByBlueprint);
}

// These three version-one types share their size, count and lexical
// operations. Pointer ownership and element order differ by collection.
template<class T> struct CollectionType final : RType {
    explicit CollectionType(const char* descriptor) {
        RTYPE_Register(&typeid(T),this,descriptor);
    }
    const char* GetName() const override {
        static const auto name=[] {
            if constexpr (std::is_same_v<T,BlueprintMap>)                     // 0x826150
                return STR_Printf("map<%s,%s>",RPointerType<RUnitBlueprint>::Get()->GetName(),
                                  RTYPE_Of<float>()->GetName());
            if constexpr (std::is_same_v<T,Cache>)                            // 0x8265f0
                return STR_Printf("map<%s,%s>",RTYPE_Of<std::string>()->GetName(),
                                  RPointerType<CArmyStatItem>::Get()->GetName());
            return STR_Printf("list<%s>",RTYPE_Of<std::shared_ptr<STrigger>>()->GetName());
        }();
        return name.c_str();
    }
    void Init() override {                                                     // 0x826200, 0x8266a0, 0x8267f0
        mSize=sizeof(T);
        mVersion=1;
        mSerLoad=Load;
        mSerSave=Save;
    }
    std::string GetLexical(const RRef& ref) const override {
        return STR_Printf("%s, size=%d",RType::GetLexical(ref).c_str(),
                          int(static_cast<const T*>(ref.mObj)->size()));
    }
    static void Load(ReadArchive* a,void* p,int,RRef* owner) {
        auto& c=*static_cast<T*>(p);
        unsigned n=0;
        a->ReadUInt(&n);
        c.clear();
        for (unsigned i=0;i<n;++i) {
            if constexpr (std::is_same_v<T,BlueprintMap>) {                   // 0x8272e0
                auto* key=Borrow<RUnitBlueprint>(a,owner);
                float value=0;
                a->ReadFloat(&value);
                c.emplace(key,value);
            } else if constexpr (std::is_same_v<T,Cache>) {                   // 0x8279f0
                std::string key;
                a->ReadString(&key);
                c.emplace(std::move(key),Borrow<CArmyStatItem>(a,owner));
            } else {                                                          // 0x827bf0
                std::shared_ptr<STrigger> trigger;
                SER_ReadShared(*a,trigger,owner);
                c.push_back(std::move(trigger));
            }
        }
    }
    static void Save(WriteArchive* a,void* p,int,RRef* owner) {
        auto& c=*static_cast<T*>(p);
        a->WriteUInt(unsigned(c.size()));
        for (auto& v:c) {
            if constexpr (std::is_same_v<T,BlueprintMap>) {                   // 0x8273d0
                auto* bp=const_cast<RUnitBlueprint*>(v.first);
                a->WritePointer(REF_MakeDynamic(bp),kTrackUnowned,owner);
                a->WriteFloat(LoadX87(v.second));
            } else if constexpr (std::is_same_v<T,Cache>) {                   // 0x827b70
                a->WriteString(v.first);
                a->WritePointer(REF_MakeDynamic(v.second),kTrackUnowned,owner);
            } else {                                                          // 0x827cf0
                SER_WriteShared(*a,v,owner);
            }
        }
    }
};
} // namespace

struct ArmyStatsSerializer {
    static void SaveConstruct(WriteArchive* a,void* p,int,RRef*,SerSaveConstructResult* result) {
        auto* brain=static_cast<CArmyStats*>(p)->Owner();                      // 0x8253a0
        RRef owner{};
        a->WritePointer(REF_MakeDynamic(brain),kTrackUnowned,&owner);
        result->mState=kTrackUnowned;
    }
    static void LoadConstruct(ReadArchive* a,int,RRef*,SerConstructResult* result) {
        RRef owner{};
        auto* brain=Borrow<CAiBrain>(a,&owner);                                // 0x825570, 0x82b6e0
        result->SetUnowned(REF_MakeDynamic(new CArmyStats(brain)),0);
    }
    static void Delete(void* p) {                                             // 0x829e90
        if (p) {
            static_cast<CArmyStats*>(p)->CArmyStats::~CArmyStats();
            ::operator delete(p);
        }
    }
    static void Load(ReadArchive* a,void* p,int,RRef*) {                       // 0x82be00
        auto& stats=*static_cast<CArmyStats*>(p);
        ReadField<Tree>(a,stats);
        stats.ValidateCache();
        ReadField(a,stats.mCache);
        ReadField(a,stats.mTriggers);
    }
    static void Save(WriteArchive* a,void* p,int,RRef*) {                      // 0x82beb0
        auto& stats=*static_cast<CArmyStats*>(p);
        stats.ValidateCache();
        WriteField<Tree>(a,stats);
        WriteField(a,stats.mCache);
        WriteField(a,stats.mTriggers);
    }
};

void ARMY_STATS_RegisterReflection() {
    STATS_RegisterReflection();
    CAiBrain::RegisterReflection();
    AI_LUA_RegisterEnums();
    ENTITYCATEGORY_RegisterReflection();
    UNIT_RegisterBlueprintReflection();

    static BlueprintType<SCondition> condition("SCondition",".?AUSCondition@Moho@@",nullptr);
    static SerSaveLoadHelper<SCondition> conditionSer(LoadCondition,SaveCondition);
    static BlueprintType<STrigger> trigger("STrigger",".?AUSTrigger@Moho@@",
        [](auto& type){ type.Defaults(); });
    static SerSaveLoadHelper<STrigger> triggerSer(LoadTrigger,SaveTrigger);
    static BlueprintType<CArmyStatItem> item("CArmyStatItem",".?AVCArmyStatItem@Moho@@",
        [](auto& type){ type.Defaults(); type.template Base<StatItem>(); });
    static SerSaveLoadHelper<CArmyStatItem> itemSer(LoadArmyItem,SaveArmyItem);
    static BlueprintType<CArmyStats> stats("CArmyStats",".?AVCArmyStats@Moho@@",
        [](auto& type){ type.template Base<Tree>(); });
    static SerSaveConstructHelper<CArmyStats> saveArgs(ArmyStatsSerializer::SaveConstruct);
    static SerConstructHelper<CArmyStats> construct(ArmyStatsSerializer::LoadConstruct,ArmyStatsSerializer::Delete);
    static SerSaveLoadHelper<CArmyStats> fields(ArmyStatsSerializer::Load,ArmyStatsSerializer::Save);

    RTYPE_RegisterFastVector<SCondition>(".?AV?$fastvector@USCondition@Moho@@@gpg@@");
    RTYPE_RegisterSharedPointer<STrigger>(".?AV?$shared_ptr@USTrigger@Moho@@@boost@@");
    static CollectionType<BlueprintMap> byBlueprint(
        ".?AV?$map@PBVRUnitBlueprint@Moho@@MU?$less@PBVRUnitBlueprint@Moho@@@std@@"
        "V?$allocator@U?$pair@QBVRUnitBlueprint@Moho@@M@std@@@4@@std@@");
    static StatsRType<CArmyStatItem> base(".?AV?$Stats@VCArmyStatItem@Moho@@@Moho@@");
    static CollectionType<Cache> cache(
        ".?AV?$map@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@PAVCArmyStatItem@Moho@@"
        "U?$less@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@2@"
        "V?$allocator@U?$pair@$$CBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@"
        "PAVCArmyStatItem@Moho@@@std@@@2@@std@@");
    static CollectionType<Triggers> triggers(
        ".?AV?$list@V?$shared_ptr@USTrigger@Moho@@@boost@@"
        "V?$allocator@V?$shared_ptr@USTrigger@Moho@@@boost@@@std@@@std@@");
}
} // namespace Moho
