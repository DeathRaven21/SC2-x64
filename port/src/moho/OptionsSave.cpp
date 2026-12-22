#include "OptionsMenu.h"
#include "LuaCallObserver.h"
#include "LuaTable.h"
#include "UIDialog.h"
#include "UserPrefs.h"
#include "gpg/Str.h"

namespace Moho {
namespace {
using Option=OptionsMenu::Option;
struct RestoreTop {
    lua_State* state;
    int top=lua_gettop(state);
    ~RestoreTop() { lua_settop(state,top); }
};

std::string StoredString(const Option& option) {
    auto& key=option.choices[option.index].key;
    auto callback=option.ignore;                                               // 0xc66460, 0xc62470
    auto* lua=callback.State();
    if (!lua || LuaIsNil(callback)) return key;
    RestoreTop top{lua};
    if (!callback.Push()) return key;
    lua_pushstring(lua,key.c_str());                                          // 0xc68a50
    if (LuaCallback(lua,1,1,"ignore")) return key;
    std::size_t size=0;
    auto* data=lua_tolstring(lua,-1,&size);                                    // 0xc6a050
    return data?std::string(data,size):std::string();
}

void Store(const LuaObject& options,const Option& value) {
    auto* lua=options.State();
    RestoreTop top{lua};
    options.Push();
    lua_pushstring(lua,value.key.c_str());
    if (value.type==OptionsMenu::Type::String) lua_pushstring(lua,StoredString(value).c_str());
    else value.PushValue(lua);
    lua_rawset(lua,-3);
}

void Apply(const Option& value,bool flag) {                                   // 0xc688b0, 0xc68980, 0xc68b70
    auto callback=value.set;
    auto* lua=callback.State();
    RestoreTop top{lua};
    if (!callback.Push()) return;
    lua_pushstring(lua,value.key.c_str());
    value.PushValue(lua);
    lua_pushboolean(lua,flag);
    LuaCallback(lua,3,0,"set");
}
} // namespace

bool OptionsMenu::Option::HasValue() const {
    return (type==Type::Number && choices.empty()) || unsigned(index)<choices.size();
}
void OptionsMenu::Option::PushValue(lua_State* lua) const {
    switch (type) {
    case Type::Boolean: lua_pushboolean(lua,choices[index].flag);break;
    case Type::Number: lua_pushnumber(lua,float(choices.empty()?number:choices[index].number));break;
    case Type::String: lua_pushstring(lua,choices[index].key.c_str());break;
    }
}

void OptionsMenu::SavePreferences() {
    if (host.preferences && host.preferences->HasFile()) host.preferences->Save();
}

bool OptionsMenu::PreferencesBlocked() const {
    return host.blockPreferenceSave || (host.preferences && host.preferences->Corrupted());
}

void OptionsMenu::SaveValues(bool forceAll,bool applyFlag) {
    if (!host.preferences) {
        if (host.saveValues) host.saveValues(forceAll,applyFlag);
        return;
    }
    auto& prefs=*host.preferences;
    auto profile=prefs.Read("profile");
    if (!LuaIsNil(profile)) {
        auto current=prefs.ReadInt("profile.current",0);
        auto options=prefs.Read(gpg::STR_Printf("profile.profiles.%d.options",current));
        bool deferred=false;
        if (LuaIsTable(options)) for (auto& v:values) {
            if ((!v.label && !v.bar) || (!v.changed && !forceAll) || !v.HasValue()) continue;
            Store(options,v);
            if (v.set.State() && !LuaIsNil(v.set)) {
                // A filtered string is saved above. Lua receives the original choice.
                if (v.type==Type::String && v.key=="primary_adapter" &&
                    (host.adapterRestricted || (host.viewCount>1 && v.choices[v.index].key=="windowed")))
                    deferred=true;
                else Apply(v,applyFlag);
            }
            // Adapter deferral remains active through the rest of this pass.
            if ((v.changed && v.restart) || deferred) {
                auto ok=host.localize?host.localize(nullptr,"dialog_ok"):"dialog_ok";
                auto message=host.localize?host.localize("options","options_restart"):"options_restart";
                if (host.restartPrompt) host.restartPrompt(message.c_str(),ok.c_str());
                else if (host.dialog) {
                    DialogRequest request;
                    request.text=message.c_str();
                    request.labels[0]=ok.c_str();
                    request.pause=true;
                    host.dialog(request);
                }
            }
        }
        prefs.WriteObject("profile",profile);
    }
    if (!PreferencesBlocked()) SavePreferences();
}
} // namespace Moho
