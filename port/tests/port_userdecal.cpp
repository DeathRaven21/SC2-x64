#include "userdecal_fixture.h"
#include "../src/moho/LuaFactory.h"
#include "../src/moho/ScriptedDecal.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/LuaVectors.h"
extern "C" {
#include <lua.h>
}

namespace userdecal {
using namespace Moho;
struct Native {
    ScriptState ui;
    lua_State* L=ui.Get();
    ScriptedDecalLua decals{L,[](draw::Point2 p) {
        auto q=Project(p.x,p.y);
        return gpg::Vector3{q.x,q.y,q.z};
    }};
    ScriptedDecal* current=nullptr;
    Native() {
        RegisterLuaVectors(L);
        lua_settop(L,0);
        auto meta=LuaRefMetatable(L);
        lua_getglobal(L,"moho");
        lua_getfield(L,-1,"userDecal_methods");
        Check(meta.Push() && !lua_rawequal(L,-1,-2));
        lua_getfield(L,-1,"__gc");
        lua_getfield(L,-3,"__gc");
        Check(lua_isfunction(L,-1) && lua_rawequal(L,-1,-2));
        lua_pop(L,5);
        Check(!ui.Run("local m=moho.userDecal_methods; assert(m.__index==m and type(m.__gc)=='function')","@metatable"));
        Check(!lua_gettop(L));
    }
    void Run(const char* code) {
        if (ui.Run(code,"@userdecal")) {
            std::fprintf(stderr,"%s => %s\n",code,lua_tostring(L,-1));
            std::abort();
        }
        Check(!lua_gettop(L));
    }
    void CheckType() {
        lua_getglobal(L,"t");
        current=dynamic_cast<ScriptedDecal*>(CScriptObject::Find(L,-1));
        lua_pop(L,1);
        Check(current && current->GetClass()==gpg::RTYPE_Of<ScriptedDecal>());
        auto ref=current->GetDerivedObjectRef();
        Check(ref.mType==current->GetClass() && ref.mType->mSize==sizeof(*current));
        Check(!std::strcmp(ref.mType->GetName(),"ScriptedDecal"));
        Check(ref.mType->mBases.size()==1 && ref.mType->IsDerivedFrom(gpg::RTYPE_Of<CScriptObject>(),nullptr));
    }
    void State() {
        auto a=current->mScale,b=current->mPosition;
        Trace({a.x,a.y,a.z},{b.x,b.y,b.z});
    }
    void Direct() {
        current->SetPosition({3.75f,7,9});
        State();
        current->SetScale({3.75f,7,9});
        State();
        current->SetPositionByScreen({3.75f,7});
        current->SetTexture("unused");
        State();
    }
    void Done() {
        lua_getglobal(L,"t");
        Check(!CScriptObject::Find(L,-1));
        lua_pop(L,1);
        current=nullptr;
    }
};
} // namespace userdecal

int main(int argc,char** argv) {
    userdecal::Run<userdecal::Native>(argc>1?std::atoi(argv[1]):1024);
}
