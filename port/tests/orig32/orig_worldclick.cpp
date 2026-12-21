#include "world_click.h"

int main(int argc,char** argv) {
    return RunIdle(argc,argv,worldselect::clickUnits,[](auto rules,unsigned n) {
        console32::PrepareOutput();
        Call(0x417a30);Call(0x420030);
        Call(0x1091a70);Call(0x1091b20);
        for (auto* name:{"ui_DebugAltClick","UI_SelectAnything"}) {
            auto* command=console32::FindCommand(name);
            worldselect::VerifyInput(command);
            std::printf("%s %s\n",command->name,command->help);
            std::string key=std::string(name)+" true";
            console32::ExecuteCommand(key.c_str());
        }
        worldselect::VerifyInput(worldselect::Input::Byte(0x18cad3d) && worldselect::Input::Byte(0x18cad3e));
        Call(0x10c0120);Call(0x10c00e0);
        console32::FinishCommands();
        SetImport(0x10c55b4,reinterpret_cast<void*>(worldselect::Click::Signal));
        worldselect::ClickTests<worldselect::Click>(rules,n);
    });
}
