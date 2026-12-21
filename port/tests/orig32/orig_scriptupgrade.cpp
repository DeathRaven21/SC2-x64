#include "fresh_script.h"
#include "../scriptupgrade_fixture.h"

namespace scriptupgrade {
static void Play(U sim,const Trial& t) {
    U rules=Word(sim+0x8cc),armies=Word(sim+0x938),units[slots]{};
    for (U j=0;j<slots;++j) {
        spawn32::Creation spec{};
        spec.army=Word(armies);
        spec.bp=Call(0x5b6f60,{0,rules},{t.Blueprint(j)});
        spec.pose[0]=1;spec.pose[4]=t.x+j*4;spec.pose[5]=t.spawnHeight;spec.pose[6]=t.z;
        spec.flag24=spec.flag25=spec.flag30=1;spec.mode=t.layer;
        units[j]=Call(0x87bd40,{0,0,0,0,P(&spec)},{1});
        Verify(units[j]);
    }
    U a=units[0],b=units[1];
    auto byte=[](U p)->unsigned char& { return *reinterpret_cast<unsigned char*>(p); };
    U army=Word(armies),pool=Call(0x80ee50,{0,army},{P("ArmyPool")});
    Verify(pool);
    if (t.n&128) {
        U group=Call(0x80edf0,{0,army},{P("Upgrade"),P("")});
        Call(0x8421d0,{0,0,0,0,0,1+t.n%3},{group,a});
    }
    Verify(Word(a+0x75c) && Word(b+0x75c));
    // Command records own their inline four-entry unit sets. No order is
    // installed in the simulation's command manager.
    U orders[6][0x170/4]{};
    for (U j=0;j<6;++j) {
        U cmd=P(orders[j]);
        Word(cmd+0x40)=300+j;
        Word(cmd+0x5c)=Word((j==2?units[3]:b)+0x19c);
        if (j==2 && Word(b+0x19c)==Word(cmd+0x5c)) Word(cmd+0x5c)=0;
        Word(cmd+0x98)=(j==1 || j==2)?29:2;
        Word(cmd+0xf8)=Word(cmd+0xfc)=cmd+0xf8;
        Word(cmd+0x100)=Word(cmd+0x104)=Word(cmd+0x10c)=cmd+0x110;
        Word(cmd+0x108)=cmd+0x120;
        U u=j==3 || j==5?b:a;
        if (j<4) Call(0x7fa930,{Word(u+0x75c)},{cmd});
        else if (U builder=Word(u+0x85c)) Call(0x657d40,{0,builder},{cmd,~0u});
    }
    byte(Word(armies)+0x140)=t.Visible();
    byte(a+0x368)=bool(t.n&1);
    byte(b+0x368)=bool(t.n&2);
    byte(b+0x369)=byte(b+0x18e)=0;
    Word(a+0x94)=Bits(t.Health());
    Word(b+0x98)=Bits(t.Maximum());
    for (U j=0;j<slots;++j) {
        Word(a+(j<3 ? 0x7a4:0x7e4)+4*(j%3))=Bits(t.Position(j));
        if (t.Guard(j)<slots) Call(0x799cb0,{},{units[j],units[t.Guard(j)]});
        if (t.Escort(j)<slots) Call(0x799d70,{0,0,0,0,units[t.Escort(j)]},{units[j]});
    }
    auto index=[&](U ref) {
        for (U i=0;i<slots;++i) if (ref==units[i]+4) return i+1;
        return U(0);
    };
    for (unsigned k=0;k<2;++k) {
        Run(notify);
        Show(byte(b+0x368));Show(byte(b+0x369));Show(byte(b+0x18e));
        Show(Word(b+0x94));
        for (U j=0;j<slots;++j) Show(Word(b+(j<3 ? 0x7a4:0x7e4)+4*(j%3)));
        for (U u:units) {
            Show(index(Word(u+0x79c)));
            Show(index(Word(u+0x7dc)));
            Show((Word(u+0x7bc)-Word(u+0x7b8))/4);
            Show((Word(u+0x7fc)-Word(u+0x7f8))/4);
        }
        auto ordersOf=[](U p) {
            U first=Word(p+4),end=Word(p+8);
            Show((end-first)/8);
            for (U it=first;it<end;it+=8) Show(Word(Word(it)-4+0x40));
        };
        for (U u:{a,b}) {
            U squad=0;
            U found=Call(0x80eec0,{0,army},{u,P(&squad)});
            Show(!found?0:found==pool?1:2);Show(squad);
            ordersOf(Word(u+0x75c)+0xc);
            U builder=Word(u+0x85c);
            Show(bool(builder));
            if (builder) ordersOf(builder+0x60);
        }
        U first=Word(sim+0xa2c),end=Word(sim+0xa30);
        Show((end-first)/8);
        for (U p=first;p<end;p+=4) Show(Word(p));
    }
    for (U u:{a,b}) {
        Call(0x7fafc0,{},{Word(u+0x75c)});
        if (U builder=Word(u+0x85c)) Call(0x657e00,{0,builder});
    }
    for (auto& cmd:orders) Verify(!cmd[1] && cmd[0x100/4]==cmd[0x104/4]);
    for (U u:units) { Call(0x799cb0,{},{u,0});Call(0x799d70,{},{u}); }
}
} // namespace scriptupgrade

int main(int argc,char** argv) {
    return freshscript::Cases<scriptupgrade::Trial>(argc,argv,{0x107ba00},scriptupgrade::Play);
}
