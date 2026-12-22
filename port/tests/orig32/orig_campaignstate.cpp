#include "console.h"
#include "script_state.h"
#include "sti_strings.h"
#include "../campaignstate_fixture.h"

namespace campaignstate {
using bvser32::Word;
constexpr U self=0x18f5a50;
static void __stdcall Select(U owner,U value) {
    Check(owner==self && Word(self+0x40)==value);
    std::printf(" %d",int(value));
}
static void __stdcall Difficulty(U owner) {
    Check(owner==self);
    std::printf(" d%d",int(Word(self+0x68)));
}
static void __stdcall DropTask(U task) { Check(task!=0); }
struct Original {
    script32::State vm;
    Original() {
        // Keep original Lua string interning for the campaign info table.
        console32::PrepareOutput();
        Call(0x417a30);
        Call(0x420030);
        HookJump(0xc2cbc0,reinterpret_cast<void*>(Select));
        HookJump(0xc30d10,reinterpret_cast<void*>(Difficulty));
        HookJump(0x475260,reinterpret_cast<void*>(Movie));
        HookJump(0x414d50,reinterpret_cast<void*>(DropTask));
        Call(0x1092ca0);
        auto* flag=console32::FindCommand(Name);
        Check(flag!=nullptr);
        std::printf("%s [%s]\n",flag->name,flag->help);
        Check(!vm.Run(info));
    }
    ~Original() {
        Call(0x10c0680);
        Check(!console32::FindCommand(Name));
        console32::FinishCommands();
    }
    void Begin(const char** args,U argc) {
        Word(0x16875a0)=argc;
        Word(0x16875a4)=P(args);
        Call(0x1092cd0);
        Call(0x1092cf0);
        Call(0x1092d00);
        Check(!Word(0x18f5acc));
        Word(0x16875a0)=Word(0x16875a4)=0;
        Check(!Word(self) && !Word(self+4) && !Word(self+0x40) && !Word(self+0x58));
        Check(!Word(self+0x64) && !Word(self+0x74) && !(Word(self+0x78)&65535));
        std::printf("%d %d",int(Word(0x18cad49)&255),int(Word(self+0x68)));
        for (auto* text:{"ui_CampaignUnlock true","ui_CampaignUnlock 0"}) {
            console32::ExecuteCommand(text);
            std::printf(" %d",int(Word(0x18cad49)&255));
        }
    }
    void Init(Trial t) {
        Call(0x405770,{0,self+8},{P(t.Faction()),U(std::strlen(t.Faction()))});
        for (const auto& name:t.Completed()) {
            reftest::Text key;
            key.assign(name.data(),name.size());
            U out[2]{};
            Call(0x7b04e0,{P(&key)},{self+0x5c,P(out)});
        }
        t.Sounds([](auto* key,auto* value) {
            sti32::strings::Insert(*reinterpret_cast<sti32::strings::RawMap*>(self+0x6c),{key,value},true);
        });
        Call(0x46f8c0,{},{vm.Get(),P("info")});
        Call(0x46f450,{0,self+0x44},{P(vm.wrapper),U(-1)});
        Call(0x426690,{},{vm.Get(),1});
        Word(self+0x68)=t.i%6;
        std::printf(" %d",int(Call(0xc30b40,{},{self})));
    }
    void Next() { Call(0xc2c560); }
    void Prev() { Call(0xc2c5a0); }
    void ForceIndex(int i) { Word(self+0x40)=U(i); }
    void Cycle() { Call(0xc30fb0); }
    const char* Sound(const char* name) {
        reftest::Text key;
        key.assign(name,std::strlen(name));
        return reinterpret_cast<const char*>(Call(0xc31010,{},{P(&key)}));
    }
    void Field(const char* key,bool controller) {
        Word(0x18ca540)=controller;
        U out[5]{};
        Check(Call(0xc2c350,{0,self},{P(out),P(key)})==P(out));
        const auto* name=out[1]?reinterpret_cast<const char*>(Call(0xecd2d0,{0,P(out)})):nullptr;
        std::printf(" [%s]",name?name:"<nil>");
        Call(0x422870,{0,P(out)});
    }
    void Preload() {
        Word(0x18f5a4c)=Call(0xefe00e,{},{8});
        Check((Call(0xc2c5e0)&255)==1);
        std::printf(" %d",Word(0x18f5a4c)!=0);
    }
    void Finish() {
        Call(0x10c06c0);
        Call(0x10c06a0);
        Word(0x18f5a4c)=0;
        Call(0x10c0690);
        Check(!vm.Top() && !Word(self+0x60) && !Word(self+0x70) && !Word(self+0x44));
    }
};
} // namespace campaignstate

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return campaignstate::Run<campaignstate::Original>(argc,argv);
}
