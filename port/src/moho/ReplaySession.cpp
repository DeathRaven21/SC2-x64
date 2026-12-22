#include "ReplaySession.h"
#include "AniLuaInternal.h"
#include "Disk.h"
#include "Localization.h"
#include "ReplayFile.h"
#include "Uri.h"

namespace Moho {

std::unique_ptr<gpg::Stream> OpenReplayStream(const char* path,ReplayAccess mode,const ReplayOpener& open) { // 0xa737b0
    if (!path) return {};
    std::string scheme,authority,local,query,fragment;
    // URI_Parse retains the colon. A two-byte scheme can be a drive prefix.
    if (URI_Parse(path,scheme,authority,local,query,fragment) && scheme.size()!=2) return {};
    if (mode!=ReplayAccess::Read && mode!=ReplayAccess::Write) return {};        // 0xa736c0
    if (open) return open(path,mode);
    return mode==ReplayAccess::Read ? DISK_Open(path) : DISK_OpenWrite(path);
}

std::unique_ptr<IClientManager> CreateReplayClients(std::unique_ptr<gpg::Stream> input,
                                                    const BVIntSet& sources,lua_State* state) {
    if (!input) return {};
    auto clients=CreateClientManager(2,0,true);
    clients->AddReplay(std::move(input),sources);
    auto local=state ? LOC(state,"<LOC Engine0031>Local") : std::string("Local");
    clients->AddLocal(local.c_str(),1,1,255);
    return clients;
}

std::unique_ptr<SessionLaunch> OpenReplaySession(const char* path,lua_State* state,const ReplayOpener& open) {
    auto input=OpenReplayStream(path,ReplayAccess::Read,open);
    ReplayHeader header;
    if (!input || !ReadReplayHeader(*input,header)) return {};
    auto session=std::make_unique<SessionLaunch>();                            // 0xa74be6
    session->mName=std::move(header.mName);
    session->mInfo=std::move(header.mInfo);                                   // 0xa75680, 0xa757c0
    session->mFlag24=false;
    session->mReplay=true;
    session->mClients=CreateReplayClients(std::move(input),header.mSources,state);
    return session;
}

namespace {
int LaunchReplaySession(lua_State* L) {                                       // 0xa74ec0
    auto* host=static_cast<ReplaySessionBinding*>(LuaBindingContext(L));
    lua_pushboolean(L,host && host->Launch(L,LuaArgument(L,1).ToString()));
    return 1;
}
const LuaBinding launch{"LaunchReplaySession",
    "bool LaunchReplaySession(filename) - starts a replay of a given file, returns false if unable to launch",
    ani_lua::Invoke<LaunchReplaySession>};
} // namespace

ReplaySessionBinding::ReplaySessionBinding(LuaInitGroups& groups,SessionLaunchQueue& queue,ReplayOpener open)
    : mQueue(queue),mOpen(std::move(open)),mLaunch(groups.user,launch,"<global>",nullptr,this) {}

bool ReplaySessionBinding::Launch(lua_State* state,const char* path) {
    auto session=OpenReplaySession(path,state,mOpen);
    if (!session) return false;
    mQueue.Begin(std::move(session));
    return true;
}

} // namespace Moho
