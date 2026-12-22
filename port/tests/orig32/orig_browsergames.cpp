#include "gsm_game.h"
#include "../browsergames_fixture.h"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

namespace browsergames {
using bvser32::Word;
constexpr U owner=0x18f6158;
static U cleanup;
static U __cdecl Exit(U fn) { Check(fn==0x10c0850);cleanup=fn;return 0; }
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static Id Read(U p) { return Word(p)|(Id(Word(p+4))<<32); }
static U Table(bool second) { return second?0x18f63dc:0x18f63d0; }
struct Original {
    Original() {
        std::memset(reinterpret_cast<void*>(owner),0,0x2d4);
        Call(0x10931e0);
        Check(cleanup && !Word(owner) && !Word(owner+4) && !Word(owner+8) && !Word(owner+12));
        Check(Word(owner+0x28)==15 && !Word(owner+0x24) && Word(owner+0x44)==15 && !Word(owner+0x40));
        Check(!Word(owner+0x48) && !Word(owner+0x4c) && !Word(owner+0x54) && !Word(owner+0x58) &&
              !Word(owner+0x5c) && Word(owner+0x268)==~0u && !Byte(owner+0x26c) &&
              !Word(owner+0x270) && !Byte(owner+0x274) && !Word(owner+0x294) && !Word(owner+0x298) &&
              !Word(owner+0x2d0) && !Word(owner+0x2ac) && !Word(owner+0x2b0));
        for (U i=0;i<4;++i) Check(Byte(owner+0x290+i)==!i && !Word(owner+0x29c+4*i));
        for (U i=0;i<13;++i) {
            U row=owner+0x60+i*0x28;
            for (U j=0;j<9;++j) Check(!Word(row+4*j));
            Check(Word(row+0x24)==~0u);
        }
        Word(owner+0x5c)=trial%5-1;
    }
    ~Original() {
        if (trial&1) {
            U table=Table(false);
            Call(0xc52870,{table});
            Check(!Word(table+4) && !Word(table+8));
            Call(0xc534d0,{0,0,0,0,table});
            Check(Word(table+4) && !Word(table+8));
        }
        Call(cleanup);
        Check(!Word(0x18f63d4) && !Word(0x18f63e0) && !Word(0x18f6424));
        cleanup=0;
    }
    void Join(bool ok,U reason) { Call(0xc4e880,{},{ok,reason}); }
    void Receive(bool second,Id key,U seq) {
        gsmgame::Record game;
        gsmgame::Fill(P(&game),seq);
        Word(P(&game)+0x38)=U(key);
        Word(P(&game)+0x3c)=U(key>>32);
        Check(Call(second?0xc4e850:0xc4e840,{},{P(&game)})&255);
        U node=Find(second,key);
        Check(node!=Word(Table(second)+4) && Read(node+0x58)==key);
        gsmgame::Record copy(*reinterpret_cast<gsmgame::Record*>(node+0x20));
        Id id=gsmplayer::PlayerId(seq+56);
        std::memcpy(reinterpret_cast<void*>(P(&copy)+0x38),&id,sizeof id);
        gsmgame::Verify(P(&copy),seq);
    }
    U Find(bool second,Id key) {
        U out=0;
        Call(0xc529d0,{Table(second),0,0,0,0,P(&key)},{P(&out)});
        return out;
    }
    void Lookup(bool second,Id key) {
        U value=Call(0xc527a0,{0,0,0,0,0,P(&key)},{Table(second)});
        Check(value==Find(second,key)+0x18);
    }
    void Erase(bool second,U first,U last) {
        U begin=Find(second,Key(first)),end=last==25?Word(Table(second)+4):Find(second,Key(last)),next=0;
        Call(0xc53440,{0,0,0,0,Table(second)},{P(&next),begin,end});
        Check(next==end);
    }
    void Show(bool second) {
        U table=Table(second),end=0,node=0,count=0;
        Call(0xc528a0,{P(&node),table});
        Call(second?0xc528b0:0xc528c0,{P(&end),table});
        Check(end==Word(table+4) && node==Word(end));
        State(Call(0xc528d0,{table}),Byte(0x18f641c+second),Call(0xc4e680,{owner}),Word(owner+0x2ac),Word(owner+0x2b0));
        while (Call(0xc52a50,{P(&node),0,P(&end)})&255) {
            Check(++count<=Word(table+8));
            alignas(8) U copy[0x1f0/4]{};
            U pair=Call(0xc52a30,{P(&node)});
            Check(pair==node+0x10 && Call(0xc541c0,{},{P(copy)+0x10,pair})==P(copy)+0x10);
            U game=P(copy)+0x20;
            Value(Read(P(copy)+0x10),Read(P(copy)+0x18),Read(P(copy)+0x1e0),Read(game+0x38),
                  Byte(P(copy)+0x1d8),Byte(game+0x17c),Word(game+0x20),Word(game+0xcc),Word(game+0x98));
            Call(second?0xc536b0:0xc54520,{},{P(copy)});
            U previous=0,old=node;
            Call(0xc52a40,{0,0,P(&node),0,P(&previous)});
            Check(previous==old);
        }
        Check(count==Word(table+8));
    }
};
} // namespace browsergames
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    HookJump(0xefdfec,reinterpret_cast<void*>(browsergames::Exit));
    HookJump(0xb81330,reinterpret_cast<void*>(browsergames::Now));
    return browsergames::Run<browsergames::Original>(argc,argv);
}