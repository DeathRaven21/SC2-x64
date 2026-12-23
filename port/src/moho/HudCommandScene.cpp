#include "HudCommandScene.h"
#include "LuaTable.h"
#include "DoScript.h"
#include "LuaUtility.h"
extern "C" {
#include <lua.h>
}

namespace Moho::ui {
namespace {
// A viewer may load a single scene before userInit has installed import.
// Use the module cache in a player and a private table in that viewer.
LuaObject ModuleField(lua_State* L,const char* file,const char* name) {
    if (!L) throw LuaRuntimeError(file);
    lua_getglobal(L,"import");
    bool ready=lua_isfunction(L,-1);
    lua_pop(L,1);
    if (ready) return LuaImportedField(L,file,name);
    lua_newtable(L);
    LuaReference scope(L,-1);
    LuaObject env(L,-1);
    lua_pop(L,1);
    if (!DoScript(L,file,&scope)) throw LuaRuntimeError(file);
    return LuaRawField(env,name);
}

using Id=CommandAction;
constexpr const char* actionNames[]={
    "CommandAttack","CommandStop","CommandAssist","CommandMove","CommandPatrol",
    "CommandFireMode","CommandXtra","CommandJoystickButtonHandler","CommandJoystickAnalogHandler",
    "CommandEnter","CommandHide","ToggleFireModeOptions","ShowRetaliateToolTip","HideRetaliateToolTip"
};
constexpr const char* pc[]{
    "grp_command_ttip","grp_cmd_res_ttip","label_mass_g2","label_energy_g2",
    "label_nuke_g2","label_anti_nuke_g2","label_emp_g2","label_redirect_nuke_g2"
};
} // namespace

void HudCommandScene::Initialize() {
    panel.controller=host.controller;
    panel.transitions=host.transitions;
    orders=ModuleField(host.lua,"/lua/ui/game/Commands/orderstable.lua","UIOrdersTable");
    auto find=[&](const std::string& name) {
        return panel.scene?panel.scene->Find(name.c_str()):nullptr;
    };
    auto bind=[&](Id action) {
        if (host.bind) host.bind(actionNames[unsigned(action)],action);
    };
    panel.scene=host.load?host.load("hud_commands",host.controller?"ingame_abilities":"hud_commands"):nullptr;
    if (host.controller) {
        commands=host.load?host.load("ingame_commands","ingame_commands"):nullptr;
        if (commands) panel.transitions.SetVisible(*commands,false);
        constexpr const char* compass[]={"up","lf","rt","dn"};
        for (unsigned i=0;i<directions.size();++i) {
            auto prefix=std::string(i<4?"l_":"r_")+compass[i%4];
            auto& item=directions[i];
            item.icon=find(prefix+"_icon");
            item.flash=find(prefix+"_flash");
            item.status=find(prefix+"_status");
            item.index=i%4;
        }
        for (unsigned i=0;i<counts.size();++i) {
            const auto key=std::string(compass[i])+"_count";
            auto& row=counts[i];
            row.background=find(key+"bg");
            row.value=find(key+"val");
            row.queued=find(key+"queue");
        }
        for (unsigned i=0;i<costs.size();++i) {
            auto n=std::to_string(i+1);
            costs[i]={find("g_cost_0"+n),find("cost_icon_0"+n),
                      find("cost_mass_val_0"+n),find("cost_energy_val_0"+n)};
        }
    } else {
        keys=ModuleField(host.lua,"/lua/keymap/defaultKeyMap.lua","keymapTooltipHotkeys");
    }
    if (panel.scene) panel.transitions.SetVisible(*panel.scene,false);
    for (unsigned i=0;i<=unsigned(Id::Extra);++i) bind(Id(i));
    if (host.controller) {
        bind(Id::Button);
        bind(Id::Analog);
    } else {
        for (unsigned i=0;i<labels.size();++i) labels[i]=find(pc[i]);
        for (unsigned i=4;i<labels.size();++i)
            if (labels[i]) labels[i]->SetVisible(false);
        for (unsigned i=unsigned(Id::Enter);i<std::size(actionNames);++i) bind(Id(i));
    }

    // These two controller icon requests occur on both input layouts.
    if (host.prefetch) for (LuaTableIterator it(orders);it;++it) {
        auto field=LuaRawField(it.Value(),"bitmapId");
        if (!field.Push()) continue;
        const auto* bitmap=lua_tostring(host.lua,-1);
        if (!bitmap) { lua_pop(host.lua,1);continue; }
        std::string value=bitmap;
        lua_pop(host.lua,1);
        auto root="/textures/ui/common/icons/orders/360_hd_"+value;
        host.prefetch(root+"_u.dds");
        host.prefetch(root+"_d.dds");
    }
    if (host.installOrderHandler) host.installOrderHandler();
}

void HudCommandScene::Shutdown() {
    auto unbind=[&](Id action) {
        if (host.unbind) host.unbind(actionNames[unsigned(action)]);
    };
    for (unsigned i=0;i<=unsigned(Id::Extra);++i) unbind(Id(i));
    if (host.controller) {
        unbind(Id::Button);
        unbind(Id::Analog);
        if (host.remove) host.remove("ingame_commands");
        commands=nullptr;
    } else {
        // The PC shutdown path explicitly unregisters this trio twice.
        for (unsigned pass=0;pass<2;++pass)
            for (auto id:{Id::Enter,Id::Hide,Id::Options}) unbind(id);
        unbind(Id::ShowTip);
        unbind(Id::HideTip);
    }
    if (host.remove) host.remove("hud_commands");
    panel.scene=nullptr;
}
} // namespace Moho::ui
