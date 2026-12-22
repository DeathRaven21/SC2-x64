#include "WldSessionBoot.h"
#include "Disk.h"
#include "DiskWatch.h"
#include "DoScript.h"
#include "WldMap.h"
#include "gpg/Log.h"
#include "WldLoadTask.h"

namespace Moho {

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
            WldLoadTask terrain("Preload Terrain",[&](CBackgroundTaskControl& task) { // 0xa7f4e0
                map=std::make_unique<CWldMap>(startup.watch,reader);
                // The child returns success after the call regardless of the
                // map method's status. The later prop load gates publication.
                map->LoadTerrain(*files,name.c_str(),script->Get(),task,names);
            });
            result.rules=RRuleGameRulesImpl::Create(mods,&control,startup);
            terrain.Finish(wait);
        }
        WldLoadTask textures("Preload Terrain Textures",[&,target=map.get()](CBackgroundTaskControl&) {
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
