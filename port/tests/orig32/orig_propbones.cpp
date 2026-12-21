#include "fresh_model.h"
#include "../propbones_fixture.h"

namespace propbones {
static freshscript::Model* model;
static const Trial* sample;
static U db,created;
static int __cdecl AssignMesh(U) {
    auto p=Call(0x76ce10,{0,0,0,0,db},{0x2ff00000+created});
    Verify(p && Word(p)==0x137bf74);
    if (created++ ? sample->childMesh:sample->parentMesh) model->Install(p);
    return 0;
}

static void Play(U sim,const Trial& d) {
    using armycreate::Show;
    freshscript::Model m("/test/rock.scm");
    sample=&d;model=&m;created=0;db=Word(sim+0x9cc);
    U methods[5]{},L=State(attached);
    Call(0x500cb0,{0,0,0,0,attached},{0x1577d0c,P(methods)});
    blueprint32::Set(L,methods,"entity_methods");
    blueprint32::Release(methods);
    Call(0xecf870,{},{L,P("assign_mesh")});
    Call(0xecf5e0,{},{L,P(reinterpret_cast<void*>(AssignMesh)),0});
    Call(0x4709a0,{},{L,U(-10002)});
    U parent=Call(0x808920,{0,P("rock"),0,0,0,sim},{P(d.origin),mapcosts::Bits(1),1,0});
    Verify(parent && created==1);
    std::memcpy(reinterpret_cast<void*>(parent+0x7c),d.scale,sizeof d.scale);
    U link=parent+0x60;
    Word(Word(link)+4)=Word(link+4);
    Word(Word(link+4))=Word(link);
    Word(link)=Word(link+4)=link;
    auto top=Call(0x41f670,{},{L});
    Run(d.probe);
    Verify(Call(0x41f670,{},{L})==top && created==d.expected+2);
    Show(Word(sim+0xae4));
    Show(taskcounts32::Count(0x807da0));
    for (U i=0;i<created;++i) {
        auto p=Call(0x76ce10,{0,0,0,0,db},{0x2ff00000+i});
        Verify(p && Word(p)==0x137bf74);
        Show(Word(p+0x190));
        Show(Word(p+0x19c)&255);
        Show((Word(p+0x1a0)>>8)&255);
        Show(Word(p+0x60)!=p+0x60);
        floats::Print(*reinterpret_cast<U(*)[3]>(p+0x7c));
        for (U off:{0x98,0xb4,0x1ac}) floats::Print(*reinterpret_cast<U(*)[7]>(p+off));
        floats::Print(Word(p+0x1cc));
    }
    spatial32::List<U,20> parts;
    Call(0x80ab40,{P(&parts),P(parts.local)});
    Verify(parts.first==parts.local && parts.last==parts.first && parts.capacity==parts.local+20);
    U refs[42];
    for (U i=0;i<std::size(refs);++i)
        refs[i]=Call(0x76ce10,{0,0,0,0,db},{0x2ff00000+i%created});
    for (U n:{7,2,4,1,9,42}) {
        auto at=parts.first+(parts.last-parts.first)/2;
        Call(0x8091e0,{P(&parts)},{P(at),P(refs),P(refs+n)});
        Show(Call(0x8092f0,{0,P(&parts)}));
        Show(Call(0x809300,{0,P(&parts)}));
        for (U i=0;i<U(parts.last-parts.first);++i) {
            U slot=Call(0x80ab30,{P(&parts),0,i});
            Verify(slot==P(parts.first+i));
            Show(Word(Word(slot)+0x190));
        }
    }
    for (U reset:{0x80ab00,0x80ab50,0x80ab80}) {
        if (reset!=0x80ab00) Call(0x8091e0,{P(&parts)},{P(parts.first),P(refs),P(refs+42)});
        Call(reset,{0,0,0,0,P(&parts)});
        Call(reset,{0,0,0,0,P(&parts)});
        Verify(parts.first==parts.local && parts.last==parts.first && parts.capacity==parts.local+20);
    }
    model=nullptr;sample=nullptr;
}
} // namespace propbones

int main(int argc,char** argv) {
    return freshscript::Cases<propbones::Trial>(argc,argv,
        {0x10671c0,0x107d820,0x107d830,0x107d840,0x107d850,0x107d860},propbones::Play);
}
