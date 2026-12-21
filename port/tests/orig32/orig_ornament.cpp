#include "unit_runtime.h"
#include "../ornament_fixture.h"

namespace ornament {
using bvser32::Word;
struct Original {
    unit32::Entity e;
    U p=e.Obj(),sim[0xb70/4]{},head=P(sim)+0xae8,link=p+0x60,mesh=0;
    Original() {
        Word(p+0x1a4)=P(sim);
        Word(head)=Word(head+4)=head;
    }
    ~Original() { if (Word(p+0xfc)) Call(0xbbc8a0,{},{Word(p+0xfc)}); }
    void Axes(float y,float pitch,float r) {
        float m[9]{};
        Call(0x780320,{0,0,0,0,P(m)},{Bits(y),Bits(pitch),Bits(r)});
        floats::Print(m);
    }
    U Add(int bone,float scale,float extra,bool flag,bool valid) {
        return Call(0x75f360,{p,valid?P(&mesh):0},{U(bone),Bits(scale),Bits(extra),U(flag)});
    }
    bool Remove(U id) { return Call(0x75f440,{id,p})&255; }
    bool Offset(U id,float* v) { return Call(0x75f4e0,{P(v),p},{id})&255; }
    bool Rotate(U id,float* q) { return Call(0x75f580,{p,0,P(q)},{id})&255; }
    bool Transform(U id,float* t) { return Call(0x75f710,{id,p},{P(t)})&255; }
    bool ShowOne(U id) { return Call(0x75f830,{id,p})&255; }
    bool Hide(U id) { return Call(0x75f7c0,{id,p})&255; }
    void Set(U id,float value) { Call(0x75f8a0,{id,0,p},{Bits(value)}); }
    void Show() {
        Emit(Word(link)!=link);
        Verify(Word(link)==Word(link+4) && Word(Word(link))==link);
        Word(head)=Word(head+4)=head;
        Word(link)=Word(link+4)=link;
        U end=Word(p+0x100);
        Emit((end-Word(p+0xfc))/52);
        for (U it=Word(p+0xfc);it!=end;it+=52) {
            Verify(Word(it)==P(&mesh));
            floats::Print(*reinterpret_cast<float(*)[7]>(it+4));
            for (U k=32;k<48;k+=4) Emit(Word(it+k));
            Emit(Word(it+48)&255);Emit((Word(it+48)>>8)&255);
        }
    }
};
} // namespace ornament
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return ornament::Cases<ornament::Original>(argc,argv);
}
