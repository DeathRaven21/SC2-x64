#include "OptionsMenu.h"
#include "Localization.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "SimVectorCount.h"
#include "UserOptions.h"
#include "UserPrefs.h"
#include "gpg/Str.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
struct RestoreTop {
    lua_State* state;
    int top=lua_gettop(state);
    ~RestoreTop() { lua_settop(state,top); }
};
std::string Text(const LuaObject& value) {
    if (!value.State()) return {};
    RestoreTop stack{value.State()};
    auto* p=value.PushArgument().ToString();
    return p?p:"";
}
template<class T> T Convert(const LuaObject& value,T (LuaArgument::*fn)() const) {
    if (!value.State()) return {};
    RestoreTop stack{value.State()};
    return (value.PushArgument().*fn)();
}
int Number(const LuaObject& value) { return Convert(value,&LuaArgument::ToInteger); }
bool Flag(const LuaObject& value) { return Convert(value,&LuaArgument::ToBoolean); }

template<unsigned width,class Item> void Append(std::vector<Item>& v,Item&& item) {
    if (v.size()==v.capacity()) v.reserve(SimVectorAppendCapacity<width>(v.size()));
    v.push_back(std::move(item));
}
} // namespace

ui::Scene* OptionsMenu::OptionPage(const std::string& group,const std::string& name) const {
    if (!host.controller) return name.find("videoadv_")==std::string::npos?menu:advanced;
    if (group=="controls") return controls;
    if (group=="ui") return interfacePage;
    if (group=="sound" || group=="video") return audioVideo;
    return nullptr;
}

void OptionsMenu::ReadOption(const std::string& group,const LuaObject& item) {
    Option value;
    value.key=Text(LuaRawField(item,"key"));
    value.group=group;
    auto custom=LuaRawField(item,"custom");
    auto states=LuaRawField(custom,"states");
    value.set=LuaRawField(item,"set");
    value.ignore=LuaRawField(item,"ignore");
    value.update=LuaRawField(item,"update");
    value.restart=Flag(LuaRawField(item,"restart"));
    value.tooltip=Text(LuaRawField(item,"tooltip_key"));
    auto fallback=LuaRawField(item,"default");
    auto& prefs=*host.preferences;
    auto path=[&] {
        return gpg::STR_Printf("profile.profiles.%d.options.%s",
                               prefs.ReadInt("profile.current",0),value.key.c_str());
    };
    bool defaultFlag=false,flag=false;
    std::string defaultText,text;
    bool discrete=true;
    switch (fallback.Type()) {
    case LUA_TBOOLEAN:
        value.type=Type::Boolean;
        defaultFlag=Flag(fallback);
        flag=prefs.ReadBool(path(),defaultFlag);
        break;
    case LUA_TNUMBER:
        value.type=Type::Number;
        value.defaultNumber=Number(fallback);
        value.number=prefs.ReadInt(path(),value.defaultNumber);
        if (auto min=LuaRawField(custom,"min");min.State() && !LuaIsNil(min)) {
            discrete=false;
            value.minimum=Number(min);
            value.maximum=Number(LuaRawField(custom,"max"));
            value.increment=Number(LuaRawField(custom,"inc"));
            if (host.controller) {
                auto step=LuaRawField(custom,"inc_360");
                if (!LuaIsNil(step)) value.increment=Number(step);
            }
        }
        break;
    case LUA_TSTRING:
        value.type=Type::String;
        defaultText=Text(fallback);
        text=prefs.ReadString(path(),defaultText);
        break;
    default:
        discrete=false;
        break;
    }
    if (discrete && LuaIsTable(states)) for (LuaTableIterator it(states);it;++it) {
        Choice choice;
        choice.text=LOC(host.lua,Text(LuaRawField(it.Value(),"text")).c_str());
        auto key=LuaRawField(it.Value(),"key");
        int i=int(value.choices.size());
        // Repeated state keys select their last occurrence in iteration order.
        switch (value.type) {
        case Type::Boolean:
            choice.flag=Flag(key);
            if (choice.flag==flag) value.index=i;
            if (choice.flag==defaultFlag) value.defaultIndex=i;
            break;
        case Type::Number:
            choice.number=Number(key);
            if (choice.number==value.number) value.index=i;
            if (choice.number==value.defaultNumber) value.defaultIndex=i;
            break;
        case Type::String:
            choice.key=Text(key);
            if (choice.key==text) value.index=i;
            if (choice.key==defaultText) value.defaultIndex=i;
            break;
        }
        Append<64>(value.choices,std::move(choice));
    }
    auto field=LuaRawField(item,host.controller?"joy_control":"ui_control");
    if (!LuaIsNil(field)) {
        auto name=Text(field);
        if (auto* scene=OptionPage(group,name)) if (auto* widget=scene->Find(name.c_str())) {
            if (widget->kind==ui::Kind::Bar) value.bar=widget;
            if (widget->kind==ui::Kind::Label) value.label=widget;
            widget->userData=int(values.size());
        }
    }
    Append<208>(values,std::move(value));
}

void OptionsMenu::LoadValues() {
    if (!host.lua || !host.preferences) {
        if (host.loadValues) host.loadValues();
        return;
    }
    EnsureUserProfile(host.lua,"Default");
    // An empty account name keeps the active local profile. Selecting
    // another name here would create a new profile just by opening the menu.
    // In a running game, avoid overwriting an already selected identity.
    if (!host.profileName.empty() && (!host.inGame || GetUserProfileName(host.lua)!=host.profileName))
        host.preferences->SelectProfile(host.lua,host.profileName,host.profileAccountId);
    values.clear();
    auto options=LuaImportedField(host.lua,"/lua/ui/options/options.lua","options");
    if (!LuaIsTable(options)) return;
    for (LuaTableIterator group(options);group;++group) {
        auto name=Text(group.Key());
        auto items=LuaRawField(group.Value(),"items");
        if (LuaIsTable(items)) for (LuaTableIterator it(items);it;++it) ReadOption(name,it.Value());
    }
}
} // namespace Moho
