#include "console.h"
#include "classic_locale.h"
#include "statvalues.h"
#include "../sceneoverride_fixture.h"

namespace sceneoverride {
struct Original {
    static void __thiscall Toggle(U,U enabled) { Skeleton(enabled!=0); }
    U slots[16]{},*host=slots;
    Original() {
        console32::SetupCommands();
        HookJump(0xf05a6b,reinterpret_cast<void*>(&_stricmp));
        HookJump(0xeff46c,reinterpret_cast<void*>(stats32::HostAtof));
        slots[15]=P(reinterpret_cast<void*>(Toggle));
        static constexpr U handlers[]{0x9fe5d0,0x9fe600,0x9fe850,0x9feae0};
        for (U i=0;i<4;++i) {
            Call(0x10899c0+64*i);
            auto* cmd=console32::FindCommand(names[i]);
            Check(cmd && cmd->value==handlers[i]);
            std::printf("%s %s\n",cmd->name,cmd->help);
        }
        console32::Command temp;
        console32::MakeCommand(temp,"temp","",handlers[0]);
        Check(console32::FindCommand("temp"));
        console32::Destroy(temp,0x9fe5b0);
        Check(!console32::FindCommand("temp"));
    }
    ~Original() {
        Bind(false);
        for (U i=4;i;--i) {
            Call(0x10bb7d0+(i-1)*48);
            Check(!console32::FindCommand(names[i-1]));
        }
        console32::FinishCommands();
    }
    void Bind(bool present) { *reinterpret_cast<U*>(0x18f0698)=present?P(&host):0; }
    void Execute(const char* text) { console32::ExecuteCommand(text); }
    void Report() {
        for (U i=0;i<4;++i) floats::Print(U(*reinterpret_cast<unsigned char*>(0x18ca594+i)));
        U values[7];
        std::memcpy(values,reinterpret_cast<void*>(0x18ca598),sizeof values);
        floats::Print(values);
        floats::Print(U(*reinterpret_cast<unsigned char*>(0x18ca5b4)));
        floats::Print(*reinterpret_cast<U*>(0x18ca5b8));
        std::puts("");
    }
};
} // namespace sceneoverride
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return sceneoverride::Run<sceneoverride::Original>(argc,argv);
}