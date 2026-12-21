#include "console.h"
#include "classic_locale.h"
#include "bvser.h"
#include "../simconser_fixture.h"

namespace consolearchive {
using namespace bvser32;
using console32::TempText;
constexpr U vars[]={0x18e4828,0x18e4864,0x18e48a0,0x18e48dc,0x18e4918};
static U function[6]{};
static void __cdecl Unknown(const char* fmt,const char* name) {
    char text[128];
    std::snprintf(text,sizeof(text),fmt,name);
    Emit(std::string(text));
}

struct Original {
    U sim[0xac0/4]{};
    static void Register() {
        Redirect();
        HookJump(0xb7d2b0,reinterpret_cast<void*>(Unknown));
        for (U f:{0xb5e520,0xb5d550,0xb5e800,0xb5dbb0,0xb5ea60,
                  0x107f2f0,0x107f370,0x107f3f0,0x107f470,0x107f4f0}) Call(f);
        Call(0x861d70,{0,0,0,0,P(function)},{P("ArchiveFunc")});
        function[0]=0x13672bc;
    }
    static void Finish() {
        Call(0x861e90,{},{P(function)});
        for (U f:{0x10b15d0,0x10b1560,0x10b14f0,0x10b1480,0x10b1410}) Call(f);
    }
    ~Original() {
        U first=Word(P(sim)+0x9fc);
        for (U p=first;p!=Word(P(sim)+0xa00);p+=4)
            if (U slot=Word(p)) Call(Slot(slot,0),{0,slot},{1});
        if (first) Call(0xbbc8a0,{},{first});
    }
    U Set(U i,Sample s) {
        U slot=Call(0x87a370,{0,0,0,0,0,P(sim)},{vars[i]});
        U p=Call(Slot(slot,2),{0,slot});
        if (i==4) {
            auto text=s.Text();
            Call(0x405770,{0,p},{P(text.c_str()),U(text.size())});
        } else if (i==0 || i==2) *reinterpret_cast<unsigned char*>(p)=s.Word(i);
        else Word(p)=s.Word(i);
        return slot;
    }
    void Save(FILE* file,Sample s) {
        Writer a(file);
        s.Prefix([&](const char* text) {
            TempText value(text);
            Call(Slot(P(&a),2),{0,P(&a)},{P(&value)});
        });
        for (U i=5;i;--i) if (s.Present(i-1)) Set(i-1,s);
        Call(0x877b30,{0,0,0,0,0,P(&a)},{P(sim)});
    }
    void Load(FILE* file,Sample s) {
        U prior[5]{};
        for (U i=0;i<5;++i) if (s.Prior(i)) prior[i]=Set(i,{s.n+55});
        Reader a(file);
        Call(0x877ca0,{},{P(sim),P(&a)});
        U first=Word(P(sim)+0x9fc);
        for (U i=0;i<5;++i) {
            U slot=first?Word(first+4*i):0;
            if (prior[i]) Require(prior[i]==slot);
            Emit(slot!=0);
            if (!slot) continue;
            U p=Call(Slot(slot,2),{0,slot});
            if (i==4) Emit(std::string(reinterpret_cast<stats32::Text*>(p)->c_str()));
            else Emit(i==0 || i==2 ? Word(p)&255:Word(p));
        }
        // Direct original vector erase on a copy of this simulation's
        // borrowed pointers. Destruction still belongs to the original list.
        U slots[5]{};
        if (first) std::memcpy(slots,reinterpret_cast<void*>(first),sizeof(slots));
        U v[]{0,P(slots),P(slots)+sizeof(slots),P(slots)+sizeof(slots)};
        U start=s.n%6,stop=start+(s.n/6)%(6-start),result=0;
        auto p=P(slots)+4*start;
        Require(Call(0x883df0,{},{P(v),P(&result),p,P(slots)+4*stop})==P(&result));
        Require(result==p && v[2]==P(slots)+4*(5+start-stop));
        for (U i=0;i<5+start-stop;++i) {
            U index=i<start?i:i+stop-start;
            Require(slots[i]==(first?Word(first+4*index):0));
        }
    }
};
} // namespace consolearchive
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    console32::SetupCommands();
    int rc=consolearchive::Run<consolearchive::Original>(argc,argv);
    console32::FinishCommands();
    return rc;
}
