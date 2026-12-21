#include "../src/moho/ScriptState.h"
#include "../src/moho/UserHealth.h"
#include "../src/moho/UserUnit.h"
#include "userhealth_fixture.h"
extern "C" {
#include <lua.h>
}

namespace userhealth {
using namespace Moho;

struct Native {
    struct Item final : Listener<UserUnit*> {
        Native* owner=nullptr;
        U index=0;
        void OnEvent(UserUnit* unit) override {
            HealthCheck(unit==owner->current);
            HealthCheck(!owner->vm.Run(logListener[index],"@health"));
            if (index==0) {
                if (owner->action==1) Unsubscribe();
                if (owner->action==2) owner->items[1].Unsubscribe();
                if (owner->action==3) owner->channel.Subscribe(owner->items[3]);
            }
        }
    };
    ScriptState vm;
    UserUnit units[2];
    Broadcaster<UserUnit*> channel;
    Item items[4];
    UserUnit* current=nullptr;
    U action=0;

    Native() {
        HealthCheck(!vm.Run(script,"@health"));
        auto* L=vm.Get();
        for (U i=0;i<2;++i) {
            lua_getglobal(L,names[i]);
            HealthCheck(units[i].Attach(LuaObject(L,-1)));
            lua_settop(L,0);
        }
    }
    void Start(U mask) {
        HealthCheck(!vm.Run("result=''","@health"));
        for (U i=0;i<4;++i) {
            auto& item=items[i];
            item.Unsubscribe();
            item.owner=this;
            item.index=i;
            if (mask&(1u<<i)) channel.Subscribe(item);
        }
    }
    void Emit(U i,bool loss,U edit) {
        auto* L=vm.Get();
        const int top=lua_gettop(L);
        current=&units[i];
        action=edit;
        if (loss) UserUnitDamaged(*current,L,&channel);
        else UserUnitHealed(*current,&channel);
        HealthCheck(lua_gettop(L)==top);
    }
    std::string Result() {
        auto* L=vm.Get();
        lua_getglobal(L,"result");
        std::string value=lua_tostring(L,-1);
        lua_pop(L,1);
        return value;
    }
};

void ScriptErrors() {
    Native ui;
    ui.Start(1);
    HealthCheck(!ui.vm.Run("function import() return {OnFocusArmyUnitDamaged=function(v) result=result..v.id;error('health') end} end","@health"));
    ui.Emit(0,true,0);
    ui.Emit(1,false,0);
    HealthCheck(ui.Result()=="AfA");
    HealthCheck(!ui.vm.Run("function import() error('no module') end","@health"));
    ui.Emit(0,true,0);
    HealthCheck(ui.Result()=="AfAA");
    UserUnitDamaged(ui.units[0],nullptr,nullptr);
    UserUnitHealed(ui.units[0],nullptr);
}
} // namespace userhealth

int main(int argc,char** argv) {
    Moho::UserUnit::RegisterReflection();
    userhealth::ScriptErrors();
    return userhealth::Run<userhealth::Native>(argc,argv);
}
