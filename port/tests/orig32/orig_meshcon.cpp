#include "console.h"
#include "classic_locale.h"
#include "../meshcon_fixture.h"

namespace meshcon {
struct Original {
    struct Command { U init,cleanup,address; };
    static constexpr Command commands[]{
        {0x10884e0,0x10ba7c0,0x1526907},
        {0x1088520,0x10ba7f0,0x1526940},
        {0x1088560,0x10ba820,0x1526944},
        {0x10885a0,0x10ba850,0x1526948},
        {0x10885e0,0x10ba880,0x152694c},
        {0x1088620,0x10ba8b0,0x1526950},
        {0x1088660,0x10ba8e0,0x18ca552},
        {0x10886a0,0x10ba910,0x1526941},
        {0x10886e0,0x10ba940,0x18ca553},
        {0x1088720,0x10ba970,0x1526954},
        {0x1088760,0x10ba9a0,0x1526958},
        {0x10887a0,0x10ba9d0,0x152695c},
        {0x10887e0,0x10baa00,0x18ca558},
        {0x1088850,0x10baa90,0x18ca564},
        {0x10888a0,0x10baae0,0x9ee3d0}
    };
    console32::Handler handler{0,[](U,const char* text){ Output(text); }};
    U actor[12]{},mesh[16]{},level[16]{},ref=P(level),releases=0;
    Original() {
        console32::SetupCommands();
        HookJump(0xf05a6b,reinterpret_cast<void*>(&_stricmp));
        unsigned n=0;
        for (auto& row:commands) {
            Call(row.init);
            auto* cmd=console32::FindCommand(variables[n++].name);
            Check(cmd && cmd->value==row.address);
        }
        auto* head=reinterpret_cast<U*>(Call(0x9e2b20)+0x80);
        head[0]=head[1]=P(actor+2);
        actor[2]=actor[3]=P(head);
        actor[8]=P(mesh);
        mesh[0x30/4]=P(&ref);
        mesh[0x34/4]=P(&ref)+4;
        handler.Add();
    }
    ~Original() {
        handler.Remove();
        Call(0x10baa30);
        for (U i=sizeof commands/sizeof *commands;i;--i) {
            Call(commands[i-1].cleanup);
            Check(!console32::FindCommand(variables[i-1].name));
        }
        console32::FinishCommands();
    }
    void Describe(const char* key) {
        auto* cmd=console32::FindCommand(key);
        std::printf("%s %s\n",cmd->name,cmd->help);
    }
    void Execute(const char* line) {
        level[0x34/4]=P(actor);
        console32::ExecuteCommand(line);
        if (!level[0x34/4]) ++releases;
    }
    void Report() {
        unsigned n=0;
        for (auto& row:commands) {
            char type=variables[n++].type;
            if (type=='c') continue;
            U bits=type=='b'?*reinterpret_cast<std::uint8_t*>(row.address):*reinterpret_cast<U*>(row.address);
            std::printf(" %x",bits);
        }
        for (U p:{0x151ffa5u,0x151deefu}) std::printf(" %x",unsigned(*reinterpret_cast<std::uint8_t*>(p)));
        std::printf(" %u\n",releases);
    }
};
} // namespace meshcon

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return meshcon::Run<meshcon::Original>(argc,argv);
}
