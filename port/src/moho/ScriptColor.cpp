#include "ScriptColor.h"
#include "gpg/Str.h"
#include <cstring>
#include <map>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
struct NamedColor { const char* name; uint32_t value; };
// 0x133f2a8. Enumeration uses the original spelling and insertion order.
constexpr NamedColor colors[]={
    {"AliceBlue",0xfff0f8ffu},
    {"AntiqueWhite",0xfffaebd7u},
    {"Aqua",0xff00ffffu},
    {"Aquamarine",0xff7fffd4u},
    {"Azure",0xfff0ffffu},
    {"Beige",0xfff5f5dcu},
    {"Bisque",0xffffe4c4u},
    {"Black",0xff000000u},
    {"BlanchedAlmond",0xffffebcdu},
    {"Blue",0xff0000ffu},
    {"BlueViolet",0xff8a2be2u},
    {"Brown",0xffa52a2au},
    {"BurlyWood",0xffdeb887u},
    {"CadetBlue",0xff5f9ea0u},
    {"Chartreuse",0xff7fff00u},
    {"Chocolate",0xffd2691eu},
    {"Coral",0xffff7f50u},
    {"CornflowerBlue",0xff6495edu},
    {"Cornsilk",0xfffff8dcu},
    {"Crimson",0xffdc143cu},
    {"Cyan",0xff00ffffu},
    {"DarkBlue",0xff00008bu},
    {"DarkCyan",0xff008b8bu},
    {"DarkGoldenrod",0xffb8860bu},
    {"DarkGray",0xffa9a9a9u},
    {"DarkGreen",0xff006400u},
    {"DarkKhaki",0xffbdb76bu},
    {"DarkMagenta",0xff8b008bu},
    {"DarkOliveGreen",0xff556b2fu},
    {"DarkOrange",0xffff8c00u},
    {"DarkOrchid",0xff9932ccu},
    {"DarkRed",0xff8b0000u},
    {"DarkSalmon",0xffe9967au},
    {"DarkSeaGreen",0xff8fbc8bu},
    {"DarkSlateBlue",0xff483d8bu},
    {"DarkSlateGray",0xff2f4f4fu},
    {"DarkTurquoise",0xff00ced1u},
    {"DarkViolet",0xff9400d3u},
    {"DeepPink",0xffff1493u},
    {"DeepSkyBlue",0xff00bfffu},
    {"DimGray",0xff696969u},
    {"DodgerBlue",0xff1e90ffu},
    {"Firebrick",0xffb22222u},
    {"FloralWhite",0xfffffaf0u},
    {"ForestGreen",0xff228b22u},
    {"Fuchsia",0xffff00ffu},
    {"Gainsboro",0xffdcdcdcu},
    {"GhostWhite",0xfff8f8ffu},
    {"Gold",0xffffd700u},
    {"Goldenrod",0xffdaa520u},
    {"Gray",0xff808080u},
    {"Green",0xff008000u},
    {"GreenYellow",0xffadff2fu},
    {"Honeydew",0xfff0fff0u},
    {"HotPink",0xffff69b4u},
    {"IndianRed",0xffcd5c5cu},
    {"Indigo",0xff4b0082u},
    {"Ivory",0xfffffff0u},
    {"Khaki",0xfff0e68cu},
    {"Lavender",0xffe6e6fau},
    {"LavenderBlush",0xfffff0f5u},
    {"LawnGreen",0xff7cfc00u},
    {"LemonChiffon",0xfffffacdu},
    {"LightBlue",0xffadd8e6u},
    {"LightCoral",0xfff08080u},
    {"LightCyan",0xffe0ffffu},
    {"LightGoldenrodYellow",0xfffafad2u},
    {"LightGray",0xffd3d3d3u},
    {"LightGreen",0xff90ee90u},
    {"LightPink",0xffffb6c1u},
    {"LightSalmon",0xffffa07au},
    {"LightSeaGreen",0xff20b2aau},
    {"LightSkyBlue",0xff87cefau},
    {"LightSlateGray",0xff778899u},
    {"LightSteelBlue",0xffb0c4deu},
    {"LightYellow",0xffffffe0u},
    {"Lime",0xff00ff00u},
    {"LimeGreen",0xff32cd32u},
    {"Linen",0xfffaf0e6u},
    {"Magenta",0xffff00ffu},
    {"Maroon",0xff800000u},
    {"MediumAquamarine",0xff66cdaau},
    {"MediumBlue",0xff0000cdu},
    {"MediumOrchid",0xffba55d3u},
    {"MediumPurple",0xff9370dbu},
    {"MediumSeaGreen",0xff3cb371u},
    {"MediumSlateBlue",0xff7b68eeu},
    {"MediumSpringGreen",0xff00fa9au},
    {"MediumTurquoise",0xff48d1ccu},
    {"MediumVioletRed",0xffc71585u},
    {"MidnightBlue",0xff191970u},
    {"MintCream",0xfff5fffau},
    {"MistyRose",0xffffe4e1u},
    {"Moccasin",0xffffe4b5u},
    {"NavajoWhite",0xffffdeadu},
    {"Navy",0xff000080u},
    {"OldLace",0xfffdf5e6u},
    {"Olive",0xff808000u},
    {"OliveDrab",0xff6b8e23u},
    {"Orange",0xffffa500u},
    {"OrangeRed",0xffff4500u},
    {"Orchid",0xffda70d6u},
    {"PaleGoldenrod",0xffeee8aau},
    {"PaleGreen",0xff98fb98u},
    {"PaleTurquoise",0xffafeeeeu},
    {"PaleVioletRed",0xffdb7093u},
    {"PapayaWhip",0xffffefd5u},
    {"PeachPuff",0xffffdab9u},
    {"Peru",0xffcd853fu},
    {"Pink",0xffffc0cbu},
    {"Plum",0xffdda0ddu},
    {"PowderBlue",0xffb0e0e6u},
    {"Purple",0xff800080u},
    {"Red",0xffff0000u},
    {"RosyBrown",0xffbc8f8fu},
    {"RoyalBlue",0xff4169e1u},
    {"SaddleBrown",0xff8b4513u},
    {"Salmon",0xfffa8072u},
    {"SandyBrown",0xfff4a460u},
    {"SeaGreen",0xff2e8b57u},
    {"SeaShell",0xfffff5eeu},
    {"Sienna",0xffa0522du},
    {"Silver",0xffc0c0c0u},
    {"SkyBlue",0xff87ceebu},
    {"SlateBlue",0xff6a5acdu},
    {"SlateGray",0xff708090u},
    {"Snow",0xfffffafau},
    {"SpringGreen",0xff00ff7fu},
    {"SteelBlue",0xff4682b4u},
    {"Tan",0xffd2b48cu},
    {"Teal",0xff008080u},
    {"Thistle",0xffd8bfd8u},
    {"Tomato",0xffff6347u},
    {"Turquoise",0xff40e0d0u},
    {"Violet",0xffee82eeu},
    {"Wheat",0xfff5deb3u},
    {"White",0xffffffffu},
    {"WhiteSmoke",0xfff5f5f5u},
    {"Yellow",0xffffff00u},
    {"YellowGreen",0xff9acd32u},
    {"transparent",0x00000000u},
};

