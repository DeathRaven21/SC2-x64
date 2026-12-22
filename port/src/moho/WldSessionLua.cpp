#include "WldSessionLua.h"
#include "LocalSessionLaunch.h"
#include "LuaTransfer.h"
#include "WldSessionDriver.h"
#include "gpg/MemBufferStream.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
WldSessionLua::WldSessionLua(SessionPhase& state,SessionLaunchQueue& queue,WldSession& session)
    : WldSessionLua(state,queue) {
    current=[&session] {
        auto* driver=session.Driver();
        if (!driver) return View{};
        auto* local=dynamic_cast<WldSessionDriver*>(driver);
        auto* player=local ? local->Player():nullptr;
        bool hasArmy=player && player->frames.Player().Army(player->frames.FocusArmy());
        const auto& start=session.Restart();
        return View{&driver->Clients(),player!=nullptr,start.replay,hasArmy,start.restrictSpeed,
                    player ? &player->orders:nullptr,&start,player ? &player->state->scenario:nullptr,
                    player && player->state->allowObservers};
    };
}

namespace {
WldSessionLua& Host(lua_State* L) { return *static_cast<WldSessionLua*>(LuaBindingContext(L)); }

int Launch(lua_State* L) {                                                    // 0xa82d70
    Host(L).launches.Begin(CreateLocalSessionLaunch(LuaObject(L,1)));
    return 0;
}

void ClientInfo(lua_State* L,IClient& client,const IClient* local) {
    lua_newtable(L);
    lua_pushstring(L,client.mNickname.c_str());
    lua_setfield(L,-2,"name");
    lua_pushstring(L,std::to_string(client.mId).c_str());
    lua_setfield(L,-2,"uid");
    lua_pushboolean(L,client.Active());
    lua_setfield(L,-2,"connected");
    lua_pushnumber(L,client.Latency());
    lua_setfield(L,-2,"ping");
    lua_pushnumber(L,client.LastReceiveAge());
    lua_setfield(L,-2,"quiet");
    lua_pushboolean(L,&client==local);
    lua_setfield(L,-2,"local");

    lua_newtable(L);
    const auto& sources=client.ValidCommandSources();
    int n=0;
    for (unsigned id=sources.GetNext(~0u);id!=sources.Max();id=sources.GetNext(id)) {
        lua_pushnumber(L,float(int(id+1)));
        lua_rawseti(L,-2,++n);
    }
    lua_setfield(L,-2,"authorizedCommandSources");
    gpg::fastvector_n<IClient*,2> requests;
    client.EjectRequesters(requests);
    lua_newtable(L);
    n=0;
    for (auto* source:requests) {
        lua_pushnumber(L,float(int(source->mIndex+1)));
        lua_rawseti(L,-2,++n);
    }
    lua_setfield(L,-2,"ejectedBy");
}

int Clients(lua_State* L) {                                                   // 0xa82ed0
    auto* clients=Host(L).Current().clients;
    if (!clients) { lua_pushnil(L); return 1; }
    lua_newtable(L);
    auto* local=clients->LocalClient();
    const auto count=clients->ClientCount();
    for (unsigned i=0;i<count;++i) {
        if (auto* client=clients->Client(i)) {
            ClientInfo(L,*client,local);
            lua_rawseti(L,-2,int(i)+1);
        }
    }
    return 1;
}

int Eject(lua_State* L) {                                                     // 0xa833a0
    if (auto* clients=Host(L).Current().clients) {
        const float value=LuaArgument(L,1).ToNumber();
        const unsigned index=value>=-0x1p63f && value<0x1p63f ? unsigned(std::int64_t(value)):0;
        if (auto* target=clients->Client(index-1)) target->Eject();
    }
    return 0;
}

unsigned Recipients(lua_State* L,unsigned count) {
    if (lua_gettop(L)<=1) return (1u<<(count&31))-1;
    LuaArgument target(L,1);
    if (target.IsNumber()) return 1u<<((unsigned(target.ToInteger())-1)&31);
    unsigned mask=0;
    if (lua_istable(L,1)) {
        lua_pushnil(L);
        while (lua_next(L,1)) {
            mask|=1u<<((unsigned(LuaArgument(L,-1).ToInteger())-1)&31);
            lua_pop(L,1);
        }
    }
    return mask;
}
int Chat(lua_State* L) {                                                      // 0xa834a0
    auto* clients=Host(L).Current().clients;
    if (!clients) return 0;
    const unsigned count=clients->ClientCount();
    const unsigned mask=Recipients(L,count);
    gpg::MemBufferStream stream(256);
    LuaWriteObject(lua_gettop(L) ? LuaObject(L,-1):LuaObject{},stream);
    auto input=stream.mInput;                                                 // 0xa80d40
    const auto length=stream.mWritePos && stream.mWritePos>stream.mReadEnd ?
                      stream.mWritePos-stream.mWriteStart:stream.mReadEnd-stream.mReadStart;
    auto bytes=input.SubBuffer(0,unsigned(length));                             // 0xa84080
    // The retail bit test rotates once per client, wrapping at 32 bits.
    for (unsigned i=0;i<count;++i)
        if (mask&(1u<<(i&31)))
            if (auto* client=clients->Client(i))
                client->SendPayload(bytes.mBegin,unsigned(bytes.Size()));
    return 0;
}

int Loading(lua_State* L) {                                                   // 0xa837b0
    lua_pushboolean(L,Host(L).phase.Loading());
    return 1;
}
int Playing(lua_State* L) {                                                   // 0xa83890
    lua_pushboolean(L,Host(L).phase.Playing());
    return 1;
}
int GetSpeed(lua_State* L) {                                                  // 0xa83b70
    auto* clients=Host(L).Current().clients;
    lua_pushnumber(L,clients ? float(clients->GameSpeed()):0.f);
    return 1;
}
int SetSpeed(lua_State* L) {                                                  // 0xa83cc0
    auto view=Host(L).Current();
    if (view.present && view.clients && (view.replay || view.hasArmy || !view.restrictSpeed))
        view.clients->RequestGameSpeed(LuaArgument(L,1).ToInteger());
    return 0;
}
} // namespace

