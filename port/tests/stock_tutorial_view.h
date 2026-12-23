#pragma once
#include "stock_campaign_user.h"
#include "../src/moho/AniLuaInternal.h"
#include "../src/moho/CameraList.h"
#include "../src/moho/LuaVectors.h"

namespace stockcampaign {
// The rendered player exposes a cursor widget to Lua. Give it the
// projection of the same full-window camera used for input.
inline int ProjectTutorialMarker(lua_State* L) {
    auto& cameras=*static_cast<CameraList*>(LuaBindingContext(L));
    auto* camera=cameras.Find("WorldCamera");
    if (!camera) throw LuaRuntimeError("Missing tutorial camera");
    SCR_VectorObject(L,camera->Project(SCR_ReadVector3(LuaObject(L,2)))).PushArgument(L);
    return 1;
}

inline void ConfigureTutorialView(lua_State* L,CameraList& cameras) {
    // The native group is a child of PlayerLayers' frame. Its OnFrame
    // runs the stock central-region test once per displayed frame.
    ConfigureTutorial(L,[&](lua_State* state) {
        const LuaBinding project{"TutorialProject","",ani_lua::Invoke<ProjectTutorialMarker>};
        RegisterLuaBindings(state,&project,1,&cameras);
        Script(state,R"lua(
            local frame=campaignFrame
            local group=import('/lua/maui/group.lua')
            group.Group=campaignGroup.Group
            function GetFrame() return frame end
            world.Project=TutorialProject
            TutorialProject=nil
            world.Left,world.Top=frame.Left,frame.Top
            world.Right,world.Bottom=frame.Right,frame.Bottom
            world.Width,world.Height=frame.Width,frame.Height
            import('/lua/ui/game/worldview.lua').viewLeft=world
        )lua");
    });
}
} // namespace stockcampaign
