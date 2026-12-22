#include "MauiKeyCode.h"
#include "LuaDiagnostic.h"
#include "MauiControl.h"
#include "SerializedEnum.h"
#include <iterator>
#include <limits>
extern "C" {
#include <lua.h>
#include <lauxlib.h>
}

namespace Moho {
void MAUI_RegisterKeyCode() {
    static constexpr gpg::REnumValue codes[]={                                // 0x9a5a80
        {MKEY_BACK,"MKEY_BACK"}, {MKEY_TAB,"MKEY_TAB"},
        {MKEY_RETURN,"MKEY_RETURN"}, {MKEY_ESCAPE,"MKEY_ESCAPE"},
        {MKEY_SPACE,"MKEY_SPACE"}, {MKEY_DELETE,"MKEY_DELETE"},
        {MKEY_START,"MKEY_START"}, {MKEY_LBUTTON,"MKEY_LBUTTON"},
        {MKEY_RBUTTON,"MKEY_RBUTTON"}, {MKEY_CANCEL,"MKEY_CANCEL"},
        {MKEY_MBUTTON,"MKEY_MBUTTON"}, {MKEY_CLEAR,"MKEY_CLEAR"},
        {MKEY_SHIFT,"MKEY_SHIFT"}, {MKEY_ALT,"MKEY_ALT"},
        {MKEY_CONTROL,"MKEY_CONTROL"}, {MKEY_MENU,"MKEY_MENU"},
        {MKEY_PAUSE,"MKEY_PAUSE"}, {MKEY_CAPITAL,"MKEY_CAPITAL"},
        {MKEY_PRIOR,"MKEY_PRIOR"}, {MKEY_NEXT,"MKEY_NEXT"},
        {MKEY_END,"MKEY_END"}, {MKEY_HOME,"MKEY_HOME"},
        {MKEY_LEFT,"MKEY_LEFT"}, {MKEY_UP,"MKEY_UP"},
        {MKEY_RIGHT,"MKEY_RIGHT"}, {MKEY_DOWN,"MKEY_DOWN"},
        {MKEY_SELECT,"MKEY_SELECT"}, {MKEY_PRINT,"MKEY_PRINT"},
        {MKEY_EXECUTE,"MKEY_EXECUTE"}, {MKEY_SNAPSHOT,"MKEY_SNAPSHOT"},
        {MKEY_INSERT,"MKEY_INSERT"}, {MKEY_HELP,"MKEY_HELP"},
        {MKEY_NUMPAD0,"MKEY_NUMPAD0"}, {MKEY_NUMPAD1,"MKEY_NUMPAD1"},
        {MKEY_NUMPAD2,"MKEY_NUMPAD2"}, {MKEY_NUMPAD3,"MKEY_NUMPAD3"},
        {MKEY_NUMPAD4,"MKEY_NUMPAD4"}, {MKEY_NUMPAD5,"MKEY_NUMPAD5"},
        {MKEY_NUMPAD6,"MKEY_NUMPAD6"}, {MKEY_NUMPAD7,"MKEY_NUMPAD7"},
        {MKEY_NUMPAD8,"MKEY_NUMPAD8"}, {MKEY_NUMPAD9,"MKEY_NUMPAD9"},
        {MKEY_MULTIPLY,"MKEY_MULTIPLY"}, {MKEY_ADD,"MKEY_ADD"},
        {MKEY_SEPARATOR,"MKEY_SEPARATOR"}, {MKEY_SUBTRACT,"MKEY_SUBTRACT"},
        {MKEY_DECIMAL,"MKEY_DECIMAL"}, {MKEY_DIVIDE,"MKEY_DIVIDE"},
        {MKEY_F1,"MKEY_F1"}, {MKEY_F2,"MKEY_F2"},
        {MKEY_F3,"MKEY_F3"}, {MKEY_F4,"MKEY_F4"},
        {MKEY_F5,"MKEY_F5"}, {MKEY_F6,"MKEY_F6"},
        {MKEY_F7,"MKEY_F7"}, {MKEY_F8,"MKEY_F8"},
        {MKEY_F9,"MKEY_F9"}, {MKEY_F10,"MKEY_F10"},
        {MKEY_F11,"MKEY_F11"}, {MKEY_F12,"MKEY_F12"},
        {MKEY_F13,"MKEY_F13"}, {MKEY_F14,"MKEY_F14"},
        {MKEY_F15,"MKEY_F15"}, {MKEY_F16,"MKEY_F16"},
        {MKEY_F17,"MKEY_F17"}, {MKEY_F18,"MKEY_F18"},
        {MKEY_F19,"MKEY_F19"}, {MKEY_F20,"MKEY_F20"},
        {MKEY_F21,"MKEY_F21"}, {MKEY_F22,"MKEY_F22"},
        {MKEY_F23,"MKEY_F23"}, {MKEY_F24,"MKEY_F24"},
        {MKEY_NUMLOCK,"MKEY_NUMLOCK"}, {MKEY_SCROLL,"MKEY_SCROLL"},
        {MKEY_PAGEUP,"MKEY_PAGEUP"}, {MKEY_PAGEDOWN,"MKEY_PAGEDOWN"},
        {MKEY_NUMPAD_SPACE,"MKEY_NUMPAD_SPACE"}, {MKEY_NUMPAD_TAB,"MKEY_NUMPAD_TAB"},
        {MKEY_NUMPAD_ENTER,"MKEY_NUMPAD_ENTER"}, {MKEY_NUMPAD_F1,"MKEY_NUMPAD_F1"},
        {MKEY_NUMPAD_F2,"MKEY_NUMPAD_F2"}, {MKEY_NUMPAD_F3,"MKEY_NUMPAD_F3"},
        {MKEY_NUMPAD_F4,"MKEY_NUMPAD_F4"}, {MKEY_NUMPAD_HOME,"MKEY_NUMPAD_HOME"},
        {MKEY_NUMPAD_LEFT,"MKEY_NUMPAD_LEFT"}, {MKEY_NUMPAD_UP,"MKEY_NUMPAD_UP"},
        {MKEY_NUMPAD_RIGHT,"MKEY_NUMPAD_RIGHT"}, {MKEY_NUMPAD_DOWN,"MKEY_NUMPAD_DOWN"},
        {MKEY_NUMPAD_PRIOR,"MKEY_NUMPAD_PRIOR"}, {MKEY_NUMPAD_PAGEUP,"MKEY_NUMPAD_PAGEUP"},
        {MKEY_NUMPAD_NEXT,"MKEY_NUMPAD_NEXT"}, {MKEY_NUMPAD_PAGEDOWN,"MKEY_NUMPAD_PAGEDOWN"},
        {MKEY_NUMPAD_END,"MKEY_NUMPAD_END"}, {MKEY_NUMPAD_BEGIN,"MKEY_NUMPAD_BEGIN"},
        {MKEY_NUMPAD_INSERT,"MKEY_NUMPAD_INSERT"}, {MKEY_NUMPAD_DELETE,"MKEY_NUMPAD_DELETE"},
        {MKEY_NUMPAD_EQUAL,"MKEY_NUMPAD_EQUAL"}, {MKEY_NUMPAD_MULTIPLY,"MKEY_NUMPAD_MULTIPLY"},
        {MKEY_NUMPAD_ADD,"MKEY_NUMPAD_ADD"}, {MKEY_NUMPAD_SEPARATOR,"MKEY_NUMPAD_SEPARATOR"},
        {MKEY_NUMPAD_SUBTRACT,"MKEY_NUMPAD_SUBTRACT"}, {MKEY_NUMPAD_DECIMAL,"MKEY_NUMPAD_DECIMAL"},
        {MKEY_NUMPAD_DIVIDE,"MKEY_NUMPAD_DIVIDE"}
    };
    static detail::SerializedEnumInfo info(typeid(EMauiKeyCode),"EMauiKeyCode",
        ".?AW4EMauiKeyCode@Moho@@","MKEY_",codes,std::size(codes));
}

// The two directions have different fallback rules. The MSW conversion
// reports only special keys here. Printable text comes from character events.
int KeycodeMSWToMaui(int key) {
    if (key>=0x11 && key<=0x14) return MKEY_CONTROL+(key-0x11);
    if (key>=0x21 && key<=0x2b) return MKEY_PRIOR+(key-0x21);
    if (key>=0x60 && key<=0x69) return MKEY_NUMPAD0+(key-0x60);
    if (key>=0x70 && key<=0x87) return MKEY_F1+(key-0x70);
    switch (key) {
    case 3:return MKEY_CANCEL;
    case 8:case 9:case 13:case 27:case 32:return key;
    case 0x0c:return MKEY_CLEAR;
    case 0x10:return MKEY_SHIFT;
    case 0x2d:return MKEY_INSERT;
    case 0x2e:return MKEY_DELETE;
    case 0x2f:return MKEY_HELP;
    case 0x6a:return MKEY_NUMPAD_MULTIPLY;
    case 0x6b:return MKEY_NUMPAD_ADD;
    case 0x6d:return MKEY_NUMPAD_SUBTRACT;
    case 0x6e:return MKEY_NUMPAD_DECIMAL;
    case 0x6f:return MKEY_NUMPAD_DIVIDE;
    case 0x90:return MKEY_NUMLOCK;
    case 0x91:return MKEY_SCROLL;
    case 0xba:return ';';
    case 0xbb:return '+';
    case 0xbc:return ',';
    case 0xbd:return '-';
    case 0xbe:return '.';
    case 0xbf:return '/';
    case 0xc0:return '~';
    case 0xdb:return '[';
    case 0xdc:return '\\';
    case 0xdd:return ']';
    case 0xde:return '\'';
    default:return 0;
    }
}

int KeycodeMauiToMSW(int key,bool& translated) {
    translated=true;
    if (key>=MKEY_CONTROL && key<=MKEY_CAPITAL) return 0x11+(key-MKEY_CONTROL);
    if (key>=MKEY_PRIOR && key<=MKEY_EXECUTE) return 0x21+(key-MKEY_PRIOR);
    if (key>=MKEY_NUMPAD0 && key<=MKEY_NUMPAD9) return 0x60+(key-MKEY_NUMPAD0);
    if (key>=MKEY_F1 && key<=MKEY_F24) return 0x70+(key-MKEY_F1);
    switch (key) {
    case MKEY_CANCEL:return 3;
    case MKEY_CLEAR:return 0x0c;
    case MKEY_SHIFT:return 0x10;
    case MKEY_INSERT:return 0x2d;
    case MKEY_DELETE:return 0x2e;
    case MKEY_HELP:return 0x2f;
    case MKEY_NUMPAD_MULTIPLY:return 0x6a;
    case MKEY_NUMPAD_ADD:return 0x6b;
    case MKEY_NUMPAD_SUBTRACT:return 0x6d;
    case MKEY_NUMPAD_DECIMAL:return 0x6e;
    case MKEY_NUMPAD_DIVIDE:return 0x6f;
    case MKEY_NUMLOCK:return 0x90;
    case MKEY_SCROLL:return 0x91;
    default:translated=false;return key;
    }
}

bool MauiKeyInput::IsForeground() const {
    for (auto& pair:windows)
        if (foreground==pair.view || foreground==pair.frame) return true;
    return false;
}

bool MauiKeyInput::IsKeyDown(int key) const {
    if (!IsForeground()) return false;
    if ((MAUI_KeyboardFocus() || MAUI_SceneKeyboardFocus() || textEntry) && MAUI_BlocksKeyDown()) return false;
    bool translated;
    return keyState && keyState(KeycodeMauiToMSW(key,translated))<0;
}

namespace {
int Down(lua_State* L) {                                                       // 0x9a81c0
    auto* host=static_cast<MauiKeyInput*>(lua_touserdata(L,lua_upvalueindex(1)));
    EMauiKeyCode code{};
    LuaSetEnum(L,gpg::REF_Make(&code),luaL_checkstring(L,1));
    lua_pushboolean(L,host->IsKeyDown(code));
    return 1;
}
int Argument(lua_State* L) {
    float value=float(lua_tonumber(L,1));
    // CVTTSS2SI returns the indefinite integer for overflow or a NaN.
    return value>=-0x1p31f && value<0x1p31f?int(value):std::numeric_limits<int>::min();
}
int FromWindows(lua_State* L) {                                                // 0x9a8380
    lua_pushnumber(L,KeycodeMSWToMaui(Argument(L)));
    return 1;
}
int ToWindows(lua_State* L) {                                                  // 0x9a82a0
    bool translated;
    lua_pushnumber(L,KeycodeMauiToMSW(Argument(L),translated));
    return 1;
}
} // namespace

void MauiKeyInput::Bind(lua_State* L) {
    MAUI_RegisterKeyCode();
    lua_pushlightuserdata(L,this);
    lua_pushcclosure(L,Down,1);
    lua_setglobal(L,"IsKeyDown");
    lua_register(L,"KeycodeMauiToMSW",ToWindows);
    lua_register(L,"KeycodeMSWToMaui",FromWindows);
}
} // namespace Moho
