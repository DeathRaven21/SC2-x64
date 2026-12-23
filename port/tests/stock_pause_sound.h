#pragma once
#include "stock_skirmish_native.h"
#include "../src/moho/UISessionLua.h"

namespace stockworld {
// PauseListener notifies OnUserPause immediately. UserSync calls OnPause
// and OnResume only when the simulation publishes the new pause state.
inline void BindPauseSound(lua_State* L,Moho::UserOrderContext& orders) {
    auto bound=[&](const char* name) {
        lua_getglobal(L,name);
        bool found=lua_isfunction(L,-1);
        lua_pop(L,1);
        return found;
    };
    // Leave small UI fixtures without the sound bindings in capture mode.
    if (!bound("PauseSound") || !bound("PauseVoice")) return;
    if (!bound("GetArmiesTable")) Moho::RegisterUISessionLua(L,orders);
    stockskirmish::Script(L,R"lua(
        local main=import('/lua/ui/game/gamemain.lua')
        local mission=import('/lua/ui/game/missiontext.lua')
        if not mission.OnGamePause then
            setmetatable(mission,{__index=_G})
            doscript('/lua/ui/game/missiontext.lua',mission)
        end
        local game=setmetatable({},{__index=_G})
        doscript('/lua/ui/game/gamemain.lua',game)
        local pause,resume=main.OnPause,main.OnResume
        main.OnUserPause=game.OnUserPause
        function main.OnPause(...)
            pause(...)
            return game.OnPause(...)
        end
        function main.OnResume()
            resume()
            return game.OnResume()
        end
    )lua");
}
} // namespace stockworld
