#include "UserSessionLua.h"
#include "AniLuaInternal.h"
#include "GameTime.h"
#include "LuaVectors.h"
#include "STIMap.h"
#include "UIConsole.h"
#include "UserEntityPose.h"
#include "UserMesh.h"
#include "UserMeshSight.h"
#include "UserWorldInput.h"
#include "SharedRandom.h"
#include "UserFrame.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
const UserFrameReceiver* Frame(lua_State* L) {
    return static_cast<UserOrderContext*>(LuaBindingContext(L))->view.frames;
}

int CurrentTime(lua_State* L) {                                             // 0xab3620
    lua_pushnumber(L,float(GameSeconds()));
    return 1;
}

int GameTime(lua_State* L) {                                                // 0xab3680, 0xab3730
    auto* frame=Frame(L);
    if (!frame) return 0;
    lua_pushnumber(L,frame->GameTime());
    return 1;
}

int GameTick(lua_State* L) {                                                // 0xab3770
    auto* frame=Frame(L);
    if (!frame) return 0;
    lua_pushnumber(L,float(frame->tick));
    return 1;
}

void SetPlayableArea(UserOrderContext& client,gpg::Rect2i area) {             // 0xa8cd40
    auto* world=client.view.world;
    auto* map=world ? world->Services().map : nullptr;
    if (!map) return;
    map->SetPlayableArea(area);

    // The original calls each entity's visibility method even if clipping
    // rejected the rectangle. Only the current frame owns live model data.
    auto* frame=client.view.frames;
    if (!frame) return;
    UserMeshSight sight{frame->Player(),frame->FocusArmy(),frame->localArmy,frame->fogOfWar};
    const auto& records=frame->Entries();
    for (const auto& [id,entity]:client.entities) {
        auto it=records.find(id);
        if (!entity || it==records.end() || it->second.object.get()!=entity) continue;
        auto* mesh=UIConsole::Get().LookupMesh(client.view,*entity);
        if (!mesh || !mesh->body) continue;
        const auto& data=it->second.data;
        if (auto* unit=entity->ToUserUnit()) mesh->ApplyUnitVisibility(*unit,data);
        else if (auto* other=dynamic_cast<UserFrameEntity*>(entity)) {
            sight.Update(other->mModelShown,*entity,data,true);
            mesh->body->shown=other->mModelShown;
        }
    }
}

int SyncPlayableRect(lua_State* L) {                                        // 0xab3c40
    auto& client=*static_cast<UserOrderContext*>(LuaBindingContext(L));
    if (!client.view.session) return 0;
    auto area=SCR_ReadRectInt(LuaObject(L,1));
    if (client.view.session) SetPlayableArea(client,area);
    return 0;
}

int Random(lua_State* L) {                                                  // 0xab3d90
    auto* source=static_cast<SharedRandom*>(LuaBindingContext(L));
    auto& stream=source ? *source : SharedRandom::Get();
    int count=lua_gettop(L);
    if (!count) lua_pushnumber(L,float(double(stream.Next())*0x1p-32));
    else if (count<=2) {
        // Inclusive endpoints. The high word of an unsigned 32-bit product
        // determines the result even for reversed and zero-width ranges.
        unsigned high=unsigned(LuaArgument(L,count).ToInteger())+1u;
        unsigned low=count==1 ? 1u : unsigned(LuaArgument(L,1).ToInteger());
        lua_pushnumber(L,float(int(stream.Integer(low,high))));
    }
    // Extra arguments leave the last argument on top without drawing a word.
    return 1;
}

const LuaBinding bindings[]{
    {"CurrentTime","Get the current time in seconds, counting from 0 at application start. "
                   "This is wall-clock time and is unaffected by gameplay.",CurrentTime},
    {"GameTime","Get the current game time in seconds. The game time is the simulation time, "
                "that stops when the game is paused.",GameTime},
    {"GameTick","Get the current game time in ticks. The game time is the simulation time, "
                "that stops when the game is paused.",GameTick},
    {"SyncPlayableRect","SyncPlayableRect(region)",ani_lua::Invoke<SyncPlayableRect>},
    {"Random","Random([[min,] max])",Random}
};
} // namespace

UserSessionLuaBindings::UserSessionLuaBindings(LuaInitGroups& groups,UserOrderContext& orders,
                                               SharedRandom* random)
    : mCurrent(groups.user,bindings[0]),
      mTime(groups.user,bindings[1],"<global>",nullptr,&orders),
      mTick(groups.user,bindings[2],"<global>",nullptr,&orders),
      mRect(groups.user,bindings[3],"<global>",nullptr,&orders),
      mRandom(groups.user,bindings[4],"<global>",nullptr,random) {}
} // namespace Moho
