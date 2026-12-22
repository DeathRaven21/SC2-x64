#include "MauiBitmapLua.h"
#include "MauiBitmap.h"
#include "MauiControlLua.h"
#include "AniLuaInternal.h"
#include "BatchCache.h"
#include "LuaBinder.h"
#include "ScriptColor.h"
#include "SimVectorCount.h"

namespace Moho {
namespace {
CMauiBitmap& Bitmap(lua_State* L) { return *ani_lua::Require<CMauiBitmap>(L); }
BatchTextureCache& Cache(lua_State* L) {
    return *static_cast<BatchTextureCache*>(LuaBindingContext(L));
}
int Self(lua_State* L) { lua_settop(L,1);return 1; }
unsigned Border(lua_State* L) {
    const float value=LuaArgument(L,3).ToNumber();
    return value>=-0x1p63f && value<0x1p63f?unsigned(std::int64_t(value)):0;
}
int GetTextureDimensions(lua_State* L) {                                       // 0x97cfd0
    // The original checks for a second argument and reads the third slot.
    const unsigned border=lua_gettop(L)<2?1:Border(L);
    auto* name=LuaArgument(L,1).ToString();
    auto texture=name?Cache(L).File(name,border):nullptr;
    if (!texture) { lua_pushnil(L);return 1; }
    lua_pushnumber(L,float(int(texture->width)));
    lua_pushnumber(L,float(int(texture->height)));
    return 2;
}
int InternalCreateBitmap(lua_State* L) {
    auto* parent=RequireScriptObject<CMauiControl>(L,2);
    auto& bitmap=MauiControlLua::Get(L).Create<CMauiBitmap>(LuaObject(L,1),parent,"Bitmap");
    bitmap.OnInit();
    return Self(L);
}
void AddFile(CMauiBitmap& bitmap,BatchTextureCache& cache,const char* name,unsigned border) {
    auto texture=cache.File(name,border);
    if (texture) bitmap.AddTexture(texture);
    else bitmap.AddTexture(cache.Solid(0xffaaaa00u));
}
int SetNewTexture(lua_State* L) {
    auto& c=Bitmap(L);
    auto& cache=Cache(L);
    c.ClearTextures();
    const unsigned border=lua_gettop(L)<3?1:Border(L);
    if (lua_isstring(L,2)) {
        auto* name=lua_tostring(L,2);
        AddFile(c,cache,name,border);
        c.SetName(std::string("Bitmap file = ")+name);
    } else if (lua_istable(L,2)) {
        const auto count=LuaLength(L,2);
        for (unsigned i=1;i<=count;++i) {
            lua_rawgeti(L,2,int(i));
            if (auto* name=lua_tostring(L,-1)) {
                AddFile(c,cache,name,border);
                c.SetName(c.GetName()+"Frame "+std::to_string(i)+" = "+name+"\n");
            }
            lua_pop(L,1);
        }
    }
    c.SetForwardPattern();
    return Self(L);
}
int InternalSetSolidColor(lua_State* L) {
    auto& c=Bitmap(L);
    c.ClearTextures();
    std::uint32_t color=0;
    if (lua_type(L,2)!=LUA_TSTRING || !SCR_ParseColor(lua_tostring(L,2),color)) color=0;
    c.AddTexture(Cache(L).Solid(color));
    c.SetForwardPattern();
    auto* text=LuaArgument(L,2).ToString();
    c.SetName(std::string("Bitmap is solid color ")+(text?text:""));
    return Self(L);
}
int SetUV(lua_State* L) {
    Bitmap(L).SetUV({LuaArgument(L,2).ToNumber(),LuaArgument(L,3).ToNumber(),
                     LuaArgument(L,4).ToNumber(),LuaArgument(L,5).ToNumber()});
    return Self(L);
}
int UseAlphaHitTest(lua_State* L) {
    Bitmap(L).mAlphaHitTest=LuaArgument(L,2).ToBoolean();
    return Self(L);
}
int SetTiled(lua_State* L) {
    Bitmap(L).mTiled=LuaArgument(L,2).ToBoolean();
    return Self(L);
}
int Loop(lua_State* L) { Bitmap(L).mLoop=LuaArgument(L,2).ToBoolean();return Self(L); }
int Play(lua_State* L) { Bitmap(L).Play();return Self(L); }
int Stop(lua_State* L) { Bitmap(L).Stop();return Self(L); }
int SetFrame(lua_State* L) { Bitmap(L).SetFrame(LuaArgument(L,2).ToInteger());return Self(L); }
int GetFrame(lua_State* L) { lua_pushinteger(L,Bitmap(L).mFrame);return 1; }
int GetNumFrames(lua_State* L) { lua_pushnumber(L,float(Bitmap(L).mPattern.size()));return 1; }
int SetFrameRate(lua_State* L) {
    Bitmap(L).mFrameTime=1.f/LuaArgument(L,2).ToNumber();
    return Self(L);
}
int SetForwardPattern(lua_State* L) { Bitmap(L).SetForwardPattern();return Self(L); }
int SetBackwardPattern(lua_State* L) { Bitmap(L).SetBackwardPattern();return Self(L); }
int SetPingPongPattern(lua_State* L) { Bitmap(L).SetPingPongPattern();return Self(L); }
int SetLoopPingPongPattern(lua_State* L) { Bitmap(L).SetLoopPingPongPattern();return Self(L); }
int SetFramePattern(lua_State* L) {
    auto& c=Bitmap(L);
    if (lua_istable(L,2)) {
        const auto count=LuaLength(L,2);
        std::vector<int> values;
        values.reserve(SimVectorCount<4>(count));
        for (unsigned i=1;i<=count;++i) {
            lua_rawgeti(L,2,int(i));
            values.push_back(LuaArgument(L,-1).ToInteger());
            lua_pop(L,1);
        }
        c.SetFramePattern(values);
    }
    return Self(L);
}
int ShareTextures(lua_State* L) {
    Bitmap(L).ShareTextures(*RequireScriptObject<CMauiBitmap>(L,2));
    return Self(L);
}
int OverrideTechnique(lua_State* L) {
    auto& c=Bitmap(L);
    const auto* name=LuaArgument(L,2).ToString();
    c.OverrideTechnique(name?name:"");
    return Self(L);
}

using ani_lua::Invoke;
const LuaBinding methods[]{
    {"GetTextureDimensions","width, height GetTextureDimensions(filename, border = 1)",Invoke<GetTextureDimensions>},
    {"InternalCreateBitmap","InternalCreateBitmap(luaobj,parent) -- for internal use by CreateBitmap()",Invoke<InternalCreateBitmap>},
    {"SetNewTexture","Bitmap:SetNewTexture(filename(s), border=1)",Invoke<SetNewTexture>},
    {"InternalSetSolidColor","Bitmap:InternalSetSolidColor(color)",Invoke<InternalSetSolidColor>},
    {"SetUV","Bitmap:SetUV(float u0, float v0, float u1, float v1)",Invoke<SetUV>},
    {"UseAlphaHitTest","UseAlphaHitTest(bool)",Invoke<UseAlphaHitTest>},
    {"SetTiled","SetTiled(bool)",Invoke<SetTiled>},
    {"Loop","Loop(bool)",Invoke<Loop>},
    {"Play","Play()",Invoke<Play>},
    {"Stop","Stop()",Invoke<Stop>},
    {"SetFrame","SetFrame(int)",Invoke<SetFrame>},
    {"GetFrame","int GetFrame()",Invoke<GetFrame>},
    {"GetNumFrames","GetNumFrames()",Invoke<GetNumFrames>},
    {"SetFrameRate","SetFrameRate(float)",Invoke<SetFrameRate>},
    {"SetForwardPattern","SetForwardPattern()",Invoke<SetForwardPattern>},
    {"SetBackwardPattern","SetBackwardPattern()",Invoke<SetBackwardPattern>},
    {"SetPingPongPattern","SetPingPongPattern()",Invoke<SetPingPongPattern>},
    {"SetLoopPingPongPattern","SetLoopPingPongPattern()",Invoke<SetLoopPingPongPattern>},
    {"SetFramePattern","SetFramePattern(pattern)",Invoke<SetFramePattern>},
    {"ShareTextures","ShareTextures(bitmap) - allows two bitmaps to use the same textures",Invoke<ShareTextures>},
    {"OverrideTechnique","OverrideTechnique( newTechniqueName ) - allows the bitmap to be drawn using a different technique",Invoke<OverrideTechnique>},
};
} // namespace

LuaMetatableFactory& MAUI_BitmapFactory() {
    static LuaMetatableFactory factory;                                        // 0x1577e0c
    return factory;
}
void MAUI_RegisterBitmapMethods(lua_State* L,BatchTextureCache* cache) {
    if (!cache) cache=&BatchTextureCache::Get();
    CMauiBitmap::RegisterReflection();
    auto& factory=MAUI_BitmapFactory();
    LuaInitGroups groups;
    CScrLuaClassBinder table(groups.user,"moho.bitmap_methods",factory,"CMauiBitmap");
    CScrLuaBaseClassSpec parent(groups.user,factory,MauiControlLua::Factory(),
                                "CMauiBitmap","derived from CMauiControl");
    std::vector<std::unique_ptr<CScrLuaBinder>> forms;
    for (auto& fn:methods) {
        const bool global=&fn<methods+2;
        forms.emplace_back(std::make_unique<CScrLuaBinder>(groups.user,fn,
            global?"<global>":"CMauiBitmap",global?nullptr:&factory,cache));
    }
    const int top=lua_gettop(L);
    groups.user.Apply(L);
    lua_settop(L,top);
}
} // namespace Moho
