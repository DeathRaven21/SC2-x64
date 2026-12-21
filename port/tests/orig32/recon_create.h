#pragma once
#include "entity_spawn.h"
#include "../reconcreate_fixture.h"

namespace reconcreate {
using bvser32::Word;
inline unsigned char& Byte(U address) { return *reinterpret_cast<unsigned char*>(address); }
inline U __stdcall ThreadId() { return 17; }
struct Original : spawn32::World {
    unit32::Unit unit;
    U u=unit.Obj(),unitbp[0x1000/4]{},bp=P(unitbp);
    U random[627]{},recon[2][0xfc/4]{},viewers[2][0x320/4]{};
    U count=0,created[32]{},sourceLinks[2]{},actor[4]{},refs[3][3]{};
    U sharedLight[3][15]{},proxy=sim+0xac8,pages[8][4]{},blocks[8]{};
    explicit Original(Case c) {
        Check(!vm.Run(script));
        for (U i=0;i<2;++i) {
            viewers[i][2]=i;
            armies[i]=P(viewers[i]);
            recon[i][12]=armies[i];recon[i][14]=sim;
        }
        for (U i=0;i<8;++i) blocks[i]=P(pages[i]);
        Word(proxy)=P(&proxy);Word(proxy+0x10)=P(blocks);Word(proxy+0x14)=8;
        Call(0x411510,{c.seed,0,P(random)});
        Word(sim+0x924)=P(random);
        Word(u+0x1b0)=armies[1];
        Word(u+0x1ac)=sim;
        Word(u+0x19c)=bp;
        Word(bp+0x710)=c.low;Word(bp+0x714)=c.high;
        Word(u+0x758)=c.mobile?u:0;
        Word(u+0x154)=c.layer;
        Word(u+0x80)=u;
        Byte(u+0x18d)=c.dead;
        for (auto& r:refs) r[1]=1;
        Word(u+0x78)=1;Word(u+0x7c)=P(refs[0]);
        if (c.animated) {
            actor[0]=3;actor[1]=P(refs[2]);actor[2]=2;actor[3]=P(refs[1]);
            Word(u+0x82c)=P(actor);
        }
        for (U address:{u+0xa0,u+0x1b4}) {
            Word(address)=Bits(1);Word(address+16)=Bits(12);Word(address+24)=Bits(19);
        }
        Word(u+0xd8)=Word(u+0x1d4)=Bits(1);
        Word(u+0x990)=Word(u+0x994)=Word(u+0x99c)=P(sourceLinks);
        Word(u+0x998)=P(sourceLinks+2);
        for (U i=0;i<c.lightCount;++i) {
            sharedLight[i][0]=55+i;sharedLight[i][1]=5+i;
            sharedLight[i][13]=0x1234;sharedLight[i][14]=i;
        }
        Word(u+0x284)=P(sharedLight);
        Word(u+0x288)=Word(u+0x28c)=P(sharedLight+c.lightCount);
    }
    void Shell() {
        U storage[0x768/4]{},b=P(storage);
        Check(Call(0x67b6f0,{},{b,sim})==b);
        Print(Word(b+0x190));Print(taskcounts32::Count(0x682610));
        Call(0x75dec0,{0,sim},{b,Allocate(0x30000000)});
        Call(0x67b610,{},{b});Print(taskcounts32::Count(0x682610));
    }
    U Acquire(U index,bool fake) {
        U request[]{u,U(fake),15};
        U b=Call(0x67d680,{},{P(recon[index]),P(request)});
        if (index==0) created[count++]=b;
        return b;
    }
    void Show(U b) {
        Check(Find(Word(b+0x190))==b && Word(b+0x2cc)==u+4);
        Check(Word(b+0x194)==bp && Word(b+0x1a8)==armies[1]);
        Print(Word(b+0x190));Print(Byte(b+0x1a0));Print(Byte(b+0x2d4));Print(Byte(b+0x2f0));
        Print(Word(b+0x70));Print(Word(b+0x78)==u);Print(Word(b+0x3e8));Print(Word(b+0x3f0));
        Print(Word(b+0x14c));
        for (U off:{0x2d8u,0x2dcu,0x2e0u,0xa8u,0xacu,0xb0u}) Print(Word(b+off));
        U info=Word(b+0x75c);
        Check(Word(b+0x760)==info+104);
        Print(Byte(info));Print(Byte(info+52));
        for (U l=Word(b+0x27c);l!=Word(b+0x280);l+=60) {
            Print(Word(l));Print(Word(l+4));Print(Word(l+52));Print(Word(l+56));
        }
    }
    void Remove(U b,U index) {
        Byte(Word(b+0x75c)+index*52)=0;
        Call(0x67c1c0,{0,0,0,0,0,b});
        Print(Byte(b+0x1a1));Print((Word(u+0x994)-Word(u+0x990))/4);Print(Word(proxy+28));
    }
    void Finish() {
        Print(taskcounts32::Count(0x682610));
        Print(random[624]);Print(random[626]&255);
        Print((Word(sim+0xa90)-Word(sim+0xa8c))/60);
        for (auto& r:refs) Print(r[1]);
        Check(!vm.Run("assert(calls==3)"));
        for (U b:created) if (b) Call(0x67b5f0,{0,b},{1});
        Word(proxy+28)=0;
        Print(taskcounts32::Count(0x682610));
        for (auto& r:refs) Print(r[1]);
        if (Word(u+0x990)!=P(sourceLinks)) Call(0xbbc8a0,{},{Word(u+0x990)});
        if (Word(sim+0xa8c)) Call(0xbbc8a0,{},{Word(sim+0xa8c)});
        Call(0x408ec0,{0,stage});
    }
};
} // namespace reconcreate
