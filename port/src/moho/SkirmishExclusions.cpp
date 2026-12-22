#include "SkirmishExclusions.h"
#include "ExclusionMessages.h"
#include "GameSessionManager.h"
#include "Localization.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "MauiEvent.h"
#include "UISceneNavigation.h"
#include <cstdlib>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
using Action=ExclusionAction;
struct Binding { const char* name; Action action; };
constexpr Binding callbacks[]{
    {"ExclusionsPress",Action::Press},
    {"ExclusionsAccept",Action::Accept},
    {"ExclusionsCancel",Action::Cancel},
    {"FrontendPopupAnalogHandler",Action::Analog},
    {"FrontendPopupButtonHandler",Action::Button}
};
LuaObject Restrictions(lua_State* lua) {
    return LuaImportedField(lua,"/lua/ui/lobby/restrictedUnitsData.lua","restrictedUnits");
}
std::string Text(const LuaObject& value) {
    if (!value.Push()) return {};
    auto* str=lua_tostring(value.State(),-1);
    std::string result=str?str:"";
    lua_pop(value.State(),1);
    return result;
}
int Index(const LuaObject& value) {
    if (!value.Push()) return 0;
    auto result=LuaArgument(value.State(),-1).ToInteger();
    lua_pop(value.State(),1);
    return result;
}
} // namespace

void SkirmishExclusions::Initialize() {
    active=false;
    menu=host.load("skirmish_exclusions",host.controller?"frontend_popup":"frontend_mp_exclusions");
    if (menu) host.transitions.SetVisible(*menu,false);
    initialized=true;
}

void SkirmishExclusions::Shutdown() {
    // The two popup actions are shared with the player selector.
    if (host.unbind) {
        host.unbind("FrontendPopupAnalogHandler");
        host.unbind("FrontendPopupButtonHandler");
    }
    if (host.remove) host.remove("skirmish_exclusions");
    initialized=false;
}

void SkirmishExclusions::Activate(bool show) {
    if (!initialized) Initialize();
    active=show;
    if (menu) host.transitions.SetVisible(*menu,show);
    if (!show) {
        if (host.focus) host.focus(previous);
        previous=nullptr;
        for (const auto& cb:callbacks) host.unbind(cb.name);
        return;
    }
    if (!menu) return;
    if (host.controller) {
        Visible("g_defaults",false);
        previous=host.currentFocus?host.currentFocus():nullptr;
        if (host.focus) host.focus(menu->Find("g_selection_group"));
        selected=menu->Find("selection01");
    }
    for (const auto& cb:callbacks) host.bind(cb.name,cb.action);
    if (host.session && host.session->ReadGame(game)) Populate();
}

void SkirmishExclusions::Visible(const std::string& name,bool show) {
    if (auto* e=menu->Find(name.c_str())) e->SetVisible(show);
}
void SkirmishExclusions::Check(ui::Element& e,bool value) {
    if (e.checked==value) return;
    e.checked=value;
    if (host.refresh) host.refresh(e);
}
void SkirmishExclusions::Arrows(int row,bool show) {
    auto name="sel0"+std::to_string(row)+"_arrow_";
    Visible(name+"l",show);
    Visible(name+"r",show);
}

void SkirmishExclusions::Row(int row,const std::string& text,bool excluded) {
    if (!selected) return;
    auto suffix="0"+std::to_string(row);
    if (auto* button=menu->Find(("selection"+suffix).c_str())) {
        button->SetVisible(true);
        Check(*button,selected->selectionIndex==button->selectionIndex);
    }
    if (auto* key=menu->Find(("key"+suffix).c_str())) key->style.text=LOC(host.lua,text.c_str());
    Visible("check"+suffix,excluded);
    Visible("value"+suffix,false);
    Visible("faction02",false);
    Visible("color03",false);
    Visible("value02_right",false);
    for (int i=1;i<=pageSize;++i)
        Arrows(i,menu->Find(("selection0"+std::to_string(i)).c_str())==selected);
}

void SkirmishExclusions::Populate() {
    auto list=Restrictions(host.lua);
    count=0;
    if (host.controller) {
        for (int i=1;i<=pageSize;++i) Visible("selection0"+std::to_string(i),false);
        if (auto* title=menu->Find("label_title"))
            title->style.text=host.localize?host.localize("skirmish_exclusions","title"):"title";
    }
    for (LuaTableIterator it(list);it;++it,++count) {
        if (host.controller && (count<offset || count>=offset+pageSize)) continue;
        bool excluded=game.mOptions.count(Text(it.Key()))!=0;
        if (host.controller) {
            // The row helper localizes this result a second time.
            auto label=LOC(host.lua,Text(LuaRawField(it.Value(),"name")).c_str());
            Row(count-offset+1,label,excluded);
        } else {
            int row=Index(LuaRawField(it.Value(),"ui_index"));
            Visible("exc_"+std::to_string(row)+"_check",excluded);
        }
    }
    if (host.controller) Select(selected);
}

