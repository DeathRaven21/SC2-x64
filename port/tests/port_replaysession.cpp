#include "ReplaySession.h"
#include "ClientReplay.h"
#include "ScriptState.h"
#include "replaysession_fixture.h"
extern "C" {
#include <lua.h>
}

namespace replaysession {
using namespace Moho;
struct Stream : gpg::Stream {
    std::string bytes;
    explicit Stream(const char* path) : bytes(Bytes(path)) {
        mReadStart=mReadPos=bytes.data();
        mReadEnd=mReadStart+bytes.size();
    }
    ~Stream() override { Released(); }
};
static std::unique_ptr<gpg::Stream> Open(const char* path,ReplayAccess mode) {
    if (!Opening(path,U(mode))) return {};
    return std::make_unique<Stream>(path);
}
struct Native {
    SessionPhase phase;
    SessionLaunchQueue queue{phase};
    LuaInitGroups groups;
    ReplaySessionBinding binding{groups,queue,Open};
    ScriptState vm;
    Native() {
        SessionLaunch launch;
        Check(launch.mName.empty() && !launch.mInfo && launch.mFlag24 && !launch.mReplay && !launch.mFlag26);
        Check(!launch.mClients && !launch.mManager && launch.mLocalIndex==255);
        auto* form=groups.user.First();
        Check(form);
        Registration(form->Name(),form->Help());
        groups.user.Apply(vm.Get());
        Check(!vm.Run(Setup,"@replay"));
    }
    void Probe(const char* path,U mode) {
        auto test=OpenReplayStream(path,ReplayAccess(mode),Open);
        std::printf("=%u",unsigned(bool(test)));
    }
    bool Launch(const char* script) {
        phase.phase=11;
        Check(!vm.Run(script,"@replay"));
        lua_getglobal(vm.Get(),"ok");
        Check(lua_isboolean(vm.Get(),-1));
        bool value=lua_toboolean(vm.Get(),-1);
        lua_pop(vm.Get(),1);
        return value;
    }
    void State(bool accepted) {
        auto* launch=queue.Pending();
        std::printf("P%u",U(phase.phase));
        if (!launch) return;
        auto* info=launch->mInfo->AsNew();
        Check(info && !launch->mFlag24 && launch->mReplay && !launch->mFlag26 && launch->mLocalIndex==255);
        Check(launch->mInfo.use_count()==1);
        auto& clients=*launch->mClients;
        Check(clients.ClientCount()==2);
        auto* replay=dynamic_cast<CReplayClient*>(clients.Client(0));
        Check(replay && replay->mStream && replay->mStream->mReadEnd-replay->mStream->mReadPos==4);
        Check(!std::memcmp(replay->mStream->mReadPos,"NEXT",4));
        auto* local=clients.LocalClient();
        Check(local && local->mId==1 && local->mIndex==1 && local->mCommandSource==255);
        if (accepted) {
            Check(info->mRandomSeed==Seed() && launch->mName==Name());
            Check(U(replay->ValidCommandSources().Count())==Sources());
        }
        std::printf("H[%s]S%xC%u[%s]",launch->mName.c_str(),info->mRandomSeed,U(info->mCommandSources.size()),
            local->mNickname.c_str());
    }
};
} // namespace replaysession
int main(int argc,char** argv) { return replaysession::Run<replaysession::Native>(argc,argv); }
