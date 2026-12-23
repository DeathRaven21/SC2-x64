#pragma once
#include "stock_play_cinematic.h"
#include "../src/moho/AniLuaInternal.h"
#include "../src/moho/LuaVectors.h"
#include "../src/moho/RangeOverlayLua.h"
#include "../src/moho/UIOverlayLua.h"
#include "../src/moho/UISceneScripts.h"
#include <string_view>

namespace stockplay {
// Unit text is a separate draw pass on the player's existing MAUI frame.
// The same frame continues to own input, keyboard focus and joystick events.
struct PlayerUnitText {
    stockworld::Session& s;
    RangeOverlaySession filters;
    UIOverlayContext lookup{s.orders,filters};
    CMauiFrame* frame=nullptr;
    bool campaign=false;
    static constexpr unsigned pass=2;
    explicit PlayerUnitText(stockworld::Session& session):s(session) {}

    static int Project(lua_State* L) {
        auto* camera=static_cast<draw::Camera*>(LuaBindingContext(L));
        SCR_VectorObject(L,camera->Project(SCR_ReadVector3(LuaObject(L,2)))).PushArgument(L);
        return 1;
    }
    void Bind(CMauiFrame& owner,bool mission) {
        frame=&owner;
        campaign=mission;
        auto* L=s.L;
        if (!s.input.text) {
            ui::SceneScriptHost host;
            host.state=L;
            host.loadFonts=[] {};
            host.exists=[](const char* file) { return std::string_view(file)=="/lua/ui/ui_strings.lua"; };
            ui::SceneScripts strings;
            strings.Initialize(host);
            s.input.text=[strings=std::move(strings)](const char* group,const char* key) {
                return strings.Text(key,group);
            };
        }
        // CampaignUnits has already registered its own unit lookup.
        if (!mission) {
            lua_getglobal(L,"GetUnitById");
            bool present=lua_isfunction(L,-1);
            lua_pop(L,1);
            if (!present) RegisterUIOverlayLua(L,lookup);
        }
        lua_newtable(L);
        Require(owner.Table().Push(),"MAUI unit text frame");
        lua_setfield(L,-2,"frame");
        lua_pushlightuserdata(L,&s.camera);
        lua_pushcclosure(L,ani_lua::Invoke<Project>,1);
        lua_setfield(L,-2,"Project");
        lua_pushinteger(L,pass);
        lua_setfield(L,-2,"pass");
        lua_setglobal(L,"playerUnitText");
        stockskirmish::Script(L,R"lua(
            local panel=setmetatable(playerUnitText,{__index=_G})
            local frame=panel.frame
            local views={{_cameraName='WorldCamera',Project=panel.Project,
                          Left=frame.Left,Top=frame.Top,Right=frame.Right,Bottom=frame.Bottom}}
            local screen={GetWorldViews=function() return views end}
            local skin=stockTextSkin
            local util={titleFont=skin.titleFont,bodyFont=skin.bodyFont}
            -- UIUtil.CreateText parents a map marker label to its marker
            -- group. Projected unit text instead lives on the player frame.
            function panel.CreateControlText(parent,label,size,font)
                label=LOC(label) or LOC('<LOC uiutil_0000>[no text]')
                local text=stockText(parent,'Text: '..label)
                text:SetFont(font or skin.buttonFont,size)
                text:SetColor(skin.fontColor)
                text:SetText(label)
                return text
            end
            function util.CreateText(_,label,size,font)
                local text=panel.CreateControlText(frame,label,size,font)
                text:SetRenderPass(panel.pass)
                return text
            end
            function panel.import(path)
                local key=string.lower(path)
                if key=='/lua/ui/uiutil.lua' then return util end
                if key=='/lua/ui/game/worldview.lua' then return screen end
                return import(path)
            end
            doscript('/lua/ui/game/unittext.lua',panel)
            -- Observers only receive the recorded army's Sync messages.
            if SessionIsReplay() then return end

            -- Use the same frame and draw pass for the PC waypoint hint
            -- and its timed confirmation. Keep the other UI exports intact.
            local main=setmetatable({},{__index=_G})
            local cursor={}
            function cursor.Text(parent)
                local text=stockText(parent)
                text:SetRenderPass(panel.pass)
                return text
            end
            function main.GetFrame(index) if index==0 then return frame end end
            function main.import(path)
                if path=='uiutil.lua' then return util end
                if path=='/lua/maui/text.lua' then return cursor end
                return panel.import(path)
            end
            doscript('/lua/ui/uimain.lua',main)
            local actions=import('/lua/ui/uimain.lua')
            actions.StartCursorText=main.StartCursorText
            actions.StopCursorText=main.StopCursorText
        )lua");
    }
    bool Active() const {
        if (frame) for (auto* child:frame->mChildren)
            if (child->mRenderPass==pass && dynamic_cast<CMauiText*>(child)) return true;
        return false;
    }
    void Advance(float seconds) {
        // CampaignPlayer::Advance supplies its own MAUI frame tick.
        if (!frame || campaign) return;
        // Replay notices and focused-army countdowns share this frame.
        if (s.launch.replay || Active()) frame->OnFrame(seconds);
        // StopCursorText can detach the last label between frame ticks.
        else frame->Collect();
    }
    void DrawControls(PrimitiveBatch& batch) {
        if (!Active() || s.frameServices.uiHidden) return;
        // The native text factory can add another label between two frames.
        frame->Invalidate();
        frame->RebuildDrawOrder();
        frame->DrawControls(batch,pass);
    }
    void Draw(PrimBatcher& batch) {
        if (!Active() || s.frameServices.uiHidden) return;
        batch.Select("TAlphaBlendLinearSampleNoDepth");
        ui::SceneDisplay::SetProjection(batch,width,height);
        DrawControls(batch);
        batch.Flush();
    }
};
} // namespace stockplay
