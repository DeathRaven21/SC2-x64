#include "worldview_native.h"
#include "worldscript_fixture.h"

namespace worldselect {
struct Owner { ScriptState ui; };
struct CheckWorld : Owner, Native {
    using Native::Native;
    std::string Test(U action,U mode,bool entity,U keys) {
        auto* L=ui.Get();
        view.lua=L;view.army=0;
        auto flag=std::make_shared<bool>(false);
        orders.refresh=flag;
        Check(!ui.Run(script,"@ui"));
        auto flags="mode="+std::to_string(mode)+(action==0x4000000?" ability=true":" ability=false");
        Check(!ui.Run(flags.c_str(),"@config"));
        for (U j=0;j<3;++j) {
            lua_getglobal(L,names[j]);
            Check(units[j].Attach(LuaObject(L,-1)));
            lua_settop(L,0);
        }
        Check(lua_gettop(L)==0);
        WorldOrderEvent event;
        event.action=ERuleBPUnitCommandCaps(action);
        event.position={22.5f,4,18.5f};
        event.modifiers=keys;
        if (entity) event.target.Set(&units[2]);
        WorldOrderServices services;
        world.Dispatch(event,services);
        Show(*flag);
        Check(lua_gettop(L)==0);
        lua_getglobal(L,"result");
        std::string result=lua_tostring(L,-1);
        lua_pop(L,1);
        return result;
    }
};
} // namespace worldselect
int main(int argc,char** argv) {
    Moho::UNITCOMMAND_RegisterEnums();
    Moho::STI_RegisterStates();
    Moho::UserUnit::RegisterReflection();
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(worldselect::records);
    catalog.Publish();
    worldselect::ScriptOrders<worldselect::CheckWorld>(catalog.rules.get(),argc>1?std::atoi(argv[1]):512);
}
