#pragma once
#include "worldinput_native.h"
#include "worldidle_fixture.h"
#include "../src/moho/UserOrderLua.h"
#include "../src/moho/UserResearch.h"

namespace worldselect {
struct IdleTest : Input {
    using Input::Input;
    UserArmyContext player{0};
    UserArmy army;
    LuaInitGroups groups;
    UserOrderLuaBindings forms{groups,orders};
    void Init(const IdlePlan& p) {
        orders.player=&player;
        player.armies.push_back(&army);
        if (p.observer) {
            view.army=~0u;
            VerifyInput(!input.CycleIdleEngineer());
        }
        groups.user.Apply(ui.Get());
        VerifyInput(!ui.Run(idleScript,"@idle"));
        for (U j=0;j<3;++j) {
            lua_getglobal(ui.Get(),j==0?"a":j==1?"b":"c");
            VerifyInput(units[j].Attach(LuaObject(ui.Get(),-1)));
            lua_pop(ui.Get(),1);
        }
        point.position=view.cursor;
        if (p.target<3) point.target.Set(units+p.target);
        orders.SetWorldCursor(point.position,point.target.Get());
        input.pad.command=[](const char* key) { std::printf("%s ",key); };
        services.controller=true;
        input.stick.rightTrigger=true;
        UserUnit expired;
        army.SetIdleEngineer(expired,true);
        army.SetIdleFactory(expired,true);
        army.SetIdleExperimental(expired,true);
    }
    void Set(U j,U kind,bool idle) {
        if (!kind) army.SetIdleEngineer(units[j],idle);
        else if (kind==1) army.SetIdleFactory(units[j],idle);
        else army.SetIdleExperimental(units[j],idle);
    }
    void Next(bool factory) {
        Show(factory?Send(16,0,0,3):input.CycleIdleEngineer());
        Show(Mask(orders.Selected()));
    }
    void Inspect() {
        VerifyInput(!ui.Run("inspectIdle()","@idle"));
        Show(Mask(army.GetIdleExperimentals()));
    }
    void Finish() {
        ShowQueues();
    }
};
} // namespace worldselect

template<class Test>
int RunIdle(int argc,char** argv,const char* definitions,Test test) {
    Moho::MAUI_RegisterEventTypes();
    Moho::UNITCOMMAND_RegisterEnums();
    Moho::STI_RegisterStates();
    Moho::UserUnit::RegisterReflection();
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(definitions);
    catalog.Publish();
    test(catalog.rules.get(),argc>1?std::atoi(argv[1]):1024);
    return 0;
}
