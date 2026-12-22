#pragma once
#include "LuaBinder.h"
#include "SessionLaunch.h"
#include <functional>

namespace Moho {

enum class ReplayAccess : unsigned { Read=1, Write=2 };
using ReplayOpener=std::function<std::unique_ptr<gpg::Stream>(const char*,ReplayAccess)>;
std::unique_ptr<gpg::Stream> OpenReplayStream(const char*,ReplayAccess,const ReplayOpener& open={});
std::unique_ptr<IClientManager> CreateReplayClients(std::unique_ptr<gpg::Stream>,const BVIntSet&,
                                                    lua_State* userState=nullptr);
std::unique_ptr<SessionLaunch> OpenReplaySession(const char*,lua_State*,const ReplayOpener& open={});

class ReplaySessionBinding {
public:
    ReplaySessionBinding(LuaInitGroups&,SessionLaunchQueue&,ReplayOpener open={});
    bool Launch(lua_State*,const char* path);
private:
    SessionLaunchQueue& mQueue;
    ReplayOpener mOpen;
    CScrLuaBinder mLaunch;
};

} // namespace Moho
