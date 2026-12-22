#include "WldSessionBoot.h"
#include "Disk.h"
#include "DiskWatch.h"
#include "DoScript.h"
#include "WldMap.h"
#include "gpg/Log.h"
#include <chrono>
#include <exception>
#include <thread>
#include <utility>

namespace Moho {
namespace {
// Each auxiliary worker borrows data from the request. Complete cleanup
// before its owner can leave this function, including on cancellation.
class LoadTask {
    std::exception_ptr mError;
    CBackgroundTask mTask;
    bool mJoined=false;
public:
    template<class Work>
    LoadTask(const char* name,Work work)
        : mTask(name,[this,work=std::move(work)](CBackgroundTaskControl& task) {
            try {
                work(task);
                return true;
            } catch (const XBackgroundTaskAborted&) {
                throw;
            } catch (...) {
                mError=std::current_exception();
                return false;
            }
        }) { mTask.Start(); }

    ~LoadTask() {
        if (!mJoined) {
            mTask.Abort();
            mTask.StartAndWait();
        }
    }

    void Finish(const std::function<void(unsigned)>& wait) {
        for (;;) {
            auto status=mTask.Status();
            if (status==BackgroundStatus::Completed) break;
            if (status==BackgroundStatus::Aborted) throw XBackgroundTaskAborted();
            if (wait) wait(33);
            else std::this_thread::sleep_for(std::chrono::milliseconds(33));
        }
        mTask.StartAndWait();
        mJoined=true;
        if (mError) std::rethrow_exception(mError);
    }
};
} // namespace

bool WldSessionBoot::operator()(const std::string& name,const std::string& mods,
                                CBackgroundTaskControl& control,WldSessionLoad& result) const {
    auto* files=DISK_GetFileSystem();
    if (!files) return false;
    try {
        auto script=std::make_unique<ScriptState>();
        groups.core.Apply(script->Get());
        groups.user.Apply(script->Get());
        control.Checkpoint();
        (preload ? preload:DISK_Preload)("/gamedata/bp.scd");

        RuleStartup startup=rules;
        startup.core=&groups.core;
        if (!startup.watch) startup.watch=&CDiskWatchService::Instance().Host();
        std::unique_ptr<CWldMap> map;
        std::vector<std::string> names;
        {
            LoadTask terrain("Preload Terrain",[&](CBackgroundTaskControl& task) { // 0xa7f4e0
                map=std::make_unique<CWldMap>(startup.watch,reader);
                // The child returns success after the call regardless of the
                // map method's status. The later prop load gates publication.
                map->LoadTerrain(*files,name.c_str(),script->Get(),task,names);
            });
            result.rules=RRuleGameRulesImpl::Create(mods,&control,startup);
            terrain.Finish(wait);
        }
        LoadTask textures("Preload Terrain Textures",[&,target=map.get()](CBackgroundTaskControl&) {
            target->PreloadTextures(names,resources,wait);
        });

        result.script=std::move(script);
        control.Checkpoint();
        result.rules->AttachState(result.script->Get());
        control.Checkpoint();
        DoScript(result.script->Get(),"/lua/SessionInit.lua");
        control.Checkpoint();
        if (!map->LoadProps(*files,name.c_str(),control)) return false;
        result.map=std::move(map);
        textures.Finish(wait);
        return true;
    } catch (const XBackgroundTaskAborted&) {
        throw;
    } catch (const std::exception& error) {
        gpg::LOG_Printf("Error loading %s: %s",name.c_str(),error.what());
        return false;
    }
}
} // namespace Moho
