#pragma once
#include "stock_frontend_native.h"
#include "stock_world_input.h"
#include "../src/moho/MauiFrame.h"
#include "../src/moho/MauiText.h"

namespace stockplay {
using namespace Moho;

// The local player supplies the imported Maui frame and control classes.
// The title owns localization and remains alive for the entire match.
struct ResultNotice {
    // Optional observer for tests and muted hosts. Leave empty for a live
    // UserMusic.lua service. The script sends its own PlaySound request.
    std::function<void(const std::string&)> music;
    std::string lastMusic;
    static int Translate(lua_State* L) {
        auto* title=static_cast<lua_State*>(lua_touserdata(L,lua_upvalueindex(1)));
        std::string value=LOC(title,lua_tostring(L,1));
        lua_pushlstring(L,value.data(),value.size());
        return 1;
    }
    // Call after PlayerLayers::InitializeSkirmish, while the original
    // module loader and the existing Maui control base are still active.
    static void Prepare(lua_State* L) {
        MAUI_RegisterTextMethods(L);
        stockskirmish::Script(L,R"lua(
            ConvertCClassToLuaClass(moho.text_methods)
            import('/lua/maui/text.lua')
        )lua");
    }
    // The first full publication installs user sync and the player roster.
    void Bind(stockworld::Session& s,stockfrontend::Context& title,const SessionLaunch& pending) {
        if (!pending.mManager || pending.mManager->IsCampaign() || pending.mReplay)
            throw std::runtime_error("Expected a local skirmish manager");
        Bind(s,title,*pending.mManager);
    }
    void Bind(stockworld::Session& s,stockfrontend::Context& title,const GameSessionManager& manager) {
        if (manager.IsCampaign() || s.launch.replay)
            throw std::runtime_error("Expected a local skirmish manager");
        lastMusic.clear();
        Install(s,title);
    }
    // A replay has no skirmish manager. UserSync still sends per-army
    // results to the same script, including results for other armies.
    static void BindReplay(stockworld::Session& s,stockfrontend::Context& title) {
        if (!s.launch.replay) throw std::runtime_error("Expected a replay observer");
        Install(s,title);
    }
private:
    static void Install(stockworld::Session& s,stockfrontend::Context& title) {
        auto* L=s.L;
        lua_pushlightuserdata(L,title.L);
        lua_pushcclosure(L,&Translate,1);
        lua_setglobal(L,"ResultTranslate");
        // Mirror UISessionLua::GetArmiesTable (0xa42aa0) for the local
        // VM. Nicknames belong to the user armies, including after a load.
        lua_newtable(L);
        lua_newtable(L);
        const auto& armies=s.receiver.Player().armies;
        for (unsigned i=0;i<armies.size();++i) {
            auto* army=armies[i];
            if (!army) continue;
            lua_newtable(L);
            lua_pushstring(L,army->mConstant.mPlayerName.c_str());
            lua_setfield(L,-2,"nickname");
            lua_rawseti(L,-2,int(i+1));
        }
        lua_setfield(L,-2,"armiesTable");
        lua_setglobal(L,"ResultArmies");
        stockskirmish::Script(L,R"lua(
            local translate,roster=ResultTranslate,ResultArmies
            ResultTranslate=nil
            ResultArmies=nil
            local original=import
            local frame=campaignFrame
            local ui,layout,display={},{},{}
            -- Resolve at dispatch time so an installed music service owns
            -- playback and the ordinary per-map music remains untouched.
            local music={SetMusicEvent=function(path)
                import('/lua/user/usermusic.lua').SetMusicEvent(path)
                playerSync.resultMusic=path
            end}
            local text=assert(__modules["/lua/maui/text.lua"])
            local function context(t)
                return setmetatable(t,{__index=_G})
            end
            local function resolve(path)
                path=string.lower(path)
                if path=='/lua/user/usermusic.lua' then return music end
                if path=='/lua/ui/uiutil.lua' then return ui end
                if path=='/lua/maui/layouthelpers.lua' then return layout end
                if path=='/lua/ui/game/borders.lua' then return {GetMapGroup=function() return frame end} end
                if path=='/lua/ui/game/textdisplay.lua' then return display end
                return original(path)
            end
            local skin={}
            doscript('/lua/ui/skins/skins.lua',context(skin))
            doscript('/lua/maui/layouthelpers.lua',context(layout))
            local family=skin.skins['default']
            ui.bodyFont=family.bodyFont
            function ui.CreateText(parent,caption,size,font)
                local label=text.Text(parent,'Text: '..caption)
                label:SetFont(font,size)
                label:SetColor(family.fontColor)
                label:SetText(caption)
                return label
            end
            function display.GetFrame() return frame end
            display.import=resolve
            doscript('/lua/ui/game/textdisplay.lua',context(display))
            local result={
                import=resolve, LOC=translate,
                GetArmiesTable=GetArmiesTable or function() return roster end,
            }
            doscript('/lua/ui/game/gameresult.lua',context(result))
            local module=original('/lua/ui/game/gameresult.lua')
            local previous=module.DoGameResult
            function module.DoGameResult(index,value)
                previous(index,value)
                result.DoGameResult(index,value)
            end
        )lua");
    }
public:
    void Update(stockworld::Session& s) {
        auto* L=s.L;
        lua_getglobal(L,"playerSync");
        lua_getfield(L,-1,"resultMusic");
        const auto* path=lua_tostring(L,-1);
        const bool changed=path && *path && lastMusic!=path;
        if (changed) lastMusic=path;
        lua_pop(L,2);
        if (changed && music) music(lastMusic);
    }
};
} // namespace stockplay
