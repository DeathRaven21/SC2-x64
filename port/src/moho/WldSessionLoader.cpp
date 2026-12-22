#include "WldSessionLoader.h"
#include "AniLuaInternal.h"
#include "GameRulesImpl.h"
#include "LuaTransfer.h"
#include "ScriptState.h"
#include "WldMap.h"
#include "WldTerrainRes.h"
#include "gpg/Log.h"
#include "gpg/Str.h"
#include <algorithm>
#include <utility>

namespace Moho {

WldSessionLoad::WldSessionLoad()=default;
WldSessionLoad::WldSessionLoad(WldSessionLoad&&) noexcept=default;
namespace {
void UnlinkTerrainTypes(WldSessionLoad& result) {
    if (result.script && result.map && result.map->mTerrain && result.map->mTerrain->HasMap())
        result.map->mTerrain->Map().ReleaseTerrainTypes(result.script->Get());
}
} // namespace

WldSessionLoad& WldSessionLoad::operator=(WldSessionLoad&& other) noexcept {
    if (this==&other) return *this;
    WldSessionLoad old(std::move(*this));
    script=std::move(other.script);
    rules=std::move(other.rules);
    map=std::move(other.map);
    return *this;
}

WldSessionLoad::~WldSessionLoad() { UnlinkTerrainTypes(*this); }

CWldSessionLoaderImpl::Entry::Entry(const std::string& name,const std::string& data)
    : path(name),mods(data) {}

CWldSessionLoaderImpl::Entry::~Entry() {
    // An unclaimed request releases the rules and Lua root before the map.
    // Once taken, WldSessionLoad instead releases the map first.
    result.rules.reset();
    UnlinkTerrainTypes(result);
    result.script.reset();
    result.map.reset();
}

CWldSessionLoaderImpl::CWldSessionLoaderImpl(Work work,bool interlocked)
    : mWork(std::move(work)),mInterlocked(interlocked) {}

CWldSessionLoaderImpl& CWldSessionLoaderImpl::Get() {
    static CWldSessionLoaderImpl loader;
    return loader;
}

CWldSessionLoaderImpl::~CWldSessionLoaderImpl() {
    Shutdown();
}

void CWldSessionLoaderImpl::SetWorker(Work work,bool interlocked) {
    mWork=std::move(work);
    mInterlocked=interlocked;
}

void CWldSessionLoaderImpl::Activate() {
    mFinal=false;
    mActive=true;
}

CWldSessionLoaderImpl::Queue::iterator CWldSessionLoaderImpl::Locate(
        const char* path,const std::string& mods) {
    auto name=gpg::STR_ToLower(path);
    auto it=std::find_if(mQueue.begin(),mQueue.end(),[&](const Entry& e) {
        return e.path==name && e.mods==mods && !e.discarded;
    });
    if (it==mQueue.end()) it=mQueue.emplace(mQueue.begin(),name,mods);
    return it;
}

void CWldSessionLoaderImpl::Prefetch(const char* path,const std::string& mods,bool high) {
    Activate();
    auto it=Locate(path,mods);
    mQueue.splice(mQueue.begin(),mQueue,it);                                   // 0xa7ed30
    if (high) mSelected=&*it;
    else if (mSelected) {
        auto selected=std::find_if(mQueue.begin(),mQueue.end(),[this](const Entry& e) {
            return &e==mSelected;
        });
        mQueue.splice(mQueue.begin(),mQueue,selected);
    }
}

void CWldSessionLoaderImpl::Request(const char* path,const std::string& mods) {
    Prefetch(path,mods,true);
    mFinal=true;
}

bool CWldSessionLoaderImpl::Ready() const {
    return mActive && mSelected && mSelected->ready && mQueue.size()==1;
}

CWldSessionLoaderImpl::Queue::iterator CWldSessionLoaderImpl::Remove(Queue::iterator it) {
    if (&*it==mSelected) mSelected=nullptr;
    if (&*it==mRunning) mRunning=nullptr;
    return mQueue.erase(it);
}

WldSessionLoad CWldSessionLoaderImpl::Take() {
    if (!Ready()) return {};
    WldSessionLoad result=std::move(mSelected->result);                        // 0xa7fe20
    Remove(mQueue.begin());
    mActive=false;
    return result;
}

void CWldSessionLoaderImpl::Update() {
    if (mActive && mRunning && mRunning->task->Status()!=BackgroundStatus::Running)
        mRunning=nullptr;
    unsigned kept=0;
    bool canStart=true;
    for (auto it=mQueue.begin();it!=mQueue.end();) {
        Entry& e=*it;
        if (!mActive || (&e!=mSelected && (kept>=3 || mFinal))) e.discarded=true;
        if (e.discarded) {
            if (e.task) {
                e.task->Abort();
                if (e.task->Status()!=BackgroundStatus::Aborted) {
                    ++it;
                    continue;
                }
            }
            it=Remove(it);
            continue;
        }
        if (canStart && !e.ready) {
            if (mRunning && mRunning!=&e) {
                mRunning->task->Pause();
                return;
            }
            if (mInterlocked) {
                CBackgroundTaskControl control;
                if (!mWork || !mWork(e.path,e.mods,control,e.result))
                    gpg::LOG_Printf("Error loading %s:\n",e.path.c_str());
                e.ready=true;
            } else {
                if (!e.task) {
                    auto name="Map loader "+e.path;
                    e.task=std::make_unique<CBackgroundTask>(name.c_str(),     // 0xa80b50
                        [&e,work=mWork](CBackgroundTaskControl& control) {      // 0xa805c0,0xa806c0
                            return work && work(e.path,e.mods,control,e.result);
                        });
                }
                switch (e.task->Status()) {
                case BackgroundStatus::Pending:
                case BackgroundStatus::Paused:
                    mRunning=&e;
                    e.task->Start();
                    [[fallthrough]];
                case BackgroundStatus::Running:
                    canStart=false;
                    break;
                case BackgroundStatus::Completed:
                    e.ready=true;
                    break;
                case BackgroundStatus::Aborted:
                    break;
                }
            }
        }
        ++kept;
        ++it;
    }
}

void CWldSessionLoaderImpl::Shutdown() {
    if (mStopped && mQueue.empty()) return;
    for (auto& e:mQueue)
        if (e.task) e.task->Abort();
    while (!mQueue.empty()) {
        auto& e=mQueue.front();
        if (e.task) e.task->StartAndWait();
        Remove(mQueue.begin());
    }
    mStopped=true;
}

namespace {
int PrefetchSession(lua_State* L) {                                            // 0xa80070
    auto* host=static_cast<IWldSessionLoader*>(LuaBindingContext(L));
    auto* path=LuaArgument(L,1).ToString();
    std::string mods=LuaEncode(LuaObject(L,2));
    host->Prefetch(path,mods,LuaArgument(L,3).ToBoolean());
    return 0;
}

const LuaBinding prefetch{"PrefetchSession",
    "PrefetchSession(mapname, mods, hipri) -- start a background load with the given map and mods. "
    "If hipri is true, this will interrupt any previous loads in progress.",
    ani_lua::Invoke<PrefetchSession>};                                        // 0xa80000
} // namespace

PrefetchSessionBinding::PrefetchSessionBinding(LuaInitGroups& groups,IWldSessionLoader& loader)
    : mBinding(groups.user,prefetch,"<global>",nullptr,&loader) {}              // 0xa80010,0x108d0a0

} // namespace Moho
