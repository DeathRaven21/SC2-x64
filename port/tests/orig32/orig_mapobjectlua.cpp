#include "fresh_script.h"
#include "../mapobjectlua_fixture.h"

namespace mapobjectlua {
static const char* Text(U p) { return reinterpret_cast<stats32::Text*>(p)->c_str(); }
static void Play(U sim,const Trial& d) {
    Word(sim+0x920)=d.id*5;
    Run(d.probe);
    U db=Word(sim+0x9cc);
    for (U i=0;i<2;++i) {
        auto p=Call(0x76ce10,{0,0,0,0,db},{0x2ff00000+i});
        Verify(p && Word(p)==0x137bf74 && !Word(p+0x1a8));
        Show(Word(p+0x19c)&255);
        for (U off=0x98;off<0xb4;off+=4) Show(Word(p+off));
    }
    auto resources=Word(sim+0x8d4);
    Verify(Word(resources+12)-Word(resources+8)==20);
    for (U i=0;i<5;++i) Show(Word(Word(resources+8)+i*4));
    U head=Word(sim+0x9ec)+0xcb8,count=0;
    for (auto node=Word(head+4);node!=head;node=Word(node+4)) {
        U item=node-0x34,p=item+0x3c;
        for (U i=0;i<9;++i) Show(Word(p+4*i));
        Name(Text(p+0x24));Name(Text(p+0x40));
        Show(Word(p+0x5c)&255);Show(Word(p+0x60));Show(Word(p+0x64));
        Name(Text(p+0x68));Show(Word(p+0x84));Show(Word(p+0x88));Show(Word(p+0x8c));
        Show(Word(item+0xcc));Show(Word(item+0xd0));
        ++count;
    }
    Verify(count==(d.id%3 ? 4u:6u));
}
} // namespace mapobjectlua

int main(int argc,char** argv) {
    return freshscript::Cases<mapobjectlua::Trial>(argc,argv,
        {0x10813b0,0x7561c0,0x106a9e0,0x5e9830,0x10778c0,0x809550,0x8098d0,0x751240,0x751800,0x10778f0,
         0x1081410},mapobjectlua::Play);
}
