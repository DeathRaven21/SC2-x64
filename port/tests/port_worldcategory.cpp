#include "worldcategory_native.h"

int main(int argc,char** argv) {
    struct Handler final : Moho::IConOutputHandler {
        void Output(const char* text) override { std::printf("[%s]",text); }
    } handler;
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    Moho::AddConsoleOutputHandler(handler);
    return RunIdle(argc,argv,worldselect::categoryUnits,[](auto rules,unsigned n) {
        auto* cmd=Moho::Console::Get().Find(worldselect::categoryName);
        worldselect::VerifyInput(cmd);
        std::printf("%s %s\n",cmd->Name(),cmd->Help());
        worldselect::CategoryTests<worldselect::CategoryTest>(rules,n);
    });
}
