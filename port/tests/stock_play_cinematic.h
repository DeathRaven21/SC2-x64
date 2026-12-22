#pragma once
#include "stock_play_control.h"
#include "../src/moho/MauiControlLua.h"
#include "../src/moho/MauiFrame.h"
#include "../src/moho/MauiBitmapLua.h"
#include "../src/moho/MauiGroup.h"
#include "../src/moho/PrimBatcher.h"
#include "../src/moho/UISceneDisplay.h"

namespace stockplay {
// The player frame owns the bitmap controls created by the game's
// gamemain.lua. The same callbacks drive letterboxing, flashes and swipes.
struct CampaignLayers {
    std::unique_ptr<MauiControlLua> owner;
    std::shared_ptr<CMauiFrame> frame;

    void Initialize(lua_State* L) {
        owner=std::make_unique<MauiControlLua>(L);
        MAUI_RegisterFrameMethods(L);
        MAUI_RegisterBitmapMethods(L);
        MAUI_RegisterGroupMethods(L);
        stockskirmish::Script(L,R"lua(
            -- The stock VM converts classes present at boot. These four
            -- method tables are installed later, when the player is ready.
            for _,methods in {moho.control_methods,moho.bitmap_methods,moho.frame_methods,moho.group_methods} do
                ConvertCClassToLuaClass(methods)
            end
            campaignBitmap=import('/lua/maui/bitmap.lua')
            campaignGroup=import('/lua/maui/group.lua')
        )lua");
        frame=MAUI_CreateFrame(L);
        Require(frame && frame->Table().Push(),"Cinematic frame");
        lua_setglobal(L,"campaignFrame");
        frame->mRenderPass=1;
        frame->SetSize(width,height);
        Require(frame->mRight.Get()==width && frame->mBottom.Get()==height,"Cinematic frame size");
    }

    void Bind(lua_State* L) {
        stockskirmish::Script(L,R"lua(
            local original=import
            local viewport=original('/lua/ui/game/worldview.lua')
            local screen=setmetatable({}, {__index=_G})
            function screen.GetFrame() return campaignFrame end
            function screen.import(path)
                if string.lower(path)=='/lua/maui/bitmap.lua' then return campaignBitmap end
                return original(path)
            end
            -- These controls share the rendered camera. Resource icons and
            -- the economy overlay are managed by the player's HUD pass.
            viewport.viewLeft=world
            function world:EnableResourceRendering(enabled) playerSync.resources=enabled end
            function world:IsResourceRenderingEnabled() return playerSync.resources~=false end
            function screen.UISetNISActive(enabled) playerSync.nis=enabled end
            function screen.RenderOverlayEconomy(enabled) playerSync.economy=enabled end
            function screen.ConExecute(cmd)
                if cmd=='UI_NisRenderUnitBars false' then playerSync.hideBars=true
                elseif cmd=='UI_NisRenderUnitBars true' then playerSync.hideBars=false
                elseif cmd=='UI_NisRenderIcons false' then playerSync.hideIcons=true
                elseif cmd=='UI_NisRenderIcons true' then playerSync.hideIcons=false
                else return ConExecute(cmd) end
            end
            doscript('/lua/ui/game/gamemain.lua',screen)
            local main=original('/lua/ui/game/gamemain.lua')
            main.NISMode=screen.NISMode
            main.IsNISMode=screen.IsNISMode
            main.FadeToBlack=screen.FadeToBlack
            main.FadeFromBlack=screen.FadeFromBlack
            main.SwipeDownToBlack=screen.SwipeDownToBlack
            main.SwipeUpFromBlack=screen.SwipeUpFromBlack
        )lua");
    }

    void Draw(PrimBatcher& batch) {
        if (frame->mChildren.empty()) return;
        batch.Select("TAlphaBlendLinearSampleNoDepth");
        ui::SceneDisplay::SetProjection(batch,width,height);
        frame->RebuildDrawOrder();
        frame->DrawControls(batch,1);
        batch.Flush();
    }
};
} // namespace stockplay
