#include "LanguageSettings.h"
#include <utility>
extern "C" {
#include <lua.h>
#include <lauxlib.h>
}

namespace Moho {
LanguageSettings& LanguageSettings::Get() {
    static LanguageSettings settings;
    return settings;
}
void LanguageSettings::SetLanguageId(std::string language) { mLanguage=std::move(language); }

namespace {
int Subtitle(lua_State* L) {                                                   // 0xb28bf0
    LanguageSettings::Get().SetSubtitleChannel(LuaArgument(L,1).ToInteger());
    return 0;
}
int AudioTrack(lua_State* L) {                                                 // 0xb28cb0
    LanguageSettings::Get().SetAudioTrack(LuaArgument(L,1).ToInteger());
    return 0;
}
int Whitespace(lua_State* L) {                                                 // 0xb28d90
    LanguageSettings::Get().SetWhitespaceWrap(LuaArgument(L,1).ToBoolean());
    return 0;
}
int Language(lua_State* L) {                                                   // 0xb28e30
    const char* value=LuaArgument(L,1).ToString();
    if (!value) return luaL_argerror(L,1,"expected a language ID");
    LanguageSettings::Get().SetLanguageId(value);
    return 0;
}
int IsXbox(lua_State* L) {                                                     // 0x892e70 / 0xa4df40
    lua_pushboolean(L,0);
    return 1;
}
// These two simulation calls return zero Lua values. The user VM has
// separate implementations that consult the audio system.
int AudioSetLanguage(lua_State*) { return 0; }                                 // 0x8979f0
int HasLocalizedVO(lua_State*) { return 0; }                                   // 0x897a70
} // namespace

const LuaBinding UILanguageBindings[4]={
    {"UISetMovieSubtitleChannel","Sets the movie subtitle channel.",Subtitle},
    {"UISetMovieAudioTrack","Sets the current movie audio track.",AudioTrack},
    {"UISetEnableWhitespaceWordWrap",
     "Sets whether or not we want the whitespace to activate the word wrapping functionality.",Whitespace},
    {"UISetLanguageId","Sets the current language ID (US, JP, FR, etc.)",Language}
};
const LuaBinding SimLanguageBindings[3]={
    {"IsXbox","IsXbox() -- Are we running this code on the Xbox 360?",IsXbox},
    {"AudioSetLanguage","AudioSetLanguage(name)",AudioSetLanguage},
    {"HasLocalizedVO","HasLocalizedVO(language)",HasLocalizedVO}
};
void RegisterUILanguage(lua_State* L) { RegisterLuaBindings(L,UILanguageBindings,4,nullptr); }
void RegisterSimLanguage(lua_State* L) { RegisterLuaBindings(L,SimLanguageBindings,3,nullptr); }
void RegisterUserPlatform(lua_State* L) { RegisterLuaBindings(L,SimLanguageBindings,1,nullptr); }
} // namespace Moho
