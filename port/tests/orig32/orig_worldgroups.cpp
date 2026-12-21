#include "world_snapshot.h"
#include "console.h"
#include "../worldgroups_fixture.h"

namespace worldselect {
struct Groups : Snapshot {
    using Snapshot::Snapshot;
    void Restore(const SavedGroups& groups) { VerifyInput(orders32::RestoreGroups(view,groups)); }
    void Command(const char* command,bool active=true) {
        Word(0x18ca654)=P(ui.wrapper);
        Word(0x18ca63c)=active?view.Address():0;
        console32::ExecuteCommand(command);
        Word(0x18ca63c)=view.Address();
        Word(0x18ca654)=0;
        Show(Mask(Selection()));
        Script("inspectGroups()");
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    return RunIdle(argc,argv,worldselect::snapshotUnits,[](auto rules,unsigned n) {
        worldselect::RegisterUnitForms();
        Call(0xab27a0);Call(0xab2a60);
        console32::PrepareOutput();
        Call(0x417a30);Call(0x420030);
        console32::Handler handler(0,[](uint32_t,const char* text){worldselect::Message(text);});
        handler.Add();
        Call(0x108a890);Call(0x108a8d0);
        for (const char* name:{"UI_MakeSelectionSet","UI_ApplySelectionSet"}) {
            auto* command=console32::FindCommand(name);
            worldselect::VerifyInput(command!=nullptr);
            worldselect::Message(command->name);
            worldselect::Message(command->help);
        }
        worldselect::GroupTests<worldselect::Groups>(rules,n);
        Call(0x10bc3a0);Call(0x10bc370);
        handler.Remove();
        console32::FinishCommands();
    });
}
