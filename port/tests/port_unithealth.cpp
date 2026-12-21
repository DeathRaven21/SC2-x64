#include "unithealth_fixture.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/Unit.h"
#include "../src/moho/LuaCallObserver.h"
#include <cstring>
extern "C" {
#include <lua.h>
}

namespace unithealth {
using namespace Moho;
struct Native : LuaCallObserver {
    U errors=0;
    void OnError(const char* method,const char* detail) noexcept override {
        Check(!std::strcmp(method,"OnHealthChanged"));
        if (!errors) Check(std::strstr(detail,"health probe"));
        else Check(!std::strcmp(detail,"(non-string error)"));
        ++errors;
    }
    void Pad() { lua_getglobal(L,"actor"); }
    void Unpad() {
        Check(lua_gettop(L)==1 && lua_istable(L,1) && errors==2);
        lua_settop(L,0);
    }
    ScriptState vm;
    lua_State* L=vm.Get();
    Sim sim;
    Unit unit{&sim};
    Entity other{&sim};
    Native() {
        SIM_RegisterVariables();
        CScriptObject::Register(L);
        Check(!vm.Run(script,"@health"));
        lua_getglobal(L,"actor");
        Check(unit.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
    }
    void Begin(float hp,float cap,U i) {
        dynamic_cast<TSimConVar<bool>&>(*CSimConCommand::Find("NoDamage")).Get(sim)=(i&1)!=0;
        unit.mVariable.mUnknown1C[0]=hp;unit.mVariable.mUnknown1C[1]=cap;
        unit.mVariable.mUnknown115=i&2;
        unit.mUnitVariable.mUnknown04[1]=i%5==1;
        unit.mDirty.Unlink();other.mDirty.Unlink();
        if (i%3) unit.mDirty.MoveToTailOf(&sim.mDirty);
        other.mDirty.MoveToTailOf(&sim.mDirty);
    }
    void Apply(int op,float value) {
        if (op==0) unit.SetHealth(value);
        else {
            if (op==1) unit.mUnitVariable.mUnknown04[1]=0;
            unit.AdjustHealth(&other,value);
        }
        std::printf(" %x:%d%d",Bits(unit.mVariable.mUnknown1C[0]),
                    !unit.mDirty.Empty(),sim.mDirty.mPrev==&unit.mDirty);
    }
    void End() {
        Check(!lua_gettop(L));lua_getglobal(L,"result");
        std::printf(" %s\n",lua_tostring(L,-1));lua_settop(L,0);
        Check(!vm.Run("result=''","@reset"));
    }
};
} // namespace unithealth
int main(int argc,char** argv) { return unithealth::Cases<unithealth::Native>(argc,argv); }
