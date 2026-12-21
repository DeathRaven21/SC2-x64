#include "aniresource.h"
#include "console.h"
#include "log_fixture.h"
#include "../scadump_fixture.h"

static bool ScriptLine(int,int category,const std::string& text,const std::vector<std::string>&,int) {
    scadump::Line(category,text);
    return false;
}

namespace scadump {
using namespace ani32;
struct Original {
    U sim[0xb70/4]{};
    U& Field(U offset) { return sim[offset/4]; }
    Original() {
        Setup();
        InitLog();
        console32::SetupCommands();
        Call(0xb7f3f0,{P(sim)+0x58});
        Field(0x954)=0xff;
        for (U f:{0x106a5e0,0x106a600,0x106a630,0x106a670,0xb661b0,0x5da590}) Call(f);
        Check(active && P(active)==Word(0x18ca4fc));
        Call(0x5da7e0,{0,P(active)});
        Call(0x1075a40);
        console32::TempText name("dumpSCAinfo");
        Check(Call(0x861f70,{},{P(&name)})==0x18db35c && Word(0x18db368)==0x71a420);
        L_attach(0);
    }
    ~Original() {
        L_detach(0);
        Call(0x10aa920);
        U a=P(active);
        Call(0x5da670,{a});
        Call(0xbbc8a0,{},{a});
        for (U f:{0x10a1cf0,0x10a1cc0,0x10a1c60}) Call(f);
        for (U off:{0x90c,0x9fc,0xaac}) if (Field(off)) Call(0xbbc8a0,{},{Field(off)});
        console32::FinishCommands();
    }
    void Direct(U count) {
        console32::TempArgs args;
        if (count) {
            // A one-element argument list still reads the second slot.
            // Keep a valid empty string in that slot for the probe.
            args.Push("DumpSCAInfo");
            args.Push("");
            --args.end;
        }
        Call(0x71a420,{},{P(sim),P(&args),0,0,0});
        if (count) ++args.end;
    }
    void Run(const char* command,bool enabled) {
        *reinterpret_cast<unsigned char*>(P(sim)+0x906)=enabled;
        Call(0x861fa0,{},{P(sim),P(command),0,0,0});
    }
    void Trace() {
        for (U p=Field(0xaac);p!=Field(0xab0);p+=sizeof(console32::Text)) {
            std::printf("M[%s]",reinterpret_cast<console32::Text*>(p)->c_str());
            Call(0x4034a0,{0,p});
        }
        Field(0xab0)=Field(0xaac);
    }
};
} // namespace scadump

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return scadump::Cases<scadump::Original>(argc,argv);
}
