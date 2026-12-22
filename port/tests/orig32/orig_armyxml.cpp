#include "fresh_script.h"
#include "statvalues.h"
#include "../armyxml_fixture.h"

namespace armyxml {
static void OrderedKeys(const Trial& t) {
    U head=Call(0x829500),s[3]{0,head,0};
    Word(head)=Word(head+4)=Word(head+8)=head;
    *reinterpret_cast<unsigned char*>(head+17)=1;
    for (U i=0;i<25;++i) {
        U out[2]{},key=t.Key(i);
        Call(0x826430,{P(s)},{P(out),P(&key)});
        Show(Word(out[0]+12));Show(out[1]);
    }
    Verify(Call(0x8294e0,{Word(head+4)})==Word(head));
    Verify(Call(0x8296d0,{Word(head+4)})==Word(head+8));
    U it=Word(head);
    while (it!=head) {
        Show(Word(it+12));
        Call(0x828ba0,{0,0,P(&it)});
    }
    for (U i=0;i<s[2];++i) {
        Call(0x829570,{0,0,P(&it)});
        Show(Word(it+12));
    }
    U first=Word(head),last=Word(head+8),out=0;
    Call(0x828ba0,{0,0,P(&first)});
    Call(0x828970,{0,0,0,0,P(s),P(&out)},{first,last});
    Verify(out==last && s[2]==2);
    Show(Word(Word(head)+12));Show(Word(last+12));
    Call(0x825200,{P(s)});
    Verify(!s[1] && !s[2]);
}
static void Play(U sim,const Trial& t) {
    U armies=Word(sim+0x938),rules=Word(sim+0x8cc);
    stats32::Text prefix{};
    stats32::Init(prefix,t.prefix.c_str());
    for (U j=0;j<t.count;++j) {
        U stats=Word(Word(armies+4*j)+0x2b4);
        t.Fill(j,[&](const char* name,float v){
            Call(0x64e0f0,{0,stats,0,0,0,P(&v)},{P(name)});
        },[&](const char* name,U i,float v){
            U bp=Call(0x5b6f60,{0,rules},{i});
            Call(0x8223b0,{0,stats},{P(name),bp,Bits(v)});
        });
        stats32::Text out{};
        Verify(Call(0x8241c0,{},{stats,P(&out),P(&prefix)})==P(&out));
        Print(stats32::Take(out),Call(0x5b6f60,{0,rules},{0})<Call(0x5b6f60,{0,rules},{1}));
    }
    Call(0x4034a0,{0,P(&prefix)});
    OrderedKeys(t);
}
} // namespace armyxml

int main(int argc,char** argv) {
    return freshscript::Cases<armyxml::Trial>(argc,argv,{},armyxml::Play);
}
