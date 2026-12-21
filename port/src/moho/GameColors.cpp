#include "GameColors.h"
#include "DoScript.h"
#include "LuaTable.h"
#include "ScriptColor.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
LuaObject Item(const LuaObject& table,int index) {
    if (!LuaIsTable(table)) return {};
    auto* L=table.State();
    table.Push();
    lua_rawgeti(L,-1,int(unsigned(index)+1));
    LuaObject result(L,-1);
    lua_pop(L,2);
    return result;
}
} // namespace

GameColors& GetGameColors() {
    static GameColors colors;
    return colors;
}

const LuaObject& GameColors::Environment() {
    if (!mState) {
        mState=std::make_unique<ScriptState>();                                   // 0x539af0
        auto* L=mState->Get();
        lua_newtable(L);
        mEnvironment=LuaObject(L,-1);
        LuaReference env(L,-1);
        lua_pop(L,1);
        DoScript(L,"/lua/common/gameColors.lua",&env);
    }
    return mEnvironment;
}
LuaObject GameColors::Palette() { return LuaRawField(Environment(),"GameColors"); }

std::uint32_t GameColors::Select(int player,int faction,const char* field,const char* fallback) {
    auto palette=Palette();
    auto factions=LuaRawField(palette,"FactionColors");
    if (LuaIsNil(factions)) return SCR_Color(Item(LuaRawField(palette,fallback),player));
    return SCR_Color(LuaRawField(Item(Item(factions,faction),player),field));
}
std::uint32_t GameColors::Primary(int player,int faction) {
    return Select(player,faction,"primary","PlayerColors");
}
std::uint32_t GameColors::Secondary(int player,int faction) {
    return Select(player,faction,"secondary","SecondaryPlayerColors");
}
std::uint32_t GameColors::Icon(int player,int faction) {
    return Select(player,faction,"icon","ArmyColors");
}
std::string GameColors::PlayerString(int player) {
    auto item=Item(LuaRawField(Palette(),"PlayerColors"),player);
    if (!item.Push()) return {};
    auto* L=item.State();
    const char* text=lua_tostring(L,-1);
    std::string value=text ? text : "";
    lua_pop(L,1);
    return value;
}
int GameColors::PlayerCount() {
    auto players=LuaRawField(Palette(),"PlayerColors");
    if (!players.Push()) return 0;
    auto* L=players.State();
    int count=int(lua_objlen(L,-1));
    lua_pop(L,1);
    return count;
}
std::uint32_t GameColors::Civilian() { return SCR_Color(LuaRawField(Palette(),"CivilianArmyColor")); }
std::uint32_t GameColors::Unidentified() { return SCR_Color(LuaRawField(Palette(),"UnidentifiedColor")); }
int GameColors::ArmyIndex(std::uint32_t color) {
    auto colors=LuaRawField(Palette(),"ArmyColors");
    if (!LuaIsTable(colors)) return 3;
    int index=0;
    for (LuaTableIterator iter(colors);iter;++iter,++index) {
        if (SCR_Color(iter.Value())==color) return index;
    }
    return 3;
}

} // namespace Moho