void SkirmishExclusions::Select(ui::Element* next) {
    if (selected) {
        Check(*selected,false);
        Arrows(selected->selectionIndex+1,false);
    }
    selected=next;
    if (!selected) return;
    int row=selected->selectionIndex+1;
    if (host.session && host.session->Active()) {
        Check(*selected,true);
        Arrows(row,true);
    }
    if (host.optionHelp) host.optionHelp(row);
    Visible("label_tooltip",false);
}

void SkirmishExclusions::Flip(const std::string& key) {
    auto& values=game.mOptions;
    auto it=values.find(key);
    if (it!=values.end()) values.erase(it);
    else {
        ui::CheckMapSize<0x1c>(values.size());
        values.insert(key);
    }
}
void SkirmishExclusions::ToggleSelected() {
    if (!host.session || !host.session->Active() || !selected) return;
    auto list=Restrictions(host.lua);
    int index=offset+selected->selectionIndex;
    for (LuaTableIterator it(list);it;++it) if (index--==0) {
        Flip(Text(it.Key()));
        break;
    }
    Populate();
}
void SkirmishExclusions::Toggle(const char* key) {
    if (!host.session || !host.session->Active()) return;
    auto list=Restrictions(host.lua);
    if (!LuaIsNil(LuaRawField(list,key))) Flip(key);
    Populate();
}

void SkirmishExclusions::Accept() {
    Activate(false);
    if (!host.session || !host.session->Active()) return;
    GSMGameData current;
    if (!host.session->ReadGame(current)) return;
    if (host.multiplayer && *host.multiplayer) {
        auto list=Restrictions(host.lua);
        ExclusionMessages messages;
        auto record=[&](const std::string& key,const char* state) {
            auto item=LuaRawField(list,key.c_str());
            auto name=Text(LuaRawField(item,"name"));
            if (name.empty()) return;
            auto value=LOC(host.lua,state);
            auto label=LOC(host.lua,name.c_str());
            AddExclusionMessage(messages,gpg::ByteString::Formatted("%s %s",label.c_str(),value.c_str()));
        };
        for (auto& key:game.mOptions) if (!current.mOptions.count(key)) record(key,"<LOC _On>On");
        for (auto& key:current.mOptions) if (!game.mOptions.count(key)) record(key,"<LOC _Off>Off");
        if (!messages.empty()) {
            if (host.session->Active()) for (auto& player:current.mPlayers) player.second.mUnknown2D=false;
            if (host.announce) for (const auto& line:messages) {
                auto* title=menu->Find("label_title");
                host.announce(title?title->style.text:"",line.Text());
            }
        }
    }
    current.mOptions=game.mOptions;
    game=std::move(current);
    if (host.submitGame) host.submitGame(game,host.session->LocalPlayer().mUnknown10);
    if (host.refreshOptions) host.refreshOptions();
}

void SkirmishExclusions::Move(const MauiEvent& event) {
    if (event.type!=MET_JoystickAnalogMotion || event.axis!=EMJA_LeftThumbstick) return;
    if (std::abs(int(event.joystickY))>7849) {
        auto* next=ui::Navigate(selected,7,event.sampleX,event.sampleY,90.f,2,false);
        if (!next) return;
        if (next!=selected) {
            if (next->visible) Select(next);
        } else if (next->name=="selection01") {
            if (offset) { --offset;Populate(); }
        } else if (offset<count-pageSize) { ++offset;Populate(); }
    } else if (std::abs(int(event.joystickX))>7849) ToggleSelected();
}

bool SkirmishExclusions::Dispatch(ExclusionAction action,const MauiEvent& event,const char* argument) {
    switch (action) {
    case Action::Press: Toggle(argument);break;                                // 0xc6c410
    case Action::Accept: Accept();break;                                       // 0xc6c4a0
    case Action::Cancel: Activate(false);break;                                // 0xc6c510
    case Action::Analog: Move(event);break;
    case Action::Button:                                                       // 0xc6c580
        if (event.type!=MET_JoystickButtonRelease) return false;
        if (event.button==EMJB_B) Activate(false);
        else if (event.button==EMJB_A) Accept();
        break;
    }
    return true;
}
} // namespace Moho
