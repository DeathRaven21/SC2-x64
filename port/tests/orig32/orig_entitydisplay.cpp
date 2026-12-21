#include "entity_spawn.h"
#include "../entitydisplay_fixture.h"

namespace entitydisplay {
using bvser32::Word;
struct Original {
    unit32::Entity base;
    unit32::Unit unit;
    U sim[0xb30/4]{},army[0x150/4]{},viewer[3]{0,0,1},sides[2]{P(army),P(viewer)};
    U shield[0x370/4]{0x138416c},blip[0x770/4]{0x136715c},perArmy[26]{},others[2][0x190/4]{};
    U source[3]{P(blip),P(others[0]),P(others[1])},bp[0x698/4]{},allied=2;
    U mesh[0x70/4]{},lods[2][14]{},sets[5][13]{};
    U entities[4]{base.Obj(),unit.Entity(),P(blip),P(shield)},head=P(sim)+0xae8;
    Original(Sample q) {
        Word(head)=Word(head+4)=head;
        Word(P(sim)+0x938)=P(sides);Word(P(sim)+0x93c)=P(sides+2);
        Word(P(sim)+0xb18)=q.focus;Word(P(sim)+0x9e0)=q.previous;
        U bits=P(army)+0xe8+32*q.alliance;Word(bits)=P(&allied);Word(bits+4)=P(&allied)+4;
        Word(unit.Obj()+0x19c)=P(bp);Word(P(bp)+0x694)=q.Flag(0);
        Word(unit.Obj()+0x990)=P(source);Word(unit.Obj()+0x994)=P(source+q.Blips());
        Word(P(blip)+0x75c)=P(perArmy);perArmy[0]=q.Flag(1);perArmy[13]=q.Flag(2);
        Word(P(shield)+0x2f8)=(q.Flag(3)?unit.Entity():base.Obj())+4;
        for (U e:entities) {
            Word(e+0x1a4)=P(sim);Word(e+0x1a8)=P(army);
            Word(e+0x60)=Word(e+0x64)=e+0x60;
            for (U j=0;j<4;++j) Word(e+0x238+4*j)=j==2?4:2;
        }
        if (q.Flag(4)) Word(base.Obj()+0x1a8)=0;
        Word(base.Obj()+0x180)=99;
        Word(base.Obj()+0x78)=q.Flag(5)?P(mesh):0;
        Word(P(mesh)+0x64)=P(lods);Word(P(mesh)+0x68)=P(lods+q.Lods());
        lods[0][11]=P(sets);lods[0][12]=P(sets+q.Sets());
        lods[1][11]=P(sets);lods[1][12]=P(sets+5);
        for (U i=0;i<5;++i) spawn32::SetText(P(sets[i]+1),names[i]);
    }
    ~Original() { for (auto& set:sets) Call(0x4034a0,{0,P(set+1)}); }
    void Set(U kind,U field,U mode) {
        U e=entities[kind];
        Call(0x75e4e0+field*0x50,{mode,e});
        Show(Word(e+0x148),Word(e+0x188)&255,Word(e+0x64)!=e+0x60);
        Check(Word(head+4)==entities[0]+0x60 && Word(head)==e+0x60);
        if (kind==3) Check(unit.Obj()+0x990==Call(0x67a750,{unit.Obj()}));
    }
    void Texture(const char* key) {
        U name[7]{};
        spawn32::SetText(P(name),key);
        auto ok=Call(0x75fb90,{},{base.Obj(),P(name)});
        std::printf(" %u:%u",ok&255,Word(base.Obj()+0x180));
        Call(0x4034a0,{0,P(name)});
    }
};
} // namespace entitydisplay
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return entitydisplay::Cases<entitydisplay::Original>(argc,argv);
}
