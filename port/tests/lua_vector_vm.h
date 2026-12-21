#pragma once
#include "../src/moho/LuaVectors.h"
#include "../src/moho/ScriptState.h"
#include "luavectors_fixture.h"
extern "C" {
#include <lua.h>
}

namespace luavectors {
using namespace Moho;
template<class T> T Load(const void* src) {
    T v;
    std::memcpy(&v,src,sizeof v);
    return v;
}
template<class T> void Words(T v) {
    unsigned words[sizeof(T)/4];
    std::memcpy(words,&v,sizeof v);
    for (auto n:words) floats::Print(n);
}
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    explicit Native(const LuaBinding* entries=nullptr,unsigned extra=0) {
        static const CLuaVectorMetatableFactory first;
        static bool show=true;
        Check(first.Index()==1 && LuaVectorFactory().Index()==2);
        if (show) {
            LuaArgument arg(L,1);
            Check(!arg.ToNumber());
            lua_pushnumber(L,-2.75f);
            Check(arg.IsNumber() && arg.ToNumber()==-2.75f);
            lua_pop(L,1);
            lua_pushstring(L,"50.5");
            Check(!arg.IsNumber() && arg.ToNumber()==50.5f);
            lua_pop(L,1);
            for (const auto& b:LuaVectorBindings) Metadata(b.name,"<global>",b.help);
            for (unsigned i=0;i<extra;++i) Metadata(entries[i].name,"<global>",entries[i].help);
            show=false;
        }
        RegisterLuaVectors(L);
        Check(!lua_gettop(L));
    }
    void Run(const char* source) {
        if (!vm.Run(source,"@fixture") && !lua_gettop(L)) return;
        std::fprintf(stderr,"Lua error %s\n",lua_tostring(L,-1));
        std::abort();
    }
    void Set(const char* name,Shape kind,const void* src) {
        LuaObject object;
        switch (kind) {
            case XY: object=SCR_VectorObject(L,Load<draw::Point2>(src)); break;
            case XYZ: object=SCR_VectorObject(L,Load<gpg::Vector3>(src)); break;
            case WXYZ: object=SCR_VectorObject(L,Load<draw::Rotation>(src)); break;
            case Point: object=SCR_PointVectorObject(L,PointVector::Load(Load<PointVector>(src))); break;
            case Rect: object=SCR_RectObject(L,Load<gpg::Rect2f>(src)); break;
            case RectInt: object=SCR_RectObject(L,Load<gpg::Rect2i>(src)); break;
        }
        Check(object.Push());
        lua_setglobal(L,name);
        Check(!lua_gettop(L));
    }
    void Print(const char* name,Shape kind) {
        lua_getglobal(L,name);
        LuaObject obj(L,-1);
        lua_pop(L,1);
        switch (kind) {
            case XY: Words(SCR_ReadVector2(obj)); break;
            case XYZ: Words(SCR_ReadVector3(obj)); break;
            case WXYZ: Words(SCR_ReadRotation(obj)); break;
            case Point: Words(SCR_ReadPointVector(obj)); break;
            case Rect: Words(SCR_ReadRect(obj)); break;
            case RectInt: Words(SCR_ReadRectInt(obj)); break;
        }
        Check(!lua_gettop(L));
    }
};
} // namespace luavectors