const auto& ColorMap() {
    static const auto lookup=[] {
        std::map<std::string,uint32_t> entries;
        for (auto& item:colors) entries[gpg::STR_ToLower(item.name)]=item.value;
        return entries;
    }();
    return lookup;
}

int EnumColorNames(lua_State* state) {                                       // 0x4e7460
    lua_newtable(state);
    int index=1;
    for (auto& item:colors) {
        lua_pushstring(state,item.name);
        lua_rawseti(state,-2,index++);
    }
    return 1;
}
} // namespace

bool SCR_ParseColor(const char* text,uint32_t& color) {
    const auto& lookup=ColorMap();
    auto it=lookup.find(gpg::STR_ToLower(text));
    if (it!=lookup.end()) {
        color=it->second;
        return true;
    }
    auto n=std::strlen(text);
    if (n!=6 && n!=8) return false;
    // The raw parser retains the partial accumulation on an invalid digit.
    for (size_t i=0;i<n;++i) {
        char c=text[i];
        unsigned digit;
        if (c>='0' && c<='9') digit=c-'0';
        else if (c>='a' && c<='f') digit=c-'a'+10;
        else if (c>='A' && c<='F') digit=c-'A'+10;
        else return false;
        color=(color<<4)|digit;
    }
    if (n==6) color|=0xff000000u;
    return true;
}

uint32_t SCR_Color(const std::string& text) {
    uint32_t value=0;
    SCR_ParseColor(text.c_str(),value);
    return value;
}

uint32_t SCR_Color(const LuaObject& object) {
    if (!object.Push()) return 0;
    auto* state=object.State();
    uint32_t value=0;
    bool ok=lua_type(state,-1)==LUA_TSTRING && SCR_ParseColor(lua_tostring(state,-1),value);
    lua_pop(state,1);
    return ok?value:0;
}

LuaObject SCR_ColorObject(lua_State* state,uint32_t value) {
    auto text=gpg::STR_Printf("%08x",value);
    lua_pushlstring(state,text.data(),text.size());
    LuaObject result(state,-1);
    lua_pop(state,1);
    return result;
}

const LuaBinding ScriptColorBindings[1]={
    {"EnumColorNames","table EnumColorNames() - returns a table containing strings of all the color names",
     EnumColorNames}
};

void RegisterScriptColorBindings(lua_State* state) {
    RegisterLuaBindings(state,ScriptColorBindings,1,nullptr);
}

} // namespace Moho
