#include "SimConsoleArchive.h"
#include "Sim.h"
#include "SimConsole.h"
#include "gpg/Archive.h"
#include "gpg/Log.h"

namespace Moho {
void WriteSimConsole(gpg::WriteArchive& a,const Sim& sim) {
    for (auto& slot:sim.mConsole.mValues) {
        if (!slot) continue;
        a.WriteString(slot->mName);
        auto ref=slot->Ref();
        a.WriteString(ref.mType->GetLexical(ref));
    }
    a.WriteString({});
}

void ReadSimConsole(gpg::ReadArchive& a,Sim& sim) {
    std::string name,value;
    for (;;) {
        a.ReadString(&name);
        if (name.empty()) return;
        a.ReadString(&value);
        auto* command=CSimConCommand::Find(name);
        auto* variable=command ? command->AsVariable():nullptr;
        if (!variable) {
            gpg::LOG_Printf("Reference to unknown console variable: %s",name.c_str());
            continue;
        }
        // Restoring a variable goes directly through its reflected value.
        // Commands, cheat checks and their console messages do not run.
        auto ref=variable->Instance(sim).Ref();
        ref.mType->SetLexical(ref,value.c_str());
    }
}
} // namespace Moho
