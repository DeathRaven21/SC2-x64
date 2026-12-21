#include "GameRulesImpl.h"
#include "Disk.h"
#include "RuleScript.h"
#include "gpg/Log.h"
#include "gpg/Time.h"
#include <algorithm>
extern "C" {
#include <lua.h>
#include <lstate.h>
}

namespace Moho {
namespace {
// Relative to the first pending notification, shared between catalogs.
double Seconds() {
    static const gpg::time::Timer timer{gpg::time::GetTicks()};
    return timer.ElapsedSeconds();
}

std::string ToVirtual(const char* path) {
    auto* fs=DISK_GetFileSystem();
    return fs ? fs->ToVirtual(path) : std::string{};
}
}

void RRuleGameRulesImpl::UpdateState(lua_State* target) {
    UpdateState(target,{Seconds,ToVirtual});
}

void RRuleGameRulesImpl::UpdateState(lua_State* target,const RuleWatch& watch) { // 0x5b5390
    std::lock_guard guard(mMutex);
    auto now=watch.seconds ? watch.seconds : Seconds;
    auto resolve=watch.toVirtual ? watch.toVirtual : ToVirtual;
    if (HasEvents()) {
        for (const auto& event:TakeEvents()) {
            if (event.action==2) continue;
            auto path=resolve(event.path.c_str());
            if (path.empty()) {
                gpg::LOG_Printf("Ignoring change to unrecognized file %s.",event.path.c_str());
                continue;
            }
            gpg::LOG_Printf("Noticed that %s changed.",path.c_str());
            auto it=std::find_if(mPendingReloads.begin(),mPendingReloads.end(),
                                 [&](const auto& entry) { return entry.path==path; });
            // Insertion rounds the clock to float before adding the delay.
            // Repeat notices use the x87 sum and preserve list position.
            if (it==mPendingReloads.end()) mPendingReloads.push_back({float(now())+0.5f,std::move(path),0});
            else {
                it->deadline=float(now()+0.5);
                it->count=0;
            }
        }
    }
    for (auto it=mPendingReloads.begin();it!=mPendingReloads.end();) {
        if (now()<it->deadline) { ++it; continue; }
        RuleLoadScope scope(*this,nullptr);
        gpg::LOG_Printf("Refreshing %s",it->path.c_str());
        lua_getglobal(mState,"ReloadBlueprint");
        LuaObject callback(mState,-1);
        lua_pop(mState,1);
        callback.Call(it->path.c_str());
        it=mPendingReloads.erase(it);
    }
    // The original iterates until a matching root is found. Avoid reading
    // beyond the list if a caller has already detached that state.
    if (!target) return;
    auto* root=G(target)->mainthread;
    for (auto& entry:mAttached) if (entry.state==root) {
        entry.dirty.clear();
        break;
    }
}
} // namespace Moho
