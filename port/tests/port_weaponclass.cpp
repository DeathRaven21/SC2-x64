#include "../src/moho/Disk.h"
#include "../src/moho/EntityScript.h"
#include "../src/moho/LuaCallObserver.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitWeapon.h"
#include "../src/moho/WeaponBlueprint.h"
#include "../src/moho/WeaponLua.h"
#include "gpg/Log.h"
#include "weaponclass_fixture.h"
extern "C" {
#include <lua.h>
}

namespace weaponclass {
using namespace Moho;
struct Files final : CVirtualFileSystem {
    bool record=true;
    void Reset(const DiskMappings&,const char*) override { std::abort(); }
    void AddSearchPath(const char*,const std::string&,bool,const char*) override { std::abort(); }
    std::string Resolve(const char*,DiskFileInfo*) override { std::abort(); }
    std::string ToVirtual(const char*) override { std::abort(); }
    bool GetInfo(const char* name,DiskFileInfo* info) override { Check(!info);return !record || Info(name); }
    std::vector<std::string> List(const char*,const char*,bool) override { std::abort(); }
    std::vector<std::string> ListDirectories(const char*) override { std::abort(); }
};
struct Warnings : gpg::LogTarget {
    bool record=true;
    void OnMessage(int category,const std::string& text,const std::vector<std::string>&,int) override {
        Check(category==1);
        if (record) Warning(text.c_str());
    }
};
struct Spec : ISpec {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    Warnings warnings;
    Spec spec;
    RUnitBlueprint body{"actor",&spec};
    RWeaponBlueprint bp{"weapon",&spec};
    Unit u;
    Native() {
        auto fs=std::make_unique<Files>();
        auto* files=fs.get();
        DISK_SetFileSystem(std::move(fs));
        gpg::GetLogBuffer()->AddTarget(&warnings);
        CScriptObject::Register(L);
        lua_settop(L,0);
        Check(!vm.Run(setup,"@weaponclass"));
        lua_getglobal(L,"unit");
        Check(u.CScriptObject::Attach(LuaObject(L,-1)));
        lua_settop(L,0);
        u.mConstant.mBlueprint=&body;
        Check(UnitWeaponMethods().Get(L).Type()==LUA_TTABLE);
        lua_settop(L,0);
        // The original fixture does not terminate when no Weapons table
        // is reachable. Check the port's traversal guard separately.
        files->record=false;
        for (auto text:{"begin(1,4)","begin(1,4) setmetatable(unit,unit)"}) {
            Check(!vm.Run(text,"@malformed"));
            UnitWeapon w;
            bp.mScriptModule="/weapons/class.lua";bp.mScriptClass="Class";
            w.InitializeAim(u,bp,nullptr,0);
            Check(w.InitializeScript() && !lua_gettop(L));
        }
        files->record=true;
        {
            struct Observer final : LuaCallObserver {
                bool failed=false;
                void OnError(const char* method,const char* reason) noexcept override {
                    failed=!std::strcmp(method,"GetWeaponClass") && std::strstr(reason,"lookup failed");
                }
            } observer;
            Check(!vm.Run("begin(0,0) unit.GetWeaponClass=function() error('lookup failed') end","@failed"));
            bp.mScriptModule.clear();
            warnings.record=false;
            auto* head=u.Entity::mWeakHead;
            UnitWeapon w;
            w.InitializeAim(u,bp,nullptr,0);
            Check(w.InitializeScript() && observer.failed);
            CallEntityMethod(w,"Probe");
            Check(!vm.Run("assert(string.find(result,'probefallback'))","@fallback"));
            Check(!lua_gettop(L) && u.Entity::mWeakHead==head);
            warnings.record=true;
        }
    }
    void Run(const Sample& s) {
        Check(!vm.Run(s.Start(),"@case"));
        bp.mLabel=s.label;bp.mScriptModule=s.path;bp.mScriptClass=s.cls;
        UnitWeapon w;
        w.InitializeAim(u,bp,nullptr,int(s.slot));
        bool attached=w.InitializeScript();
        Check(attached==(w.Table().Type()==LUA_TTABLE));
        if (attached) CallEntityMethod(w,"Probe");
        Check(!lua_gettop(L) && !vm.Run("finish()","@finish"));
        lua_getglobal(L,"result");
        std::printf("%u[%s]",U(attached),lua_tostring(L,-1));lua_pop(L,1);
    }
};
} // namespace weaponclass
int main(int argc,char** argv) { return weaponclass::Cases<weaponclass::Native>(argc,argv); }