const LuaBinding WldSessionLua::bindings[8]={
    {"LaunchSinglePlayerSession","LaunchSinglePlayerSession(sessionInfo) -- launch a new single player session.",Launch},
    {"GetSessionClients","GetSessionClients() -- return a table of the various clients in the current session.",Clients},
    {"EjectSessionClient","EjectSessionClient(int clientIndex) -- eject another client from your session",Eject},
    {"SessionSendChatMessage","SessionSendChatMessage([client-or-clients,] message)",Chat},
    {"WorldIsLoading","bool = WorldIsLoading()",Loading},
    {"WorldIsPlaying","bool = WorldIsPlaying()",Playing},
    {"GetGameSpeed","Return the current game speed",GetSpeed},
    {"SetGameSpeed","Set the desired game speed",SetSpeed}
};

WldSessionBindings::WldSessionBindings(LuaInitGroups& groups,WldSessionLua& host)
    : mLaunch(groups.user,WldSessionLua::bindings[0],"<global>",nullptr,&host),
      mClients(groups.user,WldSessionLua::bindings[1],"<global>",nullptr,&host),
      mEject(groups.user,WldSessionLua::bindings[2],"<global>",nullptr,&host),
      mChat(groups.user,WldSessionLua::bindings[3],"<global>",nullptr,&host),
      mLoading(groups.user,WldSessionLua::bindings[4],"<global>",nullptr,&host),
      mPlaying(groups.user,WldSessionLua::bindings[5],"<global>",nullptr,&host),
      mGet(groups.user,WldSessionLua::bindings[6],"<global>",nullptr,&host),
      mSet(groups.user,WldSessionLua::bindings[7],"<global>",nullptr,&host) {
    for (const auto& binding:WldSessionLua::status)
        mStatus.push_back(std::make_unique<CScrLuaBinder>(groups.user,binding,"<global>",nullptr,&host));
}

void WldSessionLua::Register(lua_State* L) {
    RegisterLuaBindings(L,bindings,8,this);
    RegisterLuaBindings(L,status,15,this);
}
} // namespace Moho
