#include "worldclick_native.h"

int main(int argc,char** argv) {
    return RunIdle(argc,argv,worldselect::clickUnits,[](auto rules,unsigned n) {
        Moho::MainThreadDispatcher().RegisterCurrentThread();
        auto& console=Moho::Console::Get();
        for (auto* name:{"ui_DebugAltClick","UI_SelectAnything"}) {
            auto* command=console.Find(name);
            worldselect::VerifyInput(command);
            std::printf("%s %s\n",command->Name(),command->Help());
            console.Execute((std::string(name)+" true").c_str());
        }
        worldselect::VerifyInput(Moho::WorldSelection::DebugAltClick && Moho::WorldSelection::SelectAnything);
        worldselect::ClickTests<worldselect::Click>(rules,n);
    });
}
