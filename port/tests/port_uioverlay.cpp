#include "../src/moho/UIOverlayLua.h"
#include "../src/moho/RangeOverlayLua.h"
#include "../src/moho/UserOrder.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/ScriptState.h"
#include "uioverlay_fixture.h"
extern "C" {
#include <lua.h>
}

namespace uioverlay {
using namespace Moho;
struct Native {
    ScriptState ui;
    CClientManagerImpl manager{0,0,false};
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB database{0};
    SimConsoleContext view;
    UserOrderContext orders{driver,database,view};
    RangeOverlaySession filters;
    UIOverlayContext context{orders,filters};
    LuaInitGroups groups;
    UIOverlayBindings bindings{groups,context};
    UserUnit units[8];
    UserEntity prop;
    Native() {
        auto* L=ui.Get();
        Check(!ui.Run(setup,"@init"));
        for (U i=0;i<8;++i) {
            if (names[i]) {
                lua_getglobal(L,names[i]);
                Check(units[i].Attach(LuaObject(L,-1)));
                lua_settop(L,0);
                orders.entities[ids[i]]=&units[i];
            } else orders.entities[ids[i]]=i==4?&prop:nullptr;
        }
        for (auto* group:{&groups.core,&groups.user}) {
            for (auto* form=group->First();form;form=form->Next())
                std::printf("%s %s %s\n",form->Name(),form->Category(),form->Help());
            group->Apply(L);
        }
    }
    void Show() { std::printf(" %x",U(filters.economy)|(U(filters.teamColors)<<8)); }
    void Test(U i,bool active) {
        auto* L=ui.Get();
        view.session=active?&driver:nullptr;
        if (i==1) RegisterUIOverlayLua(L,context);
        Check(!ui.Run("test("+std::to_string(i)+")","@fixture"));
        lua_getglobal(L,"result");
        std::printf("%u %s",i,lua_tostring(L,-1));
        lua_pop(L,1);
        Show();
        for (auto* method:{"RenderOverlayMilitary","RenderOverlayIntel","RenderOverlayEconomy","TeamColorMode"}) {
            lua_getglobal(L,method);
            lua_getglobal(L,"argument");
            Check(!lua_pcall(L,1,0,0));
            Show();
        }
        Check(!lua_gettop(L));
        std::printf("\n");
    }
};
} // namespace uioverlay
int main(int argc,char** argv) {
    Moho::UserUnit::RegisterReflection();
    return uioverlay::Run<uioverlay::Native>(argc,argv);
}
