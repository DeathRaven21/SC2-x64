#include "worldview_native.h"
#include "../src/moho/AbilityBlueprint.h"
#include "../src/moho/CategoryLua.h"
#include "../src/moho/UserPanel.h"
#include "userpanel_fixture.h"

namespace worldselect {
struct Panel : Native {
    using Native::Native;
    void Probe(ScriptState& ui,RAbilityBlueprint& bp,U i) {
        PanelCase p(i);
        Apply(p.setup);
        auto& u=units[0];
        auto& v=u.mUnitVariable;
        u.mId={p.id};
        u.mHealth=p.health;
        u.mMaxHealth=p.maximum;
        v.mFlags68[0]=bool(i&1);
        v.mFlags68[1]=bool(i&2);
        v.mFlags68[2]=bool(i&4);
        v.mFlags68[8]=bool(i&8);
        v.mUnknown2C[0]=p.fuel;
        v.mUnknown2C[3]=p.work;
        v.mAttributes.mValues[14]=p.buildRate;
        v.mAttributes.mValues[16]=p.repairRate;
        for (U f=0;f<3;++f) for (U t=0;t<3;++t) v.mUnknown3C[f][t]=p.count[f][t];
        v.mAbilities.resize(p.abilities);
        for (U j=0;j<p.abilities;++j) {
            v.mAbilities[j].mBlueprint=&bp;
            v.mAbilities[j].mEnabled=(i+j)%2;
        }
        if (i&16) u.mBuilder.Set(units+1);
        view.lua=ui.Get();
        LuaInitGroups groups;
        CategoryLuaBindings categories(groups);
        groups.core.Apply(view.lua);
        lua_settop(view.lua,0);
        CheckContext(!ui.Run(initPanel,"@init"));
        for (int j=0;j<2;++j) {
            lua_getglobal(view.lua,j?"other":"commander");
            CheckContext(units[j].Attach(LuaObject(view.lua,-1)));
            lua_pop(view.lua,1);
        }
        orders.entities.erase(14);
        UserPanel api(view.lua,orders);
        CheckContext(!lua_gettop(view.lua) && !units[2].Table().State());
        orders.entities.emplace(14,units+2);
        api.AttachUnits();
        api.AttachUnits();
        CheckContext(!lua_gettop(view.lua) && units[2].Table().Push());
        lua_setglobal(view.lua,"last");
        if (ui.Run(panelScript,"@userpanel")) {
            std::fprintf(stderr,"%s\n",lua_tostring(view.lua,-1));
            std::abort();
        }
        CheckContext(!lua_gettop(view.lua));
        lua_getglobal(view.lua,"result");
        std::printf("%s\n",lua_tostring(view.lua,-1));
        lua_pop(view.lua,1);
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    Moho::UNITCOMMAND_RegisterEnums();
    Moho::STI_RegisterStates();
    Moho::UserUnit::RegisterReflection();
    bindtest::Entities host;
    auto data=worldselect::ContextCatalog();
    bindtest::EntitiesSession catalog(data.c_str());
    catalog.Publish();
    worldselect::Data grids;
    Moho::RAbilityBlueprint ability("aim",catalog.rules.get());
    ability.mResourceId.mName="aim";
    int count=argc>1?std::atoi(argv[1]):1024;
    for (int i=0;i<count;++i) {
        Moho::ScriptState ui;
        worldselect::Panel(grids,catalog.rules.get()).Probe(ui,ability,i);
        worldselect::CheckContext(!ui.Run("assert(last:IsDead() and not last:IsIdle())","@retired"));
    }
}
