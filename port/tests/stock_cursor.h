#pragma once
#include "../src/moho/MauiCursorUI.h"

namespace stockcursor {
// Reduced viewport host. Use the game's own skin lookup, lazy variables,
// Cursor object and WorldView callback. Give Cursor's single animation
// thread a frame clock without advancing the simulation's Lua scheduler.
constexpr const char* setup=R"lua(
__blueprints=__blueprints or {}
ConvertCClassToLuaClass(moho.cursor_methods)
ConvertCClassToLuaClass(moho.userDecal_methods)
local live=import('/lua/ui/uiutil.lua')
local modules,profile={},{}
modules['/lua/user/prefs.lua']={
    GetFromCurrentProfile=function(k) return profile[k] end,
    SetToCurrentProfile=function(k,v) profile[k]=v end
}
local active
local function pump()
    local ok,delay=coroutine.resume(active.co)
    assert(ok,delay)
    assert(delay and delay>0)
    -- userInit.lua WaitSeconds wakes on the first UI frame at or
    -- after the deadline. Each new wait starts at that frame.
    active.wait=delay
end
local function fork(fn)
    local thread={co=coroutine.create(fn)}
    active=thread
    pump()
    return thread
end
local function kill(thread)
    if thread==active then active=nil end
end
local function loadmodule(name)
    name=string.lower(name)
    if modules[name] then return modules[name] end
    if name=='/lua/maui/multilinetext.lua' or name=='/lua/maui/edit.lua'
        or name=='/lua/maui/scrollbar.lua' or name=='/lua/maui/border.lua'
        or name=='/lua/maui/itemlist.lua' then
        modules[name]={}
        return modules[name]
    end
    if name~='/lua/ui/uiutil.lua' and name~='/lua/system/lazyvar.lua'
        and name~='/lua/maui/cursor.lua' and name~='/lua/ui/skins/skins.lua'
        and name~='/lua/ui/skins/layouts.lua' then return import(name) end
    local env=setmetatable({import=loadmodule},{__index=_G})
    modules[name]=env
    if name=='/lua/system/lazyvar.lua' then
        env.iscallable=iscallable or function(value)
            local mt=getmetatable(value)
            return type(value)=='function' or type(mt)=='table' and mt.__call~=nil
        end
    elseif name=='/lua/maui/cursor.lua' then
        env.ForkThread,env.WaitSeconds,env.KillThread=fork,coroutine.yield,kill
    elseif name=='/lua/ui/uiutil.lua' then
        env.IsXbox=function() return false end
        -- Menu layout setup must leave an existing player selection alone.
        env.SelectUnits=function(units) assert(not units) end
    end
    doscript(name,env)
    return env
end
-- The reduced host loaded WorldView before the user layer was ready.
-- Bind its existing object to the same callback with UserDecal available.
local decals=import('/lua/user/userdecal.lua')
setmetatable(decals,{__index=_G})
doscript('/lua/user/userdecal.lua',decals)
local controls=setmetatable({},{__index=_G})
doscript('/lua/ui/controls/worldview.lua',controls)
world.OnUpdateCursor=controls.WorldView.OnUpdateCursor
local util=loadmodule('/lua/ui/uiutil.lua')
util.SetCurrentSkin('uef')
live.GetCursor,live.CreateCursor=util.GetCursor,util.CreateCursor
return function(dt,worldHover)
    -- Panel input bypasses the world control. Let WorldView own its
    -- cursor, animation and decal when the pointer changes controls.
    if worldHover~=nil and world.bMouseIn~=worldHover and not world.EventRedirect then
        world:HandleEvent({Type=worldHover and 'MouseEnter' or 'MouseExit',Control=world})
    end
    if active then
        active.wait=active.wait-dt
        if active.wait<=0 then pump() end
    end
end
)lua";
} // namespace stockcursor
