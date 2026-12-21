#include "unit_methods.h"
#include "unitluacast_fixture.h"
#include "../src/moho/StatValues.h"
#include "../src/moho/UnitCommand.h"
#include "../src/moho/UnitEnums.h"
#include "../src/moho/UnitLuaCast.h"

namespace unitluacast {
using namespace unitmethods64;
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    Unit actor,other;
    Entity entity;
    StatItem item{"probe"};
    Native() {
        Unit::RegisterReflection();
        UNIT_RegisterEnums();
        UNITCOMMAND_RegisterEnums();
        gpg::SER_RunHelpers();
        CScriptObject::Register(L);
        lua_settop(L,0);
        aibrain64::Run(vm,init);
        Unit expired;
        Check(actor.CScriptObject::Attach(Global(L,"actor")));
        Check(other.CScriptObject::Attach(Global(L,"other")));
        Check(entity.CScriptObject::Attach(Global(L,"entity")));
        Check(expired.CScriptObject::Attach(Global(L,"expired")));
        lua_settop(L,0); // The first LuaRefMetatable lookup leaves a registry miss.
        aibrain64::Run(vm,refs);
    }
    void Play(const Trial& t) {
        auto* unit=FindScriptUnit(Global(L,t.key));
        Check(!unit || unit==&actor || unit==&other);
        std::printf("%u ",!unit ? 0u:unit==&actor?1u:2u);
        lua_getglobal(L,t.key);
        for (int i:{1,2,-1}) std::printf("%u",unsigned(LuaArgument(L,i).IsBoolean()));
        lua_pop(L,1);
        auto move=ERuleBPUnitMovementType(t.move);
        auto command=EUnitCommandType(t.command);
        auto a=gpg::REF_MakeDynamic(&move);
        auto b=gpg::REF_Make(&command);
        Check(a.mObj==&move && a.mType==gpg::RTYPE_Of<ERuleBPUnitMovementType>());
        Check(b.mObj==&command && b.mType==gpg::RTYPE_Of<EUnitCommandType>());
        for (auto ref:{a,b}) std::printf(" %s",ref.mType->GetLexical(ref).c_str());
        lua_pushstring(L,t.token.c_str());
        auto* text=lua_tostring(L,-1);
        item.mValue=int(~t.previous);
        item.mPrevValue=int(t.previous);
        item.mType=int(t.type);
        item.mMode=int(t.mode);
        item.mString="prior";
        SetStatPointer(item,text);
        Check(U(item.mValue.load())==U(reinterpret_cast<std::uintptr_t>(text)) && item.mString=="prior");
        std::printf(" %u %u %u\n",U(item.mPrevValue.load()),U(item.mType.load()),U(item.mMode.load()));
        lua_pop(L,1);
        Check(!lua_gettop(L));
    }
};
} // namespace unitluacast
int main(int argc,char** argv) { return unitluacast::Run<unitluacast::Native>(argc,argv); }
