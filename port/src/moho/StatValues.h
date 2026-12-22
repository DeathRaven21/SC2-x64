#pragma once
#include "EngineStats.h"
#include <cfloat>

struct lua_State;

namespace Moho {

enum EStatType {
    STAT_TYPE_NONE, STAT_TYPE_FLOAT, STAT_TYPE_INT, STAT_TYPE_STRING
};
enum EPulseMode {
    STAT_PULSE_NONE, STAT_PULSE_TICK, STAT_PULSE_FRAME = 0x7fffffff // 0x41c451
};

// The typed lookups assign a type only when they create the leaf.
StatItem* GetFloatStat(Stats<StatItem>&, const char* path);
StatItem* GetStringStat(Stats<StatItem>&, const char* path);
void AddStatValue(StatItem&, float delta);                                   // 0x651930
void SetStatValue(StatItem&, int value);
void SetStatValue(StatItem&, float value);
void SetStatValue(StatItem&, const std::string& value);
// Unit.SetStat writes an opaque 32-bit value in the string branch.
// It is never a usable address. Do not dereference it.
void SetStatPointer(StatItem&,const char*);                                  // 0x7d8f30
void SetStatMode(StatItem&, EPulseMode);
std::string StatString(const StatItem&, bool previous = false);
int StatInteger(const StatItem&, bool previous = false);
float StatFloat(const StatItem&, bool previous = false);

void ResetStats(StatItem&, bool recursive);
void PulseStats(StatItem&, EPulseMode);
void SampleStats(StatItem&, int frame);
void ClearStatHistory(StatItem&);

struct StatSummary {
    int count = 0;
    float minimum = FLT_MAX, maximum = -FLT_MAX, average = 0;
};
StatSummary SummarizeStat(const StatItem&);
bool AppendStatReport(const StatItem&, std::string& report, unsigned depth, std::vector<int>& widths);

// The original LuaPlus interface creates one table per node and an array
// for each nonempty set of children. Append and SetTable consume the top
// table, attaching it to its parent.
class StatTableSink {
public:
    virtual ~StatTableSink() = default;
    virtual void NewTable() = 0;
    virtual void Set(const char* key, int value) = 0;
    virtual void Set(const char* key, float value) = 0;
    virtual void Set(const char* key, const char* value) = 0;
    virtual void Append() = 0;
    virtual void SetTable(const char* key) = 0;
};
void WriteStatFields(const StatItem&, StatTableSink&);
void WriteStatTable(const StatItem&, StatTableSink&);
// On success one table is pushed. A missing or failed table.insert
// callback leaves the caller's stack intact and returns false.
bool PushStatTable(lua_State*, const StatItem&);

} // namespace Moho
