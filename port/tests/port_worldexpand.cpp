#include "worldclick_native.h"
#include "worldexpand_fixture.h"
#include "../src/moho/SelectionConsole.h"

namespace worldselect {
struct ExpandTest : Click {
    using Click::Click;
    Console console;
    SelectionConsole commandsForView{console,view};
    void Configure(U i) {
        if (!i) console.Execute(expandName);
        view.session=&driver;
        VerifyInput(view.world==&input);
        if (i%17) return;
        visible.clear();
        for (U j=0;j<124;++j) visible.push_back(j%13?units+j%3:nullptr);
    }
    void Expand(bool named,bool pad,bool event) {
        if (named) input.selection.visibleEntities=[this]{ ++calls;return visible; };
        else input.selection.visibleEntities={};
        services.controller=pad;
        if (event) Show(Send(14,0,0,2));
        else console.Execute(expandName);
        Show(calls);
        U mask=0;
        auto selected=orders.Selected();
        for (U j=0;j<3;++j) if (selected.count(units+j)) mask|=1u<<j;
        Show(mask);
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    struct Handler final : Moho::IConOutputHandler {
        void Output(const char* text) override { std::printf("[%s]",text); }
    } handler;
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    Moho::AddConsoleOutputHandler(handler);
    return RunIdle(argc,argv,worldselect::clickUnits,[](auto rules,unsigned n) {
        auto* cmd=Moho::Console::Get().Find(worldselect::expandName);
        worldselect::VerifyInput(cmd);
        std::printf("%s %s\n",cmd->Name(),cmd->Help());
        worldselect::ExpandTests<worldselect::ExpandTest>(rules,n);
    });
}
