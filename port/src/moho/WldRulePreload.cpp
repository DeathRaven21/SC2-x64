#include "WldRulePreload.h"
#include <utility>

namespace Moho {

// 0x108d620..0x108d650 register cleanup in reverse order. A running native
// task still refers to its slot and must complete before either catalog dies.
WldRulePreload::~WldRulePreload() {
    for (int i=1;i>=0;--i) {
        auto& task=mSlots[i].task;
        if (task && task->Status()!=BackgroundStatus::Pending) task->StartAndWait();
        task.reset();                                                        // 0x10be2b0 / 0x10be290
    }
}                                                                            // 0x10be270 / 0x10be250

void WldRulePreload::Slot::Finish() {
    if (!task) return;
    task->StartAndWait();
    task.reset();
    if (error) std::rethrow_exception(std::exchange(error,{}));
}

void WldRulePreload::Queue() {
    for (int i=0;i<2;++i) {
        auto& slot=mSlots[i];
        if (slot.task && slot.task->Status()!=BackgroundStatus::Pending) slot.Finish();
        if (slot.rules) continue;
        slot.task=std::make_unique<CBackgroundTask>(i ? "ModGameRules Loader" : "GameRules Loader",
            [this,&slot,i](CBackgroundTaskControl&) {
                // 0xa8d6c0 / 0xa8d760. Even the mod preview uses a fixed
                // four-byte token, and neither worker passes a task control.
                try { slot.rules=RRuleGameRulesImpl::Create(i ? "test" : "",nullptr,mStartup); }
                catch (...) { slot.error=std::current_exception(); return false; }
                return true;
            });
        if (mResumed) slot.task->Start();
    }
}

std::unique_ptr<RRuleGameRulesImpl>& WldRulePreload::Resolve(const std::string& mods) {
    auto& slot=mSlots[mods.size()>=5];
    slot.Finish();
    return slot.rules;
}

void WldRulePreload::Unload(bool modded) {
    auto& slot=mSlots[modded];
    slot.Finish();
    slot.task=std::make_unique<CBackgroundTask>(modded ? "Mod Game Rules Deleter" : "Game Rules Deleter",
        [&slot](CBackgroundTaskControl&) {
            slot.rules.reset();                                              // 0xa8d810 / 0xa8d7f0
            return true;
        });
    slot.task->Start();
}

void WldRulePreload::Resume() {
    if (mResumed) return;
    for (auto& slot:mSlots) if (slot.task) slot.task->Start();
    mResumed=true;
}

namespace {
int ResumeBackgroundLoadingThread(lua_State* L) {
    static_cast<WldRulePreload*>(LuaBindingContext(L))->Resume();
    return 0;
}
const LuaBinding resume{"ResumeBackgroundLoadingThread","resume the loading of the meshes",
                        ResumeBackgroundLoadingThread};
}

WldRulePreloadBindings::WldRulePreloadBindings(LuaInitGroups& groups,WldRulePreload& host)
    : mResume(groups.user,resume,"<global>",nullptr,&host) {}                // 0xa8ef80 / 0x108d880
} // namespace Moho
