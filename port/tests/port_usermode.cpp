#include "rule_entities.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/UserCommandMode.h"
#include "usermode_fixture.h"

namespace usermode {
using namespace Moho;
struct Native {
    ScriptState ui,otherVm;
    UserUnit units[4];
    CClientManagerImpl manager{0,0,false};
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB database{0};
    SimConsoleContext view;
    UserOrderContext context{driver,database,view};
    explicit Native(RRuleGameRules* rules) {
        auto* L=ui.Get();
        context.rules=rules;
        view.lua=L;
        Verify(!ui.Run(script,"@ui") && !otherVm.Run(other,"@sim"));
        for (U j=0;j<4;++j) {
            auto& unit=units[j];
            unit.mId={UnitId(j)};
            context.entities[UnitId(j)]=&unit;
            lua_getglobal(L,names[j]);
            Verify(unit.Attach(LuaObject(L,-1)));
            lua_settop(L,0);
        }
        units[1].mPosition={11.25f,2,38};
    }
    std::string Test(const Plan& p) {
        auto* L=ui.Get();
        SUnitCommand command(static_cast<EUnitCommandType>(p.type));
        command.mTarget={static_cast<ESTITargetType>(p.target),{p.entity},
                         {p.position[0],p.position[1],p.position[2]}};
        if (p.blueprint) command.mBlueprint=static_cast<RUnitBlueprint*>(context.rules->AtOrdinal(p.blueprint-1));
        if (p.payload) {
            auto* source=p.payload==1?L:otherVm.Get();
            lua_getglobal(source,"payload");
            command.mData=LuaObject(source,-1);
            lua_pop(source,1);
        }
        UserOrderContext::Units list;
        UserSelection selected;
        for (U j=0;j<p.unitCount;++j) {
            list.push_back(&units[j%4]);
            selected.try_emplace(&units[j%4],&units[j%4]);
        }
        EndUserCommandMode(L);
        OnUserCommandIssued(context,list,command,p.clear);
        auto reply=VerifyScriptCommand(context,selected,command,p.clear);
        Verify(!lua_gettop(L) && !lua_gettop(otherVm.Get()));
        Verify(reply.Push());
        lua_setglobal(L,"reply");
        Verify(!ui.Run("result=result..'/'..tostring(reply)","@ui"));
        lua_getglobal(L,"result");
        std::string value=lua_tostring(L,-1);
        lua_pop(L,1);
        Verify(!ui.Run("function import() return {VerifyScriptCommand=function(e) e.failed=1;error('script') end} end","@ui"));
        auto fallback=VerifyScriptCommand(context,list,command,p.clear);
        Verify(fallback.Push());
        lua_setglobal(L,"fallback");
        Verify(!ui.Run("assert(fallback.failed==1 and fallback.CommandType==reply)","@ui"));
        Verify(!lua_gettop(L) && !lua_gettop(otherVm.Get()));
        return value;
    }
};
} // namespace usermode

int main(int argc,char** argv) {
    Moho::UNITCOMMAND_RegisterEnums();
    Moho::STI_RegisterStates();
    Moho::UserUnit::RegisterReflection();
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(usermode::records);
    catalog.Publish();
    usermode::Run<usermode::Native>(catalog.rules.get(),argc>1?std::atoi(argv[1]):64);
}
