#include "MauiMovie.h"
#include "MauiControlLua.h"
#include "AniLuaInternal.h"
#include "LuaBinder.h"

namespace Moho {
namespace {
int InternalCreateMovie(lua_State* L) {                                        // 0x9a9f10
    auto* parent=RequireScriptObject<CMauiControl>(L,2);
    auto* host=static_cast<MauiMovieHost*>(LuaBindingContext(L));
    auto& c=MauiControlLua::Get(L).Create<CMauiMovie>(LuaObject(L,1),parent,host);
    c.OnInit();
    c.Table().PushArgument(L);
    return 1;
}
CMauiMovie& Movie(lua_State* L) { return *ani_lua::Require<CMauiMovie>(L); }
int Self(lua_State* L) { lua_settop(L,1);return 1; }
int InternalSet(lua_State* L) {
    auto& movie=Movie(L);
    lua_pushboolean(L,movie.Set(LuaArgument(L,2).ToString()));
    return 1;
}
int Loop(lua_State* L) { Movie(L).Loop(LuaArgument(L,2).ToBoolean());return Self(L); }
int Play(lua_State* L) { Movie(L).Play();return Self(L); }
int Stop(lua_State* L) { Movie(L).Stop();return Self(L); }
int IsLoaded(lua_State* L) { lua_pushboolean(L,Movie(L).IsLoaded());return 1; }
int GetNumFrames(lua_State* L) { lua_pushnumber(L,float(Movie(L).GetNumFrames()));return 1; }
int GetFrameRate(lua_State* L) { lua_pushnumber(L,Movie(L).GetFrameRate());return 1; }
using ani_lua::Invoke;
const LuaBinding methods[]{
    {"InternalCreateMovie","InternalCreateMovie(luaobj,parent) -- for internal use by CreateMovie()",Invoke<InternalCreateMovie>},
    {"InternalSet","bool Movie:InternalSet(filename)",Invoke<InternalSet>},
    {"Loop","Loop(bool)",Invoke<Loop>},
    {"Play","Play()",Invoke<Play>},
    {"Stop","Stop()",Invoke<Stop>},
    {"IsLoaded","IsLoaded()",Invoke<IsLoaded>},
    {"GetNumFrames","int GetNumFrames() - returns the number of frames in the movie",Invoke<GetNumFrames>},
    {"GetFrameRate","number GetFrameRate() - returns the frame rate of the movie in FPS",Invoke<GetFrameRate>}
};
} // namespace

void MAUI_RegisterMovieMethods(lua_State* L,MauiMovieHost* host) {
    CMauiMovie::RegisterReflection();
    static LuaMetatableFactory factory;
    LuaInitGroups groups;
    CScrLuaClassBinder table(groups.user,"moho.movie_methods",factory,"CMauiMovie");
    CScrLuaBaseClassSpec parent(groups.user,factory,MauiControlLua::Factory(),
                                "CMauiMovie","derived from CMauiControl");
    std::vector<std::unique_ptr<CScrLuaBinder>> forms;
    for (auto& fn:methods) {
        const bool global=&fn==methods;
        forms.emplace_back(std::make_unique<CScrLuaBinder>(groups.user,fn,
            global?"<global>":"CMauiMovie",global?nullptr:&factory,host));
    }
    const int top=lua_gettop(L);
    groups.user.Apply(L);
    lua_settop(L,top);
}
} // namespace Moho
