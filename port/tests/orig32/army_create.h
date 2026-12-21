#pragma once
#include "brain_life.h"
#include "platoon.h"
#include "../armycreate_fixture.h"

namespace armycreate {
using bvser32::Word;
inline U paletteTable[5]{};
inline U __cdecl GetPalette() { return P(paletteTable); }
inline void Register() {
    brainlife32::Register();
    Call(0x1065f10);
    platoon32::Register();
    Call(0x107eb90);
    Require(Call(0x84a9a0)==0x1577dcc);
    Call(0x107ed30);
    HookJump(0x539a60,reinterpret_cast<void*>(GetPalette));
    HookJump(0xeff37c,reinterpret_cast<void*>(&std::atoi));
}
struct Rules {
    U* vt=methods;
    U methods[53]{},category[10]{},head[12]{},nodes[3][12]{},bp[2][24]{};
    U catalog[3]{0,P(head),0};
    U ability[0x380/4]{};
    static U __thiscall Find(Rules* self,const reftest::Text* id) {
        Require(std::string(reftest::Data(*id),id->size)=="power");return P(self->ability);
    }
    static U __thiscall Units(Rules* self) { return P(self->catalog); }
    static U __thiscall Lookup(Rules* self,const char*) { return P(self->category); }
    explicit Rules(U id) {
        methods[0x9c/4]=P(reinterpret_cast<void*>(Find));
        methods[0x28/4]=P(reinterpret_cast<void*>(Units));
        methods[0xc8/4]=P(reinterpret_cast<void*>(Lookup));
        category[0]=P(this);category[4]=category[7]=P(category+8);
        category[5]=category[4]+4;category[6]=category[4]+8;category[8]=0x8101;
        head[11]=0x101;
        head[0]=head[1]=head[2]=P(head);
        if (id%4==0) return;
        catalog[2]=3;
        head[0]=P(nodes[0]);head[1]=P(nodes[1]);head[2]=P(nodes[2]);
        bp[0][23]=id%8+23;bp[1][23]=id%8+3;
        for (U i=0;i<3;++i) {
            auto* row=nodes[i];
            row[0]=i==1 ? head[0]:P(head);
            row[1]=i==1 ? P(head):head[1];
            row[2]=i==1 ? head[2]:P(head);
            row[4]='a'+i;row[8]=1;row[9]=15;
            row[10]=i==1 ? 0:P(bp[i/2]);
            row[11]=i==1;
        }
    }
};
struct Launch {
    U data[8]{};
    explicit Launch(U mask) {
        data[2]=data[5]=P(data+6);
        data[3]=data[2]+4;data[4]=data[2]+8;data[6]=mask;
    }
};
struct World {
    script32::State vm;
    Rules rules;
    U simData[0xb70/4]{},sim=P(simData),stream[628]{},terrain[3]{};
    U map[0x1578/4]{P(terrain)},list[4]{},db[8]{};
    U setup[5]{},options[5]{};
    explicit World(const Sample& d):rules(d.id) {
        terrain[1]=d.width+1;terrain[2]=d.height+1;
        map[4]=d.width;map[5]=d.height;
        Word(sim+0x8cc)=P(&rules);Word(sim+0x8d0)=P(map);
        Word(sim+0x8dc)=P(vm.wrapper);Word(sim+0x924)=P(stream);
        Call(0x411580,{d.seed,0,P(stream)});
        Word(sim+0x938)=P(list);Word(sim+0x93c)=Word(sim+0x940)=P(list+4);
        db[6]=db[7]=P(db+6);Word(sim+0x9cc)=P(db);
        for (U off:{0x958,0x96c,0x980,0x994}) Call(0x408d00,{sim+off});
        blueprint32::Run(vm,std::string(palette)+"\ncolors={GameColors=GameColors}\n"+d.Init());
        blueprint32::Get(P(vm.wrapper),paletteTable,"colors");
        blueprint32::Get(P(vm.wrapper),setup,"setup");
        blueprint32::Get(P(vm.wrapper),options,"options");
    }
    ~World() {
        for (U off:{0x994,0x980,0x96c,0x958}) Call(0x408d40,{},{sim+off});
        blueprint32::Release(options);
        blueprint32::Release(setup);
        blueprint32::Release(paletteTable);
        Require(db[6]==P(db+6) && db[7]==P(db+6));
    }
    void Trace(U a) {
        Require(Word(a)==0x137c9bc && Word(a+0x268)==sim);
        for (U off:{0x26c,0x270,0x274,0x278,0x27c,0x2b4,0x2b8}) Require(Word(a+off));
        auto b=[](U addr) { return *reinterpret_cast<unsigned char*>(addr); };
        Show(Word(a+8));Name(platoon32::Text(a+12));Name(platoon32::Text(a+40));
        Show(b(a+68));Name(platoon32::Text(a+0x174));Show(Word(a+0x190));
        for (U off:{0x168,0x16c,0x170}) Show(Word(a+off));
        for (U off=0x88;off<0xdc;off+=4) Show(Word(a+off));
        Show(b(a+0xdc));Show(b(a+0x140));
        for (U off:{0x108,0x150,0x1a8,0x1d0}) Show(Word(Word(a+off)));
        for (U i=0;i<8;++i) {
            U g=Word(a+0x48+i*8);
            Require(g==Word(Word(a+0x270)+0x40+i*8));
            Show(g ? Word(g+32) : 0);
        }
        Show(Word(a+0x288));Show(Word(a+0x300));Show(Word(a+0x304));
        Show((Word(a+0x2f8)-Word(a+0x2f4))/40);
        Show(Word(a+0x308));Show(b(a+0x30c));
        for (U off=0x1ec;off<=0x210;off+=4) Show(Word(a+off));
        for (U off:{0x310,0x314,0x318}) Show(Word(a+off));
        Require(Word(a+0x2c4)-Word(a+0x2c0)==4);
        auto p=Word(Word(a+0x2c0));
        Name(platoon32::Text(p+0x68));Name(platoon32::Text(p+0xa0));
        Require(Call(0x842550,{0,p,0,0,0}));
        auto stat=Call(0x8223f0,{},{Word(a+0x2b4),P("Units_Active")});
        Require(stat);
        Show(Word(stat+0x90));Show(Word(stat+0x24));
        U first=Word(a+0x218);
        Show((Word(a+0x21c)-first)/60);
        if (first!=Word(a+0x21c)) {
            Require(Word(first+4)==P(rules.ability));
            Name(platoon32::Text(first+24));Show(Word(first+52));Show(Word(first+56));
        }
        Show(taskcounts32::Count(0x632a40));Show(taskcounts32::Count(0x8497c0));
        Show(vm.Top());
        std::putchar('\n');
    }
};
} // namespace armycreate
