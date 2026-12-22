#include "frontend_scene.h"
#include "../commandcost_fixture.h"

namespace commandcost {
using bvser32::Word;
using frontend32::Byte;
static stats32::Text& Value(frontend32::Control& c) {
    return *reinterpret_cast<stats32::Text*>(c.data+0x7c/4);
}
static void __stdcall Assign(frontend32::Control* c,stats32::Text* text,U,U) {
    auto& t=Value(*c);
    stats32::Take(t);
    stats32::Init(t,text->c_str());
}
static U __fastcall ColorLookup(const char* key) { return Shortage(key); }
static U Bits(float f) { U u;std::memcpy(&u,&f,4);return u; }

struct Player {
    frontend32::Control e[7];
    frontend32::Scene panel;
    U view[320]{},army[168]{},armies[2]{};
    Player() {
        bvser32::Redirect();
        HookJump(0xb1b3d0,reinterpret_cast<void*>(Assign));
        HookJump(0xb27c40,reinterpret_cast<void*>(ColorLookup));
        for (U i=0;i<7;++i) {
            auto& c=e[i];
            c.Init(names[i]);
            c.Flag(0x78)=1;
            c.data[0xe8/4]=0xf0u+i;
            stats32::Init(Value(c),std::to_string(i).c_str());
            Word(i<3?0x18f33e0+4*i:0x18f36f4+4*(i-3))=c.Address();
        }
        view[0x408/4]=P(armies);
        view[0x40c/4]=P(armies+2);
        armies[1]=P(army);
    }
    ~Player() { for (auto& c:e) stats32::Take(Value(c)); }
    void Update(const Frame& f) {
        Word(0x18f33d0)=f.gate==1?0:panel.Address();
        panel.Visible()=f.gate!=2;
        Word(0x18ca63c)=f.gate==3?0:P(view);
        Byte(0x18ca540)=f.gate==4;
        e[0].Flag(0x78)=f.gate!=5;
        view[0x4c0/4]=f.gate==6?~0u:f.gate==7?0:1;
        army[0x98/4]=Bits(f.availableEnergy);
        army[0x9c/4]=Bits(f.availableMass);
        for (int k=1;k<3;++k) {
            auto& t=Value(e[k]);
            stats32::Take(t);
            stats32::Init(t,k==1?f.mass:f.energy);
        }
        for (int i=0;i<4;++i) {
            Word(0x18f3704+4*i)=U(f.counts[i]);
            Byte(0x18f3714+i)=bool(f.flags&(1u<<i));
        }
        Call(0xbc3ed0);
    }
    U Color(int i) { return e[i].data[0xe8/4]; }
    bool Visible(int i) { return e[i].Flag(0x78); }
    std::string Text(int i) { return Value(e[i]).c_str(); }
};
} // namespace commandcost
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return commandcost::Run<commandcost::Player>(argc>1?std::atoi(argv[1]):4096);
}
