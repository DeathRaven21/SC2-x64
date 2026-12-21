#include "worldinput_native.h"

namespace worldselect {
struct ReleaseTest : Input {
    using Input::Input;
    void Run(const Release& p) {
        VerifyInput(!ui.Run(p.mode?"active=true":"active=false","@mode"));
        if (p.observer==1) view.army=~0u;
        if (p.observer==2) orders.armies[0]=nullptr;
        Show(Send(p.press,3,32));
        Show(input.context.event.kind);Show(input.context.last);
        point.hoveredCommand=p.hover;
        input.areaSelection=p.areaSelection;
        input.mouse.captured=p.captured;
        services.dragging=true;
        Show(Send(7,3,p.keys));
        Show(services.dragging);
        Show(input.areaSelection);
        ShowQueues();
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    Moho::MAUI_RegisterEventTypes();
    Moho::UNITCOMMAND_RegisterEnums();
    Moho::STI_RegisterStates();
    Moho::UserUnit::RegisterReflection();
    bindtest::Entities host;
    auto data=worldselect::InputCatalog();
    bindtest::EntitiesSession catalog(data.c_str());
    catalog.Publish();
    worldselect::Releases<worldselect::ReleaseTest>(catalog.rules.get(),argc>1?std::atoi(argv[1]):1024);
}
