#include "SkirmishMenu.h"
#include "Disk.h"
#include "Localization.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "SimVectorCount.h"
#include "UIMap.h"
#include "gpg/ByteString.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
std::string Text(const LuaObject& table,const char* key) {
    auto value=LuaRawField(table,key);
    if (!value.Push()) return {};
    auto* text=lua_tostring(value.State(),-1);
    std::string result=text?text:"";
    lua_pop(value.State(),1);
    return result;
}
int Number(const LuaObject& value) {
    if (!value.Push()) return 0;
    int result=LuaArgument(value.State(),-1).ToInteger();
    lua_pop(value.State(),1);
    return result;
}
} // namespace

bool SkirmishMenu::PreloadMovies() {
    for (auto* movie:{"/movies/UEF_load.usm","/movies/illuminate_load.usm","/movies/cybran_load.usm"}) {
        if (host.preload) host.preload(movie);
        else DISK_Preload(movie);
    }
    preload.reset();
    return true;
}

void SkirmishMenu::Initialize() {
    menu=host.load("skirmish_menu","frontend_skirmish");
    if (menu) host.transitions.SetVisible(*menu,false);
    initialized=true;
}

void SkirmishMenu::Shutdown() {
    {
        std::lock_guard guard(listeners->lock);
        preload.reset();
    }
    host.remove("skirmish_menu");
    options.clear();
    loaded=initialized=false;
    menu=nullptr;
    contextY=nullptr;
    playerList=ui::ListBox{};
    mapList=ui::ListBox{};
}

void SkirmishMenu::LoadOptions() {
    active=false;
    slots.clear();
    globalOptions=LuaImportedField(host.lua,"/lua/ui/lobby/lobbyOptions.lua","globalOpts");
    for (LuaTableIterator it(globalOptions);it;++it) {
        const auto& item=it.Value();
        auto index=LuaRawField(item,"ui_index");
        if (LuaIsNil(index)) continue;
        Option option;
        option.index=Number(index);
        option.initial=int(unsigned(Number(LuaRawField(item,"default")))-1u);
        option.selected=option.initial;
        option.key=Text(item,"key");
        option.help=Text(item,"help");
        option.label=Text(item,"label");
        option.pref=Text(item,"pref");
        if (host.controller) option.controllerOverride=Text(item,"x360_override");
        for (LuaTableIterator value(LuaRawField(item,"values"));value;++value) {
            const auto& entry=value.Value();
            SkirmishSetup::Choice choice;
            choice.key=Text(entry,"key");
            choice.help=LOC(host.lua,Text(entry,"help").c_str());
            choice.name=LOC(host.lua,Text(entry,"text").c_str());
            auto& choices=option.values;
            if (choices.size()==choices.capacity())
                choices.reserve(SimVectorAppendCapacity<0x54>(choices.size()));
            choices.push_back(std::move(choice));
            // The original consults the current preference again for every
            // value, so the last match wins when keys occur more than once.
            if (host.preferenceText) {
                int profile=host.preferenceInt?host.preferenceInt("profile.current",0):0;
                auto path=gpg::ByteString::Formatted("profile.profiles.%d.options.%s",profile,option.key.c_str());
                if (host.preferenceText(path.Text(),"")==choices.back().key)
                    option.selected=int(choices.size()-1);
            }
        }
        if (options.size()==options.capacity())
            options.reserve(SimVectorAppendCapacity<0xa8>(options.size()));
        options.push_back(std::move(option));
    }
    name.clear();
    names.Load(host.lua);
    if (!host.controller) dropdownSource=nullptr;
    for (int i=1;i<=(host.controller?4:8);++i) {
        auto id="p"+std::to_string(i)+(host.controller?"_bg":"_micon");
        auto* e=menu?menu->Find(id.c_str()):nullptr;
        if (host.controller) {
            if (e && e->checked) {
                e->checked=false;
                if (host.refresh) host.refresh(*e);
            }
        } else if (e) e->SetVisible(false);
        ui::MapSlot<8>(slots,i)=false;
    }
    if (host.controller) {
        contextY=menu?menu->Find("g_context_y"):nullptr;
        if (contextY) contextY->SetVisible(false);
    } else if (menu) {
        playerList.element=menu->Find("lb_name_dropdown");
        if (playerList.element) {
            auto remove=host.localize?host.localize("skirmish_menu","player_remove"):"player_remove";
            playerList.Append(remove.c_str());
            if (host.catalog) for (const auto& ai:host.catalog->AI()) playerList.Append(ai.name.c_str());
        }
    }
    loaded=true;
}
} // namespace Moho
