#pragma once
#include "userlist_fixture.h"
#include "ClientManager.h"
#include "ScriptState.h"
#include "UserListLua.h"
#include "UserOrder.h"
extern "C" {
#include "lua.h"
}

namespace userlist {
using namespace Moho;
struct Native {
    struct Manager : CClientManagerImpl {
        Manager() : CClientManagerImpl(0,0,false) {}
        void Broadcast(const CMessage& m) override { Wire(m.Data(),m.Size()); }
    } manager;
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB db{0};
    ScriptState ui;
    UserUnit units[3];
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    LuaInitGroups groups;
    UserListLuaBindings bindings{groups,orders};
    Native() {
        auto* L=ui.Get();
        view.lua=L;
        view.session=&driver;
        groups.user.Apply(L);
        Check(!ui.Run(init,"@setup"));
        for (U j=0;j<3;++j) {
            auto& unit=units[j];
            unit.mId={12+j};
            orders.entities[12+j]=&unit;
            lua_getglobal(L,j==0?"a":j==1?"b":"c");
            Check(unit.Attach(LuaObject(L,-1)));
            lua_pop(L,1);
        }
        lua_settop(L,0);
    }
    void Beat(U beat) { driver.mBeat=beat;driver.mPendingSince=1; }
    void Session(bool active) { view.session=active ? &driver : nullptr; }
    void Submit(const char* script) {
        auto* L=ui.Get();
        if (ui.Run(script,"@list")) {
            std::fprintf(stderr,"%s\n",lua_tostring(L,-1));
            std::abort();
        }
        Check(!lua_gettop(L));
        lua_getglobal(L,"result");
        std::printf("%s ",lua_tostring(L,-1));
        lua_pop(L,1);
    }
};
} // namespace userlist
