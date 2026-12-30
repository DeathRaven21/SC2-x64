#pragma once
#include "../src/moho/MauiBorderLua.h"
#include "../src/moho/MauiItemList.h"
#include "../src/moho/MauiScrollbar.h"

namespace stockplay {
// The unassigned chat line actions use the original MAUI chat window.
// Enter and UIChatShow/Hide stay with the session's separate BDF chat.
// Import the window only on demand to avoid taking focus on game start.
inline void BindLegacyChat(lua_State* L,Moho::BatchTextureCache& textures) {
    using namespace Moho;
    auto missing=[L](const char* name) {
        lua_getglobal(L,name);
        bool absent=!lua_isfunction(L,-1);
        lua_pop(L,1);
        return absent;
    };
    if (missing("InternalCreateScrollbar")) {
        MAUI_RegisterScrollbarMethods(L,&textures);
        stockskirmish::Script(L,"ConvertCClassToLuaClass(moho.scrollbar_methods)");
    }
    if (missing("InternalCreateBorder")) {
        MAUI_RegisterBorderMethods(L,&textures);
        stockskirmish::Script(L,"ConvertCClassToLuaClass(moho.border_methods)");
    }
    if (missing("InternalCreateItemList")) {
        MAUI_RegisterItemListMethods(L);
        stockskirmish::Script(L,"ConvertCClassToLuaClass(moho.item_list_methods)");
    }
    stockskirmish::Script(L,R"lua(
        local function loadChat()
            local view=playerPings
            function view:GetTopmostDepth() return campaignFrame:GetTopmostDepth() end
            local base=import
            local modules={}
            local options=base('/lua/user/prefs.lua')
            local layout={}
            local prefs=setmetatable({}, {__index=options})
            function prefs.GetFromCurrentProfile(key)
                if layout[key]~=nil then return layout[key] end
                return options.GetFromCurrentProfile(key)
            end
            function prefs.SetToCurrentProfile(key,value)
                -- Setting up the legacy skin must not switch the active HUD.
                if key=='skin' or key=='layout' then layout[key]=value
                else options.SetToCurrentProfile(key,value) end
            end
            local user=setmetatable({},{__index=_G})
            function user.GetFrame(i) if i==0 then return view end end
            function user.GetNumRootFrames() return 1 end
            function user.IsXbox() return false end
            function user.SelectUnits(list) assert(not list) end
            function user.import(path)
                local name=string.lower(path)
                if not string.find(name,'/',1,true) then name='/lua/maui/'..name end
                if modules[name] then return modules[name] end
                if __modules[name] and (string.sub(name,1,10)=='/lua/maui/' or
                    name=='/lua/system/lazyvar.lua' or name=='/lua/ui/skins/skins.lua') then
                    return __modules[name]
                end
                if name=='/lua/ui/game/multifunction.lua' then
                    -- The BDF HUD has no legacy map options drop-down.
                    return {CloseMapDialog=function()
                        local m=base(name)
                        if m.CloseMapDialog then m.CloseMapDialog() end
                    end}
                end
                if name=='/lua/user/prefs.lua' then return prefs end
                if not (string.sub(name,1,10)=='/lua/maui/' or name=='/lua/ui/uiutil.lua'
                        or name=='/lua/ui/game/chat.lua' or name=='/lua/ui/skins/layouts.lua'
                        or name=='/lua/ui/controls/combo.lua' or name=='/lua/ui/game/tooltip.lua'
                        or name=='/lua/ui/help/tooltips.lua') then return base(name) end
                local env=setmetatable({},{__index=user})
                modules[name]=env
                doscript(name,env)
                return env
            end
            user.import('/lua/ui/uiutil.lua').SetCurrentSkin('uef')
            local chat=user.import('/lua/ui/game/chat.lua')
            chat.CreateChat()
            -- effecthelpers creates a full-screen container under our ping
            -- view. Only its children should participate in hit testing.
            view:ApplyFunction(function(control)
                if control:GetName()=='Effect Helper ScreenGroup' then control:DisableHitTest() end
            end)
            return chat
        end
        local panel
        function playerLegacyChat()
            if not panel then panel=loadChat() end
            return panel
        end
    )lua");
}
} // namespace stockplay
