#include "bvser.h"
#include "console.h"
#include "classic_locale.h"
#include "../userframespeed_fixture.h"

namespace framespeed {
using bvser32::Word;
struct Player {
    U vt[12]{},driver=P(vt),clientV[15]{},client=P(clientV),view[0x494/4]{};
    static inline Player* self=nullptr;
    int speed=0;
    float skew=0;
    static U __thiscall Clients(U p) { Check(p==P(&self->driver));return P(&self->client); }
    static int __thiscall Speed(U p) { Check(p==P(&self->client));return self->speed; }
    static float __thiscall Skew(U p) { Check(p==P(&self->driver));return self->skew; }
    Player() {
        console32::SetupCommands();
        for (U entry:{0x108d150,0x108d190,0x108d5e0,0x108d8c0}) Call(entry);
        self=this;
        vt[3]=P(reinterpret_cast<void*>(Clients));
        vt[11]=P(reinterpret_cast<void*>(Skew));
        clientV[14]=P(reinterpret_cast<void*>(Speed));
    }
    ~Player() {
        Word(0x18f0698)=0;
        for (U entry:{0x10be220,0x10bdfa0,0x10bdf70}) Call(entry);
        for (auto* name:names) Check(!console32::FindCommand(name));
        console32::FinishCommands();
    }
    void Describe(const char* name) {
        auto* variable=console32::FindCommand(name);
        Check(variable!=nullptr);
        std::printf("%s [%s]\n",variable->name,variable->help);
    }
    void Settings() {
        std::printf("%08x %08x %d\n",Word(0x15265e8),Word(0x15265ec),int(Word(0x18ca636)&255));
    }
    void Set(const char* text) { console32::ExecuteCommand(text); }
    void Sample(Trial t) {
        Word(0x18f0698)=P(&driver);
        speed=t.Speed();
        skew=t.Skew();
        U rate=CallSSE(0xa82a90);
        skew=0;
        if (!t.Session()) Word(0x18f0698)=0;
        view[0x490/4]=t.Held();
        view[0x478/4]=t.Complete();
        view[0x47c/4]=Bits(t.Fraction());
        U normal=CallSSE(0xa82a90);
        U delay=CallSSE(0xa8cce0,{P(view)});
        std::printf("%08x %08x %08x\n",rate,normal,delay);
    }
};
} // namespace framespeed
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    bvser32::Redirect();
    return framespeed::Run<framespeed::Player>(argc,argv);
}
