#include "StatValues.h"
#include "ArmyStats.h"
#include "gpg/Str.h"
#include "gpg/Decimal.h"
#include <climits>
#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace Moho {

StatItem* GetFloatStat(Stats<StatItem>& stats, const char* path) { // 0x41a990, 0x41abd0
    std::unique_lock<gpg::TimedMutex> lock(stats.mMutex);
    bool created = false;
    auto* item = stats.FindUnlocked(path,true,&created);
    if (created && item) item->SetType(STAT_TYPE_FLOAT);
    return item;
}
StatItem* GetStringStat(Stats<StatItem>& stats, const char* path) { // 0x41aab0
    std::unique_lock<gpg::TimedMutex> lock(stats.mMutex);
    bool created = false;
    auto* item = stats.FindUnlocked(path,true,&created);
    if (created && item) {
        std::lock_guard<std::recursive_mutex> itemLock(item->mMutex);
        item->SetType(STAT_TYPE_STRING);
    }
    return item;
}

static float AsFloat(int bits) {
    static_assert(sizeof(float)==sizeof(int));
    float value;
    std::memcpy(&value,&bits,sizeof value);
    return value;
}
void AddStatValue(StatItem& item,float delta) {
    int current=item.mValue.load();
    for (;;) {
        float next=delta+AsFloat(current);
        int bits;
        std::memcpy(&bits,&next,sizeof bits);
        if (item.mValue.compare_exchange_weak(current,bits)) return;
    }
}
void SetStatValue(StatItem& item,int value) { item.mValue.store(value); } // 0x41a8f0
void SetStatValue(StatItem& item,float value) { // 0x41a920, 0x41a960
    int bits;
    std::memcpy(&bits,&value,sizeof bits);
    item.mValue.store(bits);
}
void SetStatPointer(StatItem& item,const char* text) {
    // The x86 code stores the Lua string pointer bits in the atomic scalar
    // cell without touching the string, type or pulse mode.
    const auto bits=std::uint32_t(reinterpret_cast<std::uintptr_t>(text));
    int value;
    static_assert(sizeof(value)==sizeof(bits));
    std::memcpy(&value,&bits,sizeof value);
    item.mValue.store(value);
}
void SetStatValue(StatItem& item,const std::string& value) { // 0x41b2e0
    std::lock_guard<std::recursive_mutex> lock(item.mMutex);
    item.mString = value;
}
void SetStatMode(StatItem& item,EPulseMode mode) { item.mMode.store(mode); } // 0x41b360

static int ReadBits(const StatItem& item,bool previous) {
    return (previous ? item.mPrevValue : item.mValue).load();
}
static std::string ReadString(const StatItem& item) { // 0x41f090 ignores previous
    std::lock_guard<std::recursive_mutex> lock(item.mMutex);
    return item.mString;
}
std::string StatString(const StatItem& item,bool previous) { // 0x41c770
    switch (item.mType.load()) {
    case STAT_TYPE_FLOAT: return gpg::STR_Printf("%.2f",double(AsFloat(ReadBits(item,previous))));
    case STAT_TYPE_INT: return gpg::STR_Printf("%i",ReadBits(item,previous));
    default: return ReadString(item);
    }
}
int StatInteger(const StatItem& item,bool previous) { // 0x41c8c0
    switch (item.mType.load()) {
    case STAT_TYPE_FLOAT: {
        // CVTTSS2SI returns the indefinite integer on a NaN or overflow.
        const float value = AsFloat(ReadBits(item,previous));
        if (!(value>=-0x1p31f && value<0x1p31f)) return INT_MIN;
        return int(value);
    }
    case STAT_TYPE_INT: return ReadBits(item,previous);
    default: return std::atoi(ReadString(item).c_str());
    }
}
float StatFloat(const StatItem& item,bool previous) { // 0x41c9c0
    switch (item.mType.load()) {
    case STAT_TYPE_FLOAT: return AsFloat(ReadBits(item,previous));
    case STAT_TYPE_INT: return float(ReadBits(item,previous));
    default: return float(gpg::STR_Atof(ReadString(item).c_str()));
    }
}

