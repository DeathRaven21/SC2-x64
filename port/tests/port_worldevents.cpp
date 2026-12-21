#include "worldview_native.h"
#include "worldevents_fixture.h"

namespace worldselect {
struct CheckWorld : Native {
    using Native::Native;
    void Cursor(const WorldCursor& cursor) {
        Show(cursor.valid);
        Point(&cursor.position.x);
        auto* target=cursor.target.Get();
        Show(target?target->mId.value:0);
        Show(cursor.hoveredCommand);
        Show(unsigned(cursor.feedback.x));Show(unsigned(cursor.feedback.y));
    }
    void Event(const WorldOrderEvent& event) {
        Show(event.kind);Show(event.action);
        Show(event.blueprint?event.blueprint->mBlueprintOrdinal+1:0);
        Cursor(event);
        Cursor(event.secondary);
        Show(event.modifiers);Show(event.commandId);Show(event.index);
    }
    void ClickEvents(const Click& c) {
        ScriptState ui;
        view.lua=ui.Get();
        view.army=c.army==1?~0u:0;
        if (c.army==2) orders.armies[0]=nullptr;
        CheckClick(!ui.Run(modes,"@modes"));
        CheckClick(!ui.Run(("code="+std::to_string(c.code)).c_str(),"@input"));
        for (U j=0;j<3;++j)
            units[j].mUnitVariable.mAttributes.mCommandCaps=ERuleBPUnitCommandCaps(c.caps[j]);
        WorldOrderServices services;
        services.formationId=c.count?int(c.index%c.count):-1;
        services.formationCount=int(c.count);
        services.CycleFormation();
        Show(services.formationId);Show(services.spacing==0);
        WorldCursor cursor;
        cursor.valid=c.valid;
        cursor.position={c.point[0],c.point[1],c.point[2]};
        cursor.feedback={c.feedback[0],c.feedback[1],0};
        cursor.hoveredCommand=c.id;
        if (c.target<3) cursor.target.Set(units+c.target);
        WorldOrderEvent initial(cursor,c.keys);
        Event(initial);
        auto first=world.PrimaryEvent(cursor,c.keys);
        auto second=world.SecondaryEvent(cursor,c.keys);
        Event(first);Event(second);
        initial.secondary=cursor;
        initial.index=c.index;
        auto copy=initial;
        first=copy;
        Event(first);
        second=initial;
        second.secondary=WorldCursor{};
        Event(second);
        CheckClick(lua_gettop(view.lua)==0);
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
    auto data=worldselect::CursorCatalog();
    bindtest::EntitiesSession catalog(data.c_str());
    catalog.Publish();
    worldselect::Clicks<worldselect::CheckWorld>(catalog.rules.get(),argc>1?std::atoi(argv[1]):512);
}
