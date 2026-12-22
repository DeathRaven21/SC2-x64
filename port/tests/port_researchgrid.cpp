#include "researchgrid_fixture.h"
#include "../src/moho/ResearchPanel.h"
#include "../src/moho/ScriptColor.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/LuaTable.h"
extern "C" {
#include <lua.h>
}

namespace researchgrid {
using namespace Moho;
struct Native {
    ScriptState ui;
    LuaObject definition,first,keepDefinition,keepInitial;
    ResearchPanel::GridData data;
    Native() { Check(!ui.Run(script,"@grid")); }
    LuaObject Table(const char* name) {
        auto* L=ui.Get();
        lua_getglobal(L,name);
        LuaObject value(L,-1);
        lua_pop(L,1);
        return value;
    }
    void Load(U i,bool controller) {
        Check(!ui.Run(("populate("+std::to_string(i)+")").c_str(),"@load"));
        auto grid=Table("research_grid");
        definition=Table("ResearchDefinitions");
        first=LuaRawField(grid,"initial_research");
        data=ResearchPanel::ReadGrid(grid,controller);
        for (auto value:{data.elementWidth,data.elementHeight,data.unitWidth,data.unitHeight,
                         data.iconWidth,data.iconHeight,data.levelX,data.levelY,data.lineHeight}) Emit(value);
        Emit(data.levelFont);
        Emit(data.lineActive);
        Emit(data.lineInactive);
        for (auto key:{"researched","unresearched","unavailable","locked","disabled"})
            Emit(int(SCR_Color(data.colors.at(key))));
        Emit(data.initial.at("tag"));
        Emit(data.images.at("over"));
        Sounds(data.sounds);
        if (!keepDefinition.State()) { keepDefinition=definition;keepInitial=first; }
        Check(!lua_gettop(ui.Get()));
    }
    void Release() {
        definition.Release();
        first.Release();
        data={};
        for (const auto* object:{&keepDefinition,&keepInitial}) {
            auto tag=LuaRawField(*object,"tag");
            Check(tag.Push());
            Emit(lua_tostring(ui.Get(),-1));
            lua_pop(ui.Get(),1);
        }
        Check(!lua_gettop(ui.Get()));
    }
};
}
int main(int argc,char** argv) { return researchgrid::Run<researchgrid::Native>(argc,argv); }