void ResetStats(StatItem& item,bool recursive) { // 0x41cb30
    switch (item.mType.load()) {
    case STAT_TYPE_FLOAT: SetStatValue(item,0.0f); break;
    case STAT_TYPE_INT: SetStatValue(item,0); break;
    case STAT_TYPE_STRING: {
        std::lock_guard<std::recursive_mutex> lock(item.mMutex);
        item.mString.clear();
        break;
    }
    }
    if (recursive) {
        for (auto* child=item.FirstChild(); child; child=child->NextSibling())
            ResetStats(*child,true);
    }
}
void PulseStats(StatItem& item,EPulseMode mode) { // 0x41cac0
    if (item.mMode.load()==mode) {
        if (mode==STAT_PULSE_TICK && item.mType.load()!=STAT_TYPE_STRING) {
            // 0x41f040 snapshots the numeric word before the separate reset.
            int old=item.mPrevValue.load();
            while (!item.mPrevValue.compare_exchange_weak(old,item.mValue.load())) {}
        }
        ResetStats(item,false);
    }
    for (auto* child=item.FirstChild(); child; child=child->NextSibling())
        PulseStats(*child,mode);
}
void SampleStats(StatItem& item,int frame) { // 0x41bee0
    const int type = item.mType.load();
    if (type!=STAT_TYPE_STRING && type!=STAT_TYPE_NONE) {
        const float value = StatFloat(item,item.mMode.load()==STAT_PULSE_TICK);
        if (value!=0.0f) item.mHistory.push_back({frame,value});
    }
    for (auto* child=item.FirstChild(); child; child=child->NextSibling())
        SampleStats(*child,frame);
}
void ClearStatHistory(StatItem& item) { // 0x41b4d0
    item.mHistory.clear();
    for (auto* child=item.FirstChild(); child; child=child->NextSibling())
        ClearStatHistory(*child);
}

StatSummary SummarizeStat(const StatItem& item) { // 0x41cd40
    StatSummary result;
    float total = 0;
    for (const auto& sample : item.mHistory) {
        if (sample.value < result.minimum) result.minimum = sample.value;
        if (sample.value > result.maximum) result.maximum = sample.value;
        total += sample.value;
    }
    result.count = int(item.mHistory.size());
    if (result.count>0) result.average = total / float(result.count);
    return result;
}

bool AppendStatReport(const StatItem& item,std::string& report,unsigned depth,std::vector<int>& widths) {
    const auto s = SummarizeStat(item); // 0x41cdc0
    const auto start = report.size();
    if (s.count) {
        if (depth==1) report += "\r\n";
        report += gpg::STR_Printf("*COLDEPTH%d*%s $$: calls[%6d] min[%9.2f] max[%9.2f] avg[%10.3f]\r\n",
                                 int(depth),item.mName.c_str(),s.count,
                                 double(s.minimum),double(s.maximum),double(s.average));
    }
    bool hasChild = false;
    for (auto* child=item.FirstChild(); child; child=child->NextSibling())
        if (AppendStatReport(*child,report,depth+1,widths)) hasChild = true;
    if (!s.count) {
        if (!hasChild || !depth) return false;
        report.insert(start,gpg::STR_Printf("*COLDEPTH%d*%s\r\n",int(depth),item.mName.c_str()));
        if (depth==1) report.insert(start,"\r\n");
    }
    if (depth>=widths.size()) widths.resize(depth+1);
    if (widths[depth]<int(item.mName.size())) widths[depth]=int(item.mName.size());
    return true;
}

void WriteStatFields(const StatItem& item,StatTableSink& sink) { // 0x41cc10
    sink.Set("Name",item.mName.c_str());
    const bool previous = item.mMode.load()==STAT_PULSE_TICK;
    switch (item.mType.load()) {
    case STAT_TYPE_FLOAT:
        sink.Set("Value",StatFloat(item,previous));
        sink.Set("Type","Float");
        break;
    case STAT_TYPE_INT:
        sink.Set("Value",StatInteger(item,previous));
        sink.Set("Type","Integer");
        break;
    case STAT_TYPE_STRING: {
        const auto value = StatString(item,previous);
        if (!value.empty()) sink.Set("Value",value.c_str());
        sink.Set("Type","String");
        break;
    }
    }
}
void WriteStatTable(const StatItem& item,StatTableSink& sink) { // 0x41f480
    std::lock_guard<std::recursive_mutex> lock(item.mMutex);
    sink.NewTable();
    WriteStatFields(item,sink);
    if (auto* army=dynamic_cast<const CArmyStatItem*>(&item)) army->WriteBlueprintFields(sink);
    if (item.FirstChild()) {
        sink.NewTable();
        for (auto* child=item.FirstChild(); child; child=child->NextSibling()) {
            WriteStatTable(*child,sink);
            sink.Append();
        }
        sink.SetTable("Children");
    }
}

} // namespace Moho
