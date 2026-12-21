#include "ArmyStats.h"
#include "UnitBlueprint.h"
#include "EntityCategory.h"
#include "gpg/Str.h"
#include <cstring>

namespace Moho {
namespace {
float FloatValue(int bits) {
    float value;
    std::memcpy(&value,&bits,sizeof value);
    return value;
}
} // namespace

void CArmyStatItem::Add(float delta) {
    int current=mValue.load();
    for (;;) {
        float next=delta+FloatValue(current);
        int bits;
        std::memcpy(&bits,&next,sizeof bits);
        if (mValue.compare_exchange_weak(current,bits)) return;
    }
}

float CArmyStatItem::GetBlueprintStat(const EntityCategory& category) const {
    float total=0;
    if (category.mHelper.mRules)
        for (auto [bp,value]:mByBlueprint)
            if (bp && category.mSet.Contains(unsigned(bp->mBlueprintOrdinal))) total=value+total;
    return total;
}

void CArmyStatItem::WriteBlueprintFields(StatTableSink& sink) const {
    if (mByBlueprint.empty()) return;
    sink.NewTable();
    for (auto [bp,value]:mByBlueprint)
        if (bp) sink.Set(bp->mBlueprintId.c_str(),gpg::STR_Printf("%.2f",double(value)).c_str());
    sink.SetTable("Blueprints");
}

void CArmyStats::AddBlueprintStat(const char* path,const RUnitBlueprint* bp,float delta) {
    if (auto* item=CachedFloat(path)) item->mByBlueprint[bp]+=delta;
}

float CArmyStats::GetBlueprintStat(const char* path,const EntityCategory& category) {
    auto* item=Find(path);
    return item ? item->GetBlueprintStat(category) : 0.f;
}

void CArmyStats::ValidateCache() const {
    // Direct base-tree replacement can invalidate every borrowed pointer.
    if (mCachedGeneration==mRemovalGeneration) return;
    mCache.clear();
    mTriggers.clear();
    mCachedGeneration=mRemovalGeneration;
}

CArmyStatItem* CArmyStats::Lookup(const char* path,EStatType type,bool create,bool cache) {
    std::unique_lock<gpg::TimedMutex> lock(mMutex);
    if (cache) {
        ValidateCache();
        auto it=mCache.find(path);
        if (it!=mCache.end()) return it->second;
    }
    bool created=false;
    auto* item=FindUnlocked(path,create,&created);
    if (item) {
        if (created) item->SetType(type);
        if (cache) {
            SetStatMode(*item,STAT_PULSE_NONE);
            mCache.emplace(path,item);
        }
    }
    return item;
}

CArmyStatItem* CArmyStats::GetFloatItem(const char* path) {
    return Lookup(path,STAT_TYPE_FLOAT,true,false);
}
CArmyStatItem* CArmyStats::GetStringItem(const char* path) {
    return Lookup(path,STAT_TYPE_STRING,true,false);
}
CArmyStatItem* CArmyStats::CachedInt(const char* path) {
    return Lookup(path,STAT_TYPE_INT,true,true);
}
CArmyStatItem* CArmyStats::CachedFloat(const char* path) {
    return Lookup(path,STAT_TYPE_FLOAT,true,true);
}
CArmyStatItem* CArmyStats::CachedString(const char* path) {
    return Lookup(path,STAT_TYPE_STRING,true,true);
}
CArmyStatItem* CArmyStats::Find(const char* path) {
    return Lookup(path,STAT_TYPE_INT,false,true);
}

void CArmyStats::Set(const char* path,int value) {
    if (auto* item=CachedInt(path)) {
        item->SetType(STAT_TYPE_INT);
        SetStatValue(*item,value);
    }
}
void CArmyStats::Set(const char* path,float value) {
    if (auto* item=CachedFloat(path)) {
        item->SetType(STAT_TYPE_FLOAT);
        SetStatValue(*item,value);
    }
}
void CArmyStats::Set(const char* path,const std::string& value) {
    if (auto* item=CachedString(path)) {
        item->SetType(STAT_TYPE_STRING);
        SetStatValue(*item,value);
    }
}
void CArmyStats::Add(const char* path,int delta) {
    if (auto* item=CachedInt(path)) {
        item->SetType(STAT_TYPE_INT);
        item->Add(delta);
    }
}
void CArmyStats::Add(const char* path,float delta) {
    if (auto* item=CachedFloat(path)) {
        item->SetType(STAT_TYPE_FLOAT);
        item->Add(delta);
    }
}

void CArmyStats::SetGreaterOf(const char* path,int value) {
    auto* item=CachedInt(path);
    if (item && value>item->mValue.load()) {
        item->SetType(STAT_TYPE_INT);
        SetStatValue(*item,value);
    }
}

void CArmyStats::SetGreaterOf(const char* path,float value) {
    auto* item=CachedFloat(path);
    if (!item) return;
    float current=FloatValue(item->mValue.load());
    if (current>value) value=current;
    if (current!=value) {
        item->SetType(STAT_TYPE_FLOAT);
        SetStatValue(*item,value);
    }
}
} // namespace Moho
