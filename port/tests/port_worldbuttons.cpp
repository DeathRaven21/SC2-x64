#include "worldview_native.h"
#include "worldbuttons_fixture.h"

namespace worldselect {
struct CheckWorld : Native {
    using Native::Native;
    void Press(const ButtonTest& p) {
        ScriptState ui;
        view.lua=ui.Get();
        CheckButton(!ui.Run(buttonScript,"@buttons"));
        CheckButton(!ui.Run(p.init,"@input"));
        WorldCursor point;
        point.valid=p.valid;point.hoveredCommand=p.id;
        auto event=[](const WorldOrderEvent& e) {
            Show(e.kind);Show(e.action);Show(e.valid);Show(e.hoveredCommand);
            Show(e.modifiers);Show(e.commandId);Show(e.index);
        };
        event(world.CancelEvent(point,p.keys));
        event(world.SelectionEvent(point,p.keys));
        WorldOrderServices services;
        services.sound=[](const char* name) { std::printf("%s ",name); };
        world.StartControllerOrder(services,p.command,p.button==9);
        event(world.CancelEvent(point,p.keys));
        event(world.SelectionEvent(point,p.keys));
        CheckButton(!lua_gettop(view.lua));
        lua_getglobal(view.lua,"result");
        std::printf("%s",lua_tostring(view.lua,-1));
        lua_pop(view.lua,1);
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
    worldselect::Buttons<worldselect::CheckWorld>(catalog.rules.get(),argc>1?std::atoi(argv[1]):512);
}
