#include "../src/moho/ScriptState.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitArmor.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitLifecycle.h"
#include "unitarmor_fixture.h"
extern "C" {
#include <lua.h>
}
namespace unitarmor {
using namespace Moho;
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } spec;
    RUnitBlueprint bp{"U0001",&spec};
    Unit unit{nullptr};
    Native() {
        CScriptObject::Register(L);
        Run(script);
        lua_getglobal(L,"actor");
        Check(unit.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
        unit.mConstant.mBlueprint=&bp;
    }
    void Run(const char* source) { Check(!vm.Run(source,"@unitarmor")); }
    void Apply(const char* name) {
        bp.mDefense.mArmorType=name;
        ApplyUnitArmor(unit);
        Check(lua_gettop(L)==0);
        for (auto& entry:unit.EnsureLifecycle().mArmor) {
            U bits;
            std::memcpy(&bits,&entry.second,sizeof(bits));
            Emit(entry.first.c_str(),bits);
        }
        std::putchar('|');
    }
};
} // namespace unitarmor
int main(int argc,char** argv) { return unitarmor::Cases<unitarmor::Native>(argc,argv); }
