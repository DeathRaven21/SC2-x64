#include "ConsoleStats.h"

namespace Moho {

void ConsoleStats::Print(EngineStats& stats,void (*line)(const char*)) { // 0x419e10
    {
        std::unique_lock<gpg::TimedMutex> lock(stats.mMutex);
        // A removal can invalidate any cached pointer. Re-resolve all
        // paths after a removal, preserving the modes of surviving nodes.
        const bool refresh=!mInitialized || mGeneration!=stats.mRemovalGeneration;
        auto get=[&](unsigned index,const char* path,EStatType type) -> StatItem& {
            auto& cached=mItems[index];
            if (refresh) {
                bool created=false;
                cached=stats.FindUnlocked(path,true,&created);
                if (created) cached->SetType(type);
                if (created || !mInitialized) SetStatMode(*cached,STAT_PULSE_NONE);
            }
            return *cached;
        };
        SetStatValue(get(0,"Boogers",STAT_TYPE_INT),1);
        SetStatValue(get(1,"Boogers_Farts",STAT_TYPE_FLOAT),1.0f);
        SetStatValue(get(2,"Insert",STAT_TYPE_INT),54);
        SetStatValue(get(3,"Boogers_Farts_DoubleFarts",STAT_TYPE_STRING),std::string("Boogers!"));
        SetStatValue(get(4,"Boogers_Squirt",STAT_TYPE_INT),27);
        SetStatValue(get(5,"Another",STAT_TYPE_FLOAT),15.0f);
        SetStatValue(get(6,"Really_Deeep_Stuff_And_Stuff",STAT_TYPE_STRING),std::string("woohoo!"));
        get(7,"Boogers_Squirt",STAT_TYPE_INT).Add(1);
        // 0x41a1c3 stores a binary64 15.0, then 0x41a960 reads only its
        // low 32 bits into the float slot.
        SetStatValue(get(8,"Double",STAT_TYPE_FLOAT),0.0f);
        mGeneration=stats.mRemovalGeneration;
        mInitialized=true;
    }
    LogStatTree(*stats.Root(),0,line);
}

ConsoleStats::ConsoleStats(Console& console,EngineStats& stats,PerformanceLogIO io,
                           void (*line)(const char*))
    : mPrint(console,"PrintStats","Test the stat system",
             [this,&console,&stats,line](const ConsoleArgs&) {
                 Print(stats,line ? line : console.log);
             }),
      mClear(console,"ClearStats","Clear stats starting with given parent",
             [&stats](const ConsoleArgs& args) { // 0x41a200
                 // The original requires a third token, and would read a
                 // null C string on the shorter path. Ignore that case.
                 if (args.size()>2) stats.Remove(args[1].c_str());
             }),
      mBegin(console,"BeginLoggingStats","Begin logging stats",
             [&stats](const ConsoleArgs& args) { // 0x41a2e0
                 BeginLoggingStats(stats,args.size()>2 ? args[1].c_str() : nullptr);
             }),
      mEnd(console,"EndLoggingStats","End logging stats",
           [&stats,io](const ConsoleArgs&) { // 0x41a3c0
               EndLoggingStats(stats,io);
           }) {}

} // namespace Moho
