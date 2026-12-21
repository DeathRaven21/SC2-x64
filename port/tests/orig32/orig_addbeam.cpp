#include "bvser.h"
#include "console.h"
#include "classic_locale.h"
#include "../addbeam_fixture.h"

namespace addbeam {
using bvser32::Word;
struct Original {
    U methods[10]{},managers[2][2]{{P(methods),0},{P(methods),1}},sims[2][0xb70/4]{};
    U command;
    static U __thiscall Create(U self,const U* p) {
        auto& texture=*reinterpret_cast<const stats32::Text*>(p+12);
        Output(Word(self+4),p,texture.c_str(),p+19);
        return 0;
    }
    Original() {
        console32::SetupCommands();
        Call(0x1077240);
        Call(0x1077270);
        auto* alias=console32::FindCommand(name);
        console32::TempText text(name);
        command=Call(0x861f70,{},{P(&text)});
        Require(alias && command && Word(command+12)==0x738b90);
        std::printf("%s %s %u\n",alias->name,alias->help,Word(command+8)&255);
        methods[9]=P(reinterpret_cast<void*>(Create));
        for (U i=0;i<2;++i) sims[i][0x8c8/4]=P(managers[i]);

        // Exercise the three exceptional cleanup entries directly.
        U fields[27]{};
        Call(0x735b70,{P(fields)});
        const char* path="/textures/particles/beam_white_01.dds";
        Call(0x405770,{0,P(fields+12)},{P(path),U(std::strlen(path))});
        Require(fields[18]>=16);
        Call(0x739110,{0,0,0,0,P(fields)});
        Require(fields[18]==15 && !fields[17] && !(fields[13]&255));
        U head[2]{},node[2]{P(head),P(head)},stats[16]{};
        head[0]=head[1]=P(node);
        Word(0x18f8ea8)=P(stats);
        stats[9]=1;
        Call(0x7391a0,{P(node)});
        Call(0x7391c0);
        Require(head[0]==P(head) && head[1]==P(head) && node[0]==P(node) && node[1]==P(node));
        Require(!stats[9]);
        Word(0x18f8ea8)=0;
    }
    ~Original() {
        Call(0x10abb90);
        Call(0x10abb30);
        console32::FinishCommands();
    }
    void Execute(U i,const Args& args,const Vec& p) {
        console32::TempArgs words;
        for (auto* arg:args) words.Push(arg);
        Call(Word(command+12),{},{P(sims[i]),P(&words),P(&p),0,0});
    }
};
} // namespace addbeam

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return addbeam::Run<addbeam::Original>(argc,argv);
}
