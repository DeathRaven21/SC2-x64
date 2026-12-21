#include "bvser.h"
#include "console.h"
#include "classic_locale.h"
#include "../lightparticle_fixture.h"

namespace lightparticle {
using bvser32::Word;
struct Driver {
    U sim[0xb70/4]{},manager[2]{0x136ffa4,P(sim)};
    static U Command() {
        console32::TempText text(name);
        return Call(0x861f70,{},{P(&text)});
    }
    static void Setup() {
        static U stats[16]{};
        Call(0x1068d70);
        Word(0x18f8ebc)=P(stats);
        U base=0;
        Call(0x74e170,{0,P(&base)});
        Require(base==0x136ff5c && Word(base)==0x74e180);
        Require(Call(Word(base),{0,P(&base)},{0})==P(&base));
        console32::SetupCommands();
        Call(0x10777b0);
        Call(0x10777e0);
        auto* alias=console32::FindCommand(name);
        U command=Command();
        Require(alias && command && Word(command+12)==0x74edb0);
        std::printf("%s %s %u\n",alias->name,alias->help,Word(command+8)&255);
    }
    static void Finish() {
        Call(0x10ac340);
        Call(0x10ac2e0);
        console32::FinishCommands();
    }
    Driver() { sim[0x8c8/4]=P(manager); }
    ~Driver() { if (sim[0x9e8/4]) Call(0x429250,{0,sim[0x9e8/4]}); }
    void Direct(const float* p,const char* texture,const char* ramp,float size,float lifetime,int army) {
        console32::TempText first(texture),second(ramp);
        Call(0x74e530,{0,P(manager)},{Bits(p[0]),Bits(p[1]),Bits(p[2]),P(&first),P(&second),
                                    Bits(size),Bits(lifetime),U(army)});
    }
    void Execute(const std::vector<const char*>& args,const float* p) {
        console32::TempArgs words;
        for (auto* s:args) words.Push(s);
        Call(Word(Command()+12),{},{P(sim),P(&words),P(p),0,0});
    }
    void Count() {
        U list=sim[0x9e4/4];
        std::printf(" %d",list?int((Word(list+8)-Word(list+4))/0x90):-1);
    }
    void Show() {
        U list=sim[0x9e4/4];
        if (!list) return;
        for (U p=Word(list+4);p!=Word(list+8);p+=0x90) {
            std::printf(" ");
            // Neither 0x73cfc0 nor 0x74e530 writes the stack word at +0x40.
            for (U i=0;i<28;++i) if (i!=16) Emit(Word(p+4*i));
            for (U i=28;i<31;++i) {
                U t=Word(p+4*i);
                Texture(t?Word(t+4):0,t?reinterpret_cast<stats32::Text*>(t+8)->c_str():"");
            }
            for (U i=31;i<35;++i) Emit(Word(p+4*i));
            Emit(Word(p+0x8c)&65535);
        }
    }
};
} // namespace lightparticle
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return lightparticle::Cases<lightparticle::Driver>(argc,argv);
}
