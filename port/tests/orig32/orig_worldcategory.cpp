#include "world_category.h"

int main(int argc,char** argv) {
    return RunIdle(argc,argv,worldselect::categoryUnits,[](auto rules,unsigned n) {
        console32::PrepareOutput();
        Call(0x417a30);Call(0x420030);
        console32::Handler handler(0,[](uint32_t,const char* text){ std::printf("[%s]",text); });
        handler.Add();
        Call(0x10671c0);Call(0x1064720);Call(0x10647a0);
        Call(0x1091c20);Call(0x1091c00);
        Call(0xc104e0);Call(0x1091b80);
        auto* cmd=console32::FindCommand(worldselect::categoryName);
        worldselect::VerifyInput(cmd);
        std::printf("%s %s\n",cmd->name,cmd->help);
        worldselect::CategoryTests<worldselect::CategoryTest>(rules,n);
        Call(0x10c0140);Call(0xc10750);
        worldselect::VerifyInput(!console32::FindCommand(worldselect::categoryName));
        handler.Remove();
        console32::FinishCommands();
    });
}
