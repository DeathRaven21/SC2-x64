#include "UIClock.h"
#include "GameTime.h"
#include "gpg/Str.h"
#include <climits>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
int Whole(double value) {
    return value>=-0x1p31 && value<0x1p31 ? int(value):INT_MIN;
}
UIClock& Clock(lua_State* L) { return *static_cast<UIClock*>(LuaBindingContext(L)); }
int GameTime(lua_State* L) {
    lua_pushstring(L,Clock(L).GetGameTime().c_str());
    return 1;
}
int GameTimeSeconds(lua_State* L) {
    lua_pushnumber(L,Clock(L).GetGameTimeSeconds());
    return 1;
}
int SystemTime(lua_State* L) {
    lua_pushstring(L,Clock(L).GetSystemTime().c_str());
    return 1;
}
int SystemTimeSeconds(lua_State* L) {
    lua_pushnumber(L,Clock(L).GetSystemTimeSeconds());
    return 1;
}
int Format(lua_State* L) {
    lua_pushstring(L,UIClock::FormatTime(LuaArgument(L,1).ToInteger()).c_str());
    return 1;
}
} // namespace

std::int64_t UIMilliseconds(int hours,int minutes,int seconds,int millis) {
    return ((std::int64_t(hours)*60+minutes)*60+seconds)*1000+millis;
}

std::string UIClock::FormatTime(int wholeSeconds) {
    // The wxTimeSpan %H:%M:%S formatter uses total hours, followed by
    // the signed minute and second remainders.
    auto total=UIMilliseconds(0,0,wholeSeconds,0)/1000;
    return gpg::STR_Printf("%02d:%02d:%02d",int(total/3600),int(total/60%60),int(total%60));
}

std::string UIClock::GetGameTime() const {
    // FILD and FADD retain more precision here than the parallel SSE path.
    double value=double(tick?*tick:0)+(fraction?*fraction:0.f);
    return FormatTime(Whole(value*.1f));
}
float UIClock::GetGameTimeSeconds() const {
    return (float(tick?*tick:0)+(fraction?*fraction:0.f))*.1f;
}
std::string UIClock::GetSystemTime() const {
    return FormatTime(Whole(seconds?seconds():GameSeconds()));
}
float UIClock::GetSystemTimeSeconds() const {
    return float(seconds?seconds():GameSeconds());
}

const LuaBinding UIClock::bindings[5]={
    {"GetGameTime","string GetGameTime() - returns a formatted string displaying the time the game has been played",GameTime},
    {"GetGameTimeSeconds","float GetGameTimeSeconds() - returns game time in seconds",GameTimeSeconds},
    {"GetSystemTime","string GetSystemTime() - returns a formatted string displaying the System time",SystemTime},
    {"GetSystemTimeSeconds","float GetSystemTimeSeconds() - returns System time in seconds",SystemTimeSeconds},
    {"FormatTime","string FormatTime(seconds) - format a string displaying the time specified in seconds",Format}
};

UIClockBindings::UIClockBindings(LuaInitGroups& groups,UIClock& clock)
    : mGame(groups.user,UIClock::bindings[0],"<global>",nullptr,&clock),
      mGameSeconds(groups.user,UIClock::bindings[1],"<global>",nullptr,&clock),
      mSystem(groups.user,UIClock::bindings[2],"<global>",nullptr,&clock),
      mSystemSeconds(groups.user,UIClock::bindings[3],"<global>",nullptr,&clock),
      mFormat(groups.user,UIClock::bindings[4],"<global>",nullptr,&clock) {}

void UIClock::Register(lua_State* L) { RegisterLuaBindings(L,bindings,5,this); }

} // namespace Moho
