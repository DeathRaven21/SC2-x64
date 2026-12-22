#include "OptionsMenu.h"
#include "Localization.h"
#include "LuaCallObserver.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "OptionsKeyRows.h"
#include "gpg/Hash.h"
#include "gpg/Str.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace Moho {
namespace {
constexpr int pageSize=12;
struct RestoreTop {
    lua_State* lua;
    int top=lua_gettop(lua);
    ~RestoreTop() { lua_settop(lua,top); }
};
LuaObject Lookup(lua_State* lua,const char* name,bool argument) {
    RestoreTop top{lua};
    auto method=LuaImportedField(lua,"/lua/keymap/keymapper.lua",name);
    if (!method.Push()) return {};
    if (argument) lua_pushboolean(lua,0);
    if (LuaCallback(lua,argument?1:0,1,name)) return {};
    return LuaObject(lua,-1);
}
std::string Text(const LuaObject& value) {
    if (!value.State()) return {};
    RestoreTop top{value.State()};
    auto* str=value.PushArgument().ToString();
    return str?str:"";
}
int Order(const LuaObject& entry) {
    auto key=Text(LuaRawField(entry,"category"));
    auto order=LuaRawField(entry,"order");
    RestoreTop top{entry.State()};
    return int(gpg::HashBytes(key.data(),unsigned(key.size()))+unsigned(order.PushArgument().ToInteger()));
}
std::string Binding(const LuaObject& names,const std::string& input) {
    auto* lua=names.State();
    if (input.find('-')==std::string::npos) return LOC(lua,Text(LuaRawField(names,input.c_str())).c_str());
    std::vector<std::string> parts;
    gpg::STR_GetTokens(input.c_str(),"-",&parts);
    std::string result;
    for (auto& part:parts) {
        if (&part!=&parts.front()) result+=" + ";
        auto label=LuaRawField(names,part.c_str());
        if (!LuaIsNil(label)) result+=LOC(lua,Text(label).c_str());
    }
    return result;
}
int Round(float value) {
    float n=std::nearbyint(value);
    return n>=-0x1p31f && n<0x1p31f?int(n):std::numeric_limits<int>::min();
}
} // namespace

void OptionsMenu::PopulateBindings() {
    if (!host.lua) {
        if (host.displayBindings) host.displayBindings();
        return;
    }
    auto actions=Lookup(host.lua,"GetKeyActions",true);
    auto lookup=Lookup(host.lua,"GetKeyLookup",false);
    auto descriptions=LuaImportedField(host.lua,"/lua/keymap/keydescriptions.lua","keyDescriptions");
    auto names=LuaImportedField(host.lua,"/lua/keymap/properKeyNames.lua","properKeyNames");
    OptionsKeyRows labels;
    keyCount=0;
    if (LuaIsTable(actions) && LuaIsTable(lookup)) for (LuaTableIterator it(actions);it;++it) {
        auto bound=LuaRawField(lookup,it.Key());
        if (LuaIsNil(bound)) continue;
        auto name=Text(it.Key());
        auto description=LuaRawField(descriptions,name.c_str());
        if (LuaIsNil(description)) continue;
        OptionsKeyRows::Label label;
        label.action=LOC(host.lua,Text(description).c_str());
        int position=Order(it.Value());
        label.binding=Binding(names,Text(bound));
        labels.Add(position,std::move(label));
        ++keyCount;
    }
    int index=0;
    for (const auto& entry:labels.rows) {
        int row=index++-keyOffset;
        if (unsigned(row)>=pageSize || unsigned(row)>=keys.size()) continue;
        auto& key=keys[row];
        if (key.group) key.group->SetVisible(true);
        if (key.binding) key.binding->style.text=entry.second.binding;
        if (key.action) key.action->style.text=entry.second.action;
    }
    if (scrollbar && host.scrollRange)
        host.scrollRange(*scrollbar,0.f,float(keyCount),float(keyOffset),float(keyOffset+pageSize));
}

void OptionsMenu::Scroll(int target) {
    keyOffset=std::max(0,std::min(keyCount-pageSize,target));
    PopulateBindings();
}
void OptionsMenu::ScrollLines(float value) {
    Scroll(int(unsigned(keyOffset)+unsigned(Round(value))));
}
void OptionsMenu::ScrollPages(float value) { ScrollLines(value*pageSize); }
void OptionsMenu::ScrollTo(float value) { Scroll(Round(value)); }
} // namespace Moho
