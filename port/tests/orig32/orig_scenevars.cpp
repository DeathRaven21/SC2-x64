#include "console.h"
#include "classic_locale.h"
#include "../scenevars_fixture.h"

namespace scenevars {
struct Original {
    struct Command { Value init,cleanup,address; };
    static constexpr Command commands[]{
        {0x10888f0,0x10bab30,0x1526904},
        {0x1088930,0x10bab60,0x1526905},
        {0x1088970,0x10bab90,0x1526906},
        {0x10889b0,0x10babc0,0x18ca565},
        {0x10889f0,0x10babf0,0x1526908},
        {0x1088a30,0x10bac20,0x152690c},
        {0x1088b20,0x10bac80,0x15268e8},
        {0x1088b60,0x10bacb0,0x15268ec},
        {0x1088bc0,0x10bace0,0x15268d2},
        {0x1088c00,0x10bad10,0x15268d3},
        {0x1088d60,0x10baea0,0x18ca566},
        {0x1088da0,0x10baed0,0x18ca567},
        {0x1088de0,0x10baf00,0x1526872},
        {0x1088e20,0x10baf30,0x1526873},
        {0x1088e60,0x10baf60,0x18ca56c},
        {0x1088ea0,0x10baf90,0x15268b0},
        {0x1088ee0,0x10bafc0,0x15268b1},
        {0x1088f20,0x10baff0,0x15268b2},
        {0x1088f60,0x10bb020,0x15268b3},
        {0x1088fa0,0x10bb050,0x15268b4},
        {0x1088fe0,0x10bb080,0x18ca56d},
        {0x1089020,0x10bb0b0,0x18ca56e},
        {0x1089060,0x10bb0e0,0x18ca56f},
        {0x10890a0,0x10bb110,0x15268b5},
        {0x10890e0,0x10bb140,0x15268b6},
        {0x1089120,0x10bb170,0x15268b7},
        {0x1089160,0x10bb1a0,0x18ca570},
        {0x10891a0,0x10bb1d0,0x18ca571},
        {0x10891e0,0x10bb200,0x18ca572},
        {0x1089220,0x10bb230,0x18ca573},
        {0x1089260,0x10bb260,0x18ca574},
        {0x10892a0,0x10bb290,0x15268b8},
        {0x10892e0,0x10bb2c0,0x15268b9},
        {0x1089320,0x10bb2f0,0x18ca578},
        {0x1089360,0x10bb320,0x15268ba},
        {0x10893a0,0x10bb350,0x15268bb},
        {0x10893e0,0x10bb380,0x15268bc},
        {0x1089420,0x10bb3b0,0x15268c0},
        {0x1089460,0x10bb3e0,0x15268c4},
        {0x10894a0,0x10bb410,0x15268c8},
        {0x10894e0,0x10bb440,0x15268cc},
        {0x1089520,0x10bb470,0x15268d0},
        {0x1089560,0x10bb4a0,0x18ca57c},
        {0x10895c0,0x10bb4d0,0x18ed498},
        {0x1089600,0x10bb500,0x18ca57d},
        {0x1089640,0x10bb530,0x15268d1},
        {0x1089680,0x10bb560,0x18ca57e},
        {0x10896c0,0x10bb590,0x18ca57f},
        {0x1089700,0x10bb5c0,0x18ca580},
        {0x1089740,0x10bb5f0,0x18ca581},
        {0x1089780,0x10bb620,0x18ca582},
        {0x10897c0,0x10bb650,0x15268d4},
        {0x1089800,0x10bb680,0x15268d8},
        {0x1089840,0x10bb6b0,0x18ca583},
        {0x1089880,0x10bb6e0,0x18ca590},
        {0x10898c0,0x10bb710,0x18ca591},
        {0x1089900,0x10bb740,0x15268dc},
        {0x1089940,0x10bb770,0x18ca592},
        {0x1089980,0x10bb7a0,0x18ca593},
        {0x1089ac0,0x10bb8d0,0x15268e0},
        {0x1089b10,0x10bb920,0x1526884},
        {0x1089b50,0x10bb950,0x1526888},
        {0x1089b90,0x10bb980,0x152688c},
        {0x1089bd0,0x10bb9b0,0x1526890},
        {0x1089c10,0x10bb9e0,0x1526894},
        {0x1089c50,0x10bba10,0x1526898},
        {0x1089c90,0x10bba40,0x1526871},
        {0x1089cd0,0x10bba70,0x18ca5b5},
        {0x1089d10,0x10bbaa0,0x18ca5c4},
        {0x1089d70,0x10bbb00,0x152a404},
        {0x1089ef0,0x10bbc20,0x152689c},
        {0x1089f30,0x10bbc50,0x18ca5cb},
        {0x1089ff0,0x10bbd20,0x152686c},
        {0x108a030,0x10bbd50,0x1526870},
    };
    Original() {
        console32::SetupCommands();
        HookJump(0xf05a6b,reinterpret_cast<void*>(&_stricmp));
        // The adjacent unused globals are masked in place from their
        // image defaults. Their sole exit handler sees a null object.
        constexpr Value words[]{0x18ed47c,0x18ed484,0x18ed48c,0x1529f0c,0x1529f14,0x1529f1c};
        auto check=[](const Value* p) {
            for (Value i=0;i<6;++i)
                if (*reinterpret_cast<const Value*>(p[i])!=(i==3?0x1000000u:0u)) std::abort();
        };
        check(words);
        for (Value init:{0x1088a90,0x1088ac0,0x1088ae0,0x1088af0,0x1088b00,0x1088b10}) Call(init);
        check(words);
        Call(0x10bac60);
        check(words);
        Call(0x1089d50);
        unsigned i=0;
        for (auto row:commands) {
            Call(row.init);
            auto* command=console32::FindCommand(variables[i++].name);
            if (!command || command->value!=row.address) std::abort();
        }
    }
    ~Original() {
        for (auto n=sizeof commands/sizeof *commands;n;--n) {
            Call(commands[n-1].cleanup);
            if (console32::FindCommand(variables[n-1].name)) std::abort();
        }
        Call(0x10bbad0);
        console32::FinishCommands();
    }
    void Configure(Value count,const char** args) {
        *reinterpret_cast<Value*>(0x16875a0)=count;
        *reinterpret_cast<Value*>(0x16875a4)=P(args);
        Call(0x10895a0);
        *reinterpret_cast<Value*>(0x16875a0)=0;
        *reinterpret_cast<Value*>(0x16875a4)=0;
    }
    void Describe(const char* key) {
        auto* cmd=console32::FindCommand(key);
        std::printf("%s %s\n",cmd->name,cmd->help);
    }
    void Execute(const char* text) { console32::ExecuteCommand(text); }
    void Report() {
        unsigned i=0;
        for (auto row:commands) {
            auto type=variables[i++].type;
            if (type==Variable::Text) {
                auto* p=reinterpret_cast<const Value*>(row.address);
                std::printf(" %s",p[6]<16?reinterpret_cast<const char*>(p+1):reinterpret_cast<const char*>(p[1]));
                continue;
            }
            Value bits=type==Variable::Boolean ?
                *reinterpret_cast<std::uint8_t*>(row.address):*reinterpret_cast<Value*>(row.address);
            std::printf(" %x",bits);
        }
        std::puts("");
    }
};
} // namespace scenevars
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return scenevars::Run<scenevars::Original>(argc,argv);
}
