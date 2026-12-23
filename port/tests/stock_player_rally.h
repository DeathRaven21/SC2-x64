#pragma once
#include "stock_world_input.h"
#include "../src/moho/CommandMarkers.h"
#include "../src/moho/HudControllerLua.h"
#include "../src/moho/UIWorldMesh.h"
#include <algorithm>
#include <cstring>

namespace stockplay {
using namespace Moho;
// Each live UI owns a tree. The actors must be released before the
// renderer they are linked to and after the last draw that borrows them.
struct PlayerWorldMeshes {
    stockworld::Session& s;
    draw::MeshRenderer renderer;
    UIWorldMeshBindings meshes;

    PlayerWorldMeshes(stockworld::Session& source,LuaInitGroups& groups):s(source),meshes(groups) {}
    void Initialize() {
        renderer.Tree().Resize(s.sim.mMap->Width(),s.sim.mMap->Height());
        meshes.context={s.sim.mRules,&ResourceManager::Get(),&renderer};
        meshes.context.tick=s.receiver.tick;
    }
    void Prepare(draw::CommandMarkers& markers,float fraction) {
        // SetStance runs on the shared game beat. The PC advances its
        // mesh sample counter once per render at 0xa0065f.
        unsigned frame=++meshes.context.tick;
        if (meshes.Size())
            markers.AppendStatic(renderer,ResourceManager::Get(),s.camera,frame,fraction);
    }
    static UserMesh* VisibleUEF(const draw::CommandMarkers& markers) {
        UserMesh* result=nullptr;
        for (auto& actor:markers.Visible()) {
            auto* m=actor.mesh;
            if (!m || !m->resource || actor.animated || m->effect!=10.f ||
                m->resource->mName.find("uef_rally")==std::string::npos) continue;
            if (result) return nullptr;
            result=m;
        }
        return result;
    }
};

// CampaignUnits installs the selection hooks before its first OnSync.
// Register these separately only for ordinary live skirmishes.
struct PlayerRally {
    stockworld::Session& s;
    LuaInitGroups groups;
    PlayerWorldMeshes actors{s,groups};

    explicit PlayerRally(stockworld::Session& source):s(source) {}
    void Bind() {
        actors.Initialize();
        groups.user.Apply(s.L);
        // GameHud updates from the resulting selection every frame. Bind
        // the original selection form without replacing unrelated UI hooks.
        LuaInitGroups events;
        ui::HudControllerBindings hud(events);
        for (auto* form=events.user.First();form;form=form->Next())
            if (!std::strcmp(form->Name(),"UIGameSelectionChanged")) form->Apply(s.L);
        stockskirmish::Script(s.L,R"lua(
            ConvertCClassToLuaClass(moho.world_mesh_methods)
            ConvertCClassToLuaClass(moho.WldUIProvider_methods)
            local modules={}
            local function resolve(path)
                local key=string.lower(path)
                if modules[key] then return modules[key] end
                if key=='/lua/ui/game/gamemain_pc.lua' or key=='/lua/ui/game/gamemain_console.lua' or
                   key=='/lua/ui/game/rallypoint.lua' or key=='/lua/ui/controls/worldmesh.lua' or
                   key=='/lua/ui/game/wlduiprovider.lua' then
                    local panel=setmetatable({import=resolve},{__index=_G})
                    modules[key]=panel
                    doscript(key,panel)
                    return panel
                end
                return import(path)
            end
            local main=import('/lua/ui/game/gamemain.lua')
            local game=setmetatable({import=resolve},{__index=_G})
            doscript('/lua/ui/game/gamemain.lua',game)
            main.OnSelectionChanged=game.OnSelectionChanged
        )lua");
    }
};
} // namespace stockplay
