#pragma once
#include "worldidle_native.h"
#include "../src/moho/UserPanel.h"

namespace worldselect {
struct QueryHost : Input {
    using Input::Input;
    UserPanel panel{ui.Get(),orders};
    template<class Plan>
    void Begin(const Plan& p) {
        for (U j=0;j<3;++j) {
            auto& u=units[j];
            u.mBlueprint=static_cast<RUnitBlueprint*>(orders.rules->AtOrdinal(p.BP(j)));
            u.InitializeQueues(db,*orders.rules);
            VerifyInput(u.Table().Push());
            lua_setglobal(ui.Get(),j==0?"a":j==1?"b":"c");
        }
    }
    void Script(const char* text) {
        if (ui.Run(text,"@unit")) {
            std::fprintf(stderr,"%s\n",lua_tostring(ui.Get(),-1));
            std::abort();
        }
        VerifyInput(!lua_gettop(ui.Get()));
        lua_getglobal(ui.Get(),"result");
        std::puts(lua_tostring(ui.Get(),-1));
        lua_pop(ui.Get(),1);
    }
    void End() {}
};
} // namespace worldselect
