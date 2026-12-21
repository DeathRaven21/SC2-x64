#include "SavedGameSimulation.h"
#include "LaunchInfo.h"
#include "SimBoot.h"
#include "SimResume.h"
#include <stdexcept>
extern "C" {
#include <lua.h>
}

namespace Moho {
void LaunchSavedGame(SimBoot& boot,LaunchInfoLoad& loaded,RRuleGameRulesImpl& rules,
                     const SimInit& init,const SimSessionOptions& options) {
    if (!loaded.mArchive) throw std::invalid_argument("missing saved simulation archive");
    boot.InitializeMap(loaded,rules,init);
    // Allocate the ordinary host services without invoking SetupSession or
    // creating placeholder armies. The stream owns the army list and replaces
    // transient services, including the random stream, in serialized order.
    LaunchInfoNew services;
    services.mUnknown88=loaded.mUnknown88;
    services.mUnknown8c=loaded.mUnknown8c;
    services.mUnknown90=loaded.mUnknown90;
    services.mUnknown94=loaded.mUnknown94;
    services.mUnknown98=loaded.mUnknown98;
    boot.PrepareRestore(services,options);
    SIM_LoadGameRecord(*loaded.mArchive,boot);
    // 0x873a16 performs the same post-launch collections for both branches.
    lua_gc(boot.State().mLua,LUA_GCCOLLECT,0);
    lua_gc(boot.State().mLua,LUA_GCCOLLECT,0);
}
} // namespace Moho
