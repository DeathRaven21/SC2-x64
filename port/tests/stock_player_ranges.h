#pragma once
#include "stock_play_cinematic.h"
#include "stock_range_projection.h"
#include "../src/moho/RangeOverlayLua.h"
#include "../src/moho/StrategicView.h"
#include "../src/moho/StretchCursor.h"

namespace stockplay {
struct PlayerRanges {
    stockworld::Session& s;
    // Keep these separate from VisionPass::Mask. The minimap uses that
    // raw fog mask after the world has composited the projected ranges.
    draw::SceneTargets masks;
    RangeRenderer renderer;
    RangeOverlaySession filters;
    StrategicView strategic{&s.orders};
    const Moho::UIReticleManager* brush=nullptr;
    explicit PlayerRanges(stockworld::Session& source):s(source) {}
    void Bind() {
        filters.renderer=&renderer;
        RegisterRangeOverlayBindings(s.L,&filters);
        // Keep the player command recorder while adding the stock strategic
        // view callback to the same user VM.
        lua_getglobal(s.L,"UIIssuedCommand");
        lua_setglobal(s.L,"playerPreviousIssued");
        LuaInitGroups groups;
        StrategicViewLuaBindings bindings(groups,strategic);
        groups.user.Apply(s.L);
        stockskirmish::Script(s.L,R"lua(
            local previous,issued=playerPreviousIssued,UIIssuedCommand
            playerPreviousIssued=nil
            function UIIssuedCommand(command)
                if previous then previous(command) end
                return issued(command)
            end
            local fromPlayer=import
            local panels={}
            -- These two panels are only used by the optional map menu.
            -- Their constructors are never invoked by the three PC toggles.
            panels['/lua/ui/game/economy.lua']={}
            panels['/lua/ui/game/minimap.lua']={}
            local function resolve(path)
                return panels[string.lower(path)] or fromPlayer(path)
            end
            local function loadPanel(path)
                local panel=setmetatable({import=resolve},{__index=_G})
                panels[path]=panel
                doscript(path,panel)
                return panel
            end
            loadPanel('/lua/ui/game/rangeoverlayparams.lua')
            local main=loadPanel('/lua/ui/game/gamemain.lua')
            main.InitOverlayFilters()
            local path='/lua/ui/game/multifunction.lua'
            local target=fromPlayer(path)
            local panel=loadPanel(path)
            target.ToggleMilitary=panel.ToggleMilitary
            target.ToggleIntel=panel.ToggleIntel
            target.ToggleStrategicView=panel.ToggleStrategicView
            -- The two unassigned legacy actions still resolve on PC.
            -- Keep their original handlers and do not create extra buttons.
            target.ToggleDefense=panel.ToggleDefense
            target.ToggleEconomy=panel.ToggleEconomy
            -- Reapply just the three in-match option keys, in the same
            -- order and with the same callbacks as optionslogic.Apply.
            local options=fromPlayer('/lua/ui/options/optionslogic.lua')
            local current=options.GetCurrent()
            local rangeKeys={allintel=true,allmilitary=true,strategic_overlay=true}
            for _,item in options.GetOptionsData().ui.items do
                if rangeKeys[item.key] then item.set(item.key,current[item.key],true) end
            end
        )lua");
    }
    void Refresh() { renderer.SetActive(filters.OverlayNames()); }
    RangeView View(float fraction) {
        RangeView view{s.receiver,s.orders,s.cursorState.current,fraction,&s.keyboard};
        if (brush && s.input.areaSelection) {
            const auto& paint=brush->paint;
            view.areaSelection=true;
            view.areaRadius=paint.radius;
            view.areaColor={paint.color[0],paint.color[1],paint.color[2],paint.color[3]};
        }
        return view;
    }

    bool Enabled() const {
        using Settings=draw::SceneRenderSettings;
        return Settings::ranges && Settings::ui && !s.frameServices.uiHidden;
    }
    // SceneRenderer::RangeTarget uses the last written layer. A frame
    // without rings must not sample either last frame's colors or the raw
    // vision texture that supplied this frame's depth pass.
    bool Submit(RangeLayers& layers,draw::TerrainTargets& inputs,float distance,float fraction) {
        inputs.fogIntel=nullptr;
        renderer.pass=0;
        if (!Enabled()) return true;
        auto& first=masks.temporary[0];
        auto& second=masks.visibility[0];
        if (!first || !second) return false;
        Refresh();
        layers.Render(renderer,View(fraction),0,distance,first,second);
        if (renderer.pass) inputs.fogIntel=(renderer.pass&1 ? first : second).get();
        return true;
    }
    bool Project(stockframe::View& v,draw::TerrainTargets& inputs,float fraction,float distance) {
        PlayerRangePass layers(v,renderer);
        if (Enabled() && !layers.Prepare(masks)) return false;
        bool ok=Submit(layers,inputs,distance,fraction);
        layers.Finish();
        return ok;
    }
};
} // namespace stockplay
