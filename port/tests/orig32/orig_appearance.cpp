#include "fresh_model.h"
#include "../appearance_fixture.h"

namespace appearance {
static void Play(U sim,const Trial& d) {
    auto shape=bvser32::Lookup(0x1533710);
    Verify(shape && Call(bvser32::Slot(shape,8),{0,shape})==shape && Word(shape+0x70)-Word(shape+0x6c)==24);
    auto type=bvser32::Lookup(0x15341c0);
    Verify(type && Call(bvser32::Slot(type,8),{0,type})==type && Word(type+0x70)-Word(type+0x6c)==48);
    U entity[5]{};
    Call(0x500cb0,{0,0,0,0,attached},{0x1577d0c,P(entity)});
    blueprint32::Set(State(attached),entity,"entity_methods");
    blueprint32::Release(entity);
    U rules=Word(sim+0x8cc),army=Word(Word(sim+0x938));
    auto factory=Call(0x5b6f60,{0,rules},{0});
    Verify(factory);
    spawn32::Creation data{};
    data.army=army;data.bp=factory;
    data.pose[0]=1;data.pose[4]=d.x;data.pose[5]=d.spawnHeight;data.pose[6]=d.z;
    data.flag24=1;data.flag25=1;data.mode=d.layer;data.flag30=1;
    auto builder=Call(0x87bd40,{0,0,0,0,P(&data)},{1});
    Verify(builder);
    Run(d.prepare);
    auto prop=Call(0x76ce10,{0,0,0,0,Word(sim+0x9cc)},{0x2ff00000});
    Verify(prop && Word(prop)==0x137bf74);
    freshscript::Model mesh(builder,d.name);
    if (d.Match()) mesh.Install(prop);
    Run(d.probe);
    using armycreate::Show;
    U L=State(attached);
    for (auto* key:{"boneX","boneY","boneZ"}) {
        Call(0x46f8c0,{},{L,P(key)});
        Show(Word(Word(L+0x20)-4));
        Call(0x426690,{},{L,1});
    }
    U col=Word(prop+0x1d4);
    Show(bool(col));
    if (col) {
        for (U i=0;i<6;++i) Show(Word(prop+0x24c+4*i));
        U size=Word(col)==0x134c5ec?18:7;
        for (U i=1;i<=size;++i) Show(Word(col+4*i));
    }
    Show(Word(prop+0x1d8));
    Show(bool(Word(prop+0x70)));
    Show((Word(prop+0x188)>>16)&255);
    Show((Word(prop+0x184)>>16)&255);
    int n=int(Call(0x75e760,{0,builder+8}));
    for (int index:{-1,0,n-1,n}) {
        auto* name=reinterpret_cast<const char*>(Call(0x75e790,{builder+8,U(index)}));
        std::printf("[%s]",name ? name:"-");
    }
    U dirty=prop+0x60;
    Word(Word(dirty)+4)=Word(dirty+4);
    Word(Word(dirty+4))=Word(dirty);
    Word(dirty)=Word(dirty+4)=dirty;
    Run(d.visibility);
    Show((Word(prop+0x188)>>8)&255);
    Show(Word(dirty)!=dirty);
    U pose=Word(prop+0x2ac);
    Show((Word(sim+0xa40)-Word(sim+0xa3c))/12);
    if (pose) {
        Verify(Word(Word(sim+0xa40)-8)==pose);
        Show(Word(Word(sim+0xa40)-12));
        Show(pose==Word(Word(builder+0x82c)));
        for (U j=0;j<7;++j) Show(Word(pose+0xc+j*4));
        Show(Word(pose+0x80));
    }
}
} // namespace appearance

int main(int argc,char** argv) {
    appearance::Input(argc,argv);
    return freshscript::Cases<appearance::Trial>(argc,argv,
        {0x5046e0,0x1066630,0x1067b10,
         0x7d7400,0x7d7540,0x7d7680,0x7cda90,0x809aa0,
         0x7737f0,0x77b110,0x77a250,0x10787f0,0x7739a0,0x10784d0,0x10784e0,0x10784f0,0x7782e0,0x778430,0x778560,0x779d70,0x10787b0,0x77c1f0,0x1080390},appearance::Play);
}
