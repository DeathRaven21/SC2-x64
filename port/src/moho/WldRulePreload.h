#pragma once
#include "BackgroundTask.h"
#include "GameRulesImpl.h"
#include "LuaBinder.h"

namespace Moho {

// Menu rule catalogs. The startup services and script environment must
// outlive this owner. Call Queue, Resume, Resolve and Unload on the UI thread.
class WldRulePreload {
public:
    explicit WldRulePreload(RuleStartup startup={}) : mStartup(startup) {}
    ~WldRulePreload();
    WldRulePreload(const WldRulePreload&)=delete;
    WldRulePreload& operator=(const WldRulePreload&)=delete;

    void Queue();                                                            // 0xa8d830
    void Resume();                                                           // 0xa8ef40 / 0xa8efe0
    std::unique_ptr<RRuleGameRulesImpl>& Resolve(const std::string& mods);    // 0xa8d980
    void Unload(bool modded);                                                // 0xa8da10 / 0xa8db00
    bool Resumed() const { return mResumed; }
private:
    struct Slot {
        std::unique_ptr<RRuleGameRulesImpl> rules;                           // 0x18f07f4 / 0x18f07f8
        std::unique_ptr<CBackgroundTask> task;                               // 0x18f07fc / 0x18f0800
        std::exception_ptr error;
        void Finish();
    };
    RuleStartup mStartup;
    Slot mSlots[2];
    bool mResumed=false;                                                     // 0x18ca637
};

struct WldRulePreloadBindings {
    WldRulePreloadBindings(LuaInitGroups&,WldRulePreload&);
private:
    CScrLuaBinder mResume;
};
} // namespace Moho
