#include "console.h"
#include "log_fixture.h"
#include "classic_locale.h"
#include "../simdiagnostic_fixture.h"

static bool ScriptLine(int,int level,const std::string& text,const std::vector<std::string>&,int) {
    std::printf("<%d:%s>",level,text.c_str());
    return false;
}
namespace simdiagnostic {
using console32::Text;
U& Word(U p) { return *reinterpret_cast<U*>(p); }
struct Original {
    U sim[0xb70/4]{};
    U& Field(U offset) { return sim[offset/4]; }
    static U Find(const char* name) {
        console32::TempText text(name);
        return Call(0x861f70,{},{P(&text)});
    }
    Original() {
        Call(0xb7f3f0,{P(sim)+0x58});
        Field(0x954)=0xff;
        for (U i=0;i<5;++i) Call(0x107f2f0+0x80*i);
        for (U i=0;i<6;++i) Call(0x107f560+0x70*i);
        U first=0,it=0;
        Call(0x863430,{P(&first),0x18f96a4});
        Call(0x863440,{P(&it)},{first});
        Check(it==Word(Word(0x18f96a8)) && Call(0x863450,{0x18f96a4})==11);
        U key=Call(0x863420,{it});
        Check(key==it+12 && Find(reinterpret_cast<Text*>(key)->c_str())==Word(key+28));
    }
    ~Original() {
        for (U p=Field(0x9fc);p!=Field(0xa00);p+=4)
            if (U v=Word(p)) Call(Word(Word(v)),{0,v},{1});
        for (U offset:{0x90c,0x9fc,0xaac}) if (Field(offset)) Call(0xbbc8a0,{},{Field(offset)});
        for (U i=6;i;--i) Call(0x10b1670+0x70*(i-1));
        for (U i=5;i;--i) Call(0x10b1410+0x70*(i-1));
        Check(!Word(0x18f96ac));
        Call(0x107f4f0);
        Check(Find("sim_TestVarStr")==0x18e4918);
        Call(0x862260);
        Check(!Find("sim_TestVarStr"));
        Call(0x10b1370);
    }
    void CheckCommand(U i) {
        constexpr U fn[]{0x8622a0,0x862790,0x862830,0x862840,0x862850,0x862860};
        U command=Find(names[i]);
        Check(command==0x18e496c+0x38*i && !(Word(command+8)&255) && Word(command+12)==fn[i]);
    }
    void Run(const char* command,bool cheats,Point p,const char* player,const char* army,U index,U count) {
        U data[17]{},selection[]{0,0,P(data),P(data+count),P(data+17)};
        struct Army { U base[2]{},index=0;Text army{},player{}; } a;
        a.index=index;
        stats32::Init(a.army,army);
        stats32::Init(a.player,player ? player:"");
        *reinterpret_cast<unsigned char*>(P(sim)+0x906)=cheats;
        // The intentional fault is never entered. Exercise its inner gate
        // separately with cheats disabled, before ordinary restricted dispatch.
        if (!cheats) Call(0x862860,{},{P(sim)});
        Call(0x861fa0,{},{P(sim),P(command),P(&p),player ? P(&a):0,P(selection)});
        Call(0x4034a0,{0,P(&a.player)});
        Call(0x4034a0,{0,P(&a.army)});
    }
    void Trace() {
        for (U p=Field(0xaac);p!=Field(0xab0);p+=sizeof(Text)) {
            Message(reinterpret_cast<Text*>(p)->c_str(),P(sim));
            Call(0x4034a0,{0,p});
        }
        Field(0xab0)=Field(0xaac);
        U digest[4]{};
        Call(0xb7fcd0,{0,0,0,0,P(sim)+0x58,P(digest)});
        floats::Print(digest);
    }
};
} // namespace simdiagnostic
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    InitLog();
    console32::SetupCommands();
    L_attach(0);
    L_open(0,"simulation");
    L_write(1,"diagnostic");
    L_close(0);
    auto result=simdiagnostic::Cases<simdiagnostic::Original>(argc>1?std::atoi(argv[1]):512);
    L_detach(0);
    console32::FinishCommands();
    return result;
}
