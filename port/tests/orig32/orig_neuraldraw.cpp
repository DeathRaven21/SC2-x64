#include "neural.h"
#include "army_console.h"
#include "classic_locale.h"
#include "../neuraldraw_fixture.h"

namespace neuraldraw {
using bvser32::Word;
struct Original {
    U sim[0xb70/4]{},brain[0x100/4]{},s=P(sim),names=P(brain)+0x78;
    neural::Network networks[4];
    Original() { Call(0x634e00,{0,0,0,0,names}); }
    ~Original() {
        Call(0x634dd0,{names});
        Call(0xbbc8a0,{},{Word(names+4)});
        armyconsole32::FreeCanvas(s);
    }
    void Text(float x,float y,const std::string& name,int size,U color) {
        U q=Call(0x879430,{0,s});
        Call(0x6668c0,{0,0,P(name.c_str()),0,0,0,Bits(x)},{q,Bits(y),U(size),color});
    }
    void Add(U i,const std::string& name,const std::vector<float>& errors) {
        auto& net=networks[i];
        net.Init(10,2,2,U(errors.size()));
        Word(net.p+4)=s;
        Call(0x405770,{0,net.p+8},{P(name.c_str()),U(name.size())});
        for (U j=0;j<errors.size();++j) Word(Word(net.p+0x1d4)+4*j)=Bits(errors[j]);
        Word(Call(0x630c10,{0,net.p+8},{names}))=net.p;
    }
    void All() { Call(0x630460,{},{P(brain)}); }
    void Column(int i) { Call(0x668060,{0,0,0,0,0,networks[0].p},{U(i)}); }
    void Dump() {
        U q=Word(s+0x9bc),data=Word(q+0x34),end=Word(q+0x38);
        for (U p=data;p<end;p+=44) {
            auto* text=reinterpret_cast<const char*>(Word(p+32)<16?p+12:Word(p+12));
            Record(Word(p),Word(p+4),text,int(Word(p+36)),Word(p+40));
            Call(0x666970,{0,0,0,0,p});
            Check(Word(p+32)==15 && !Word(p+28) && !*reinterpret_cast<char*>(p+12));
        }
        Word(q+0x38)=data;
    }
};
} // namespace neuraldraw

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    bvser32::Redirect();
    return neuraldraw::Run<neuraldraw::Original>(argc,argv);
}