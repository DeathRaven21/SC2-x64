#include "worldsnapshot_native.h"
#include "worldgroups_fixture.h"
#include "../src/moho/SelectionConsole.h"
#include "../src/moho/ThreadDispatch.h"

namespace worldselect {
struct Groups : Snapshot {
    using Snapshot::Snapshot;
    UserOrderLuaBindings orderForms{groups,orders};
    Console console;
    SelectionConsole commandsForView{console,view};

    void Restore(const SavedGroups& groups) {
        auto saved=std::make_shared<SavedSelectionSets>(groups);
        auto observer=saved;
        RestoreSelectionSets(orders,saved);
        VerifyInput(!saved && observer.use_count()==1 && *observer==groups);
    }
    void Command(const char* command,bool active=true) {
        view.session=active?&driver:nullptr;
        console.Execute(command);
        Show(Mask(orders.Selected()));
        Script("inspectGroups()");
    }
};
struct Handler final : IConOutputHandler {
    void Output(const char* text) override { Message(text); }
};
} // namespace worldselect

int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    worldselect::Handler handler;
    Moho::AddConsoleOutputHandler(handler);
    return RunIdle(argc,argv,worldselect::snapshotUnits,[](auto rules,unsigned n) {
        for (const char* name:{"UI_MakeSelectionSet","UI_ApplySelectionSet"}) {
            auto* command=Moho::Console::Get().Find(name);
            worldselect::VerifyInput(command!=nullptr);
            worldselect::Message(command->Name());
            worldselect::Message(command->Help());
        }
        worldselect::GroupTests<worldselect::Groups>(rules,n);
    });
}
