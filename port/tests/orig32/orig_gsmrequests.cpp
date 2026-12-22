#include "gsm_game.h"
#include "gsm_peers.h"
#include "../gsmrequests_fixture.h"
#include <windows.h>

namespace gsmrequests {
using bvser32::Word;
static Byte& B(U at) { return *reinterpret_cast<Byte*>(at); }
static U current;
static void __thiscall Send(void* self,U msg) {
    Sent(Word(P(self)+4),reinterpret_cast<const Byte*>(Word(msg)),Word(msg+4)-Word(msg));
}
static void __cdecl Handler(U player,U channel,U text) {
    Chat(Word(player+16),channel&255,reinterpret_cast<const char*>(text));
    if (text) Call(0xefe003,{},{text});
}
static void __cdecl OnRemoval(U p,U reason) { Removed(Word(p+16),reason,B(p+42)); }
static void Display() {
    std::printf(" count%u",B(current+0x3d));
    U head=Word(current+0x34);
    for (U it=Word(head);it!=head;Call(0xa7c7d0,{0,0,P(&it)}))
        ShowSlot(B(it+12),Word(it+32),B(it+56));
}
static U __cdecl Publish() {
    std::printf(" publish");
    Display();
    return 0;
}
struct Original {
    gsmpeers::Tree recipients;
    U vtable[5]{},peers[3][2]{};
    explicit Original(Trial t) {
        gsmgame::Record game;
        Word(P(&game)+0x28)=t.Mask();
        B(P(&game)+0x25)=Byte(t.i%5);
        for (U n=0;n<3;++n) {
            gsmgame::PlayerPair pair{t.Slot(n),{}};
            U p=P(&pair.data);
            Word(p+16)=t.Id(n);
            B(p+40)=t.Slot(n);
            B(p+42)=n!=1;
            B(p+43)=t.i%3==0;
            U result[2]{};
            Check(Call(0xadd560,{P(&game)+0x18,0,0,0,P(result)},{P(&pair)})==P(result));
        }
        U id=t.Id(t.Local());
        current=Call(0xad5420,{},{P(&game),id});
        Check(current);
        if (t.Guest()) {
            gsmplayer::Record player;
            Word(P(&player)+16)=id;
            Check(Call(0xad5d30,{0,current},{P(&game),P(&player)})&255);
        }
        vtable[4]=P(reinterpret_cast<void*>(Send));
        for (U j=0;j<t.Count();++j) {
            peers[j][0]=P(vtable);
            peers[j][1]=j;
            recipients.Add(j+33).value=P(peers[j]);
        }
        Word(0x18f20e8)=t.Host();
        Word(0x18f20ac)=P(&recipients.nil);
        Word(0x18f20b0)=recipients.used;
        for (U j=0;j<t.Listeners();++j)
            Check(Call(0xad4eb0,{0,current},{4,P(reinterpret_cast<void*>(OnRemoval))})&255);
        for (U j=0;j<t.Listeners();++j)
            Check(Call(0xad4eb0,{0,current},{8,P(reinterpret_cast<void*>(Handler))})&255);
    }
    ~Original() {
        Word(0x18f20ac)=Word(0x18f20b0)=0;
        Call(bvser32::Slot(current,2),{0,current},{1});
    }
    U Player() { return Call(0xad81d0,{0,0,0,0,0,current}); }
    void ChatLine(Trial t) {
        auto length=U(std::strlen(t.Text()));
        U text=Call(0xefe00e,{},{length+1});
        std::memcpy(reinterpret_cast<void*>(text),t.Text(),length+1);
        Call(0xadb660,{0,current},{Player(),t.Channel(),text});
    }
    bool Step(Trial t,U j,U& reason) {
        U p=Player();
        switch (j) {
        case 0:return Call(0xad68c0,{0,current},{P(&reason)})&255;
        case 1:return Call(0xad64c0,{0,current},{t.Target(),P(&reason)})&255;
        case 2:return Call(0xad8e70,{},{current,p,t.Target(),P(&reason)})&255;
        case 3: {
            gsmplayer::Record missing;
            return Call(0xad8e70,{},{current,P(&missing),t.RejectTarget(),P(&reason)})&255;
        }
        case 4:return Call(0xaeb740,{},{p,t.Target()})&255;
        case 5:return Call(0xaeb8b0,{},{p})&255;
        // Exercise the move routine with a valid record, never the sentinel.
        default:return Call(0xad8fc0,{},{current,p-16,t.Target()})&255;
        }
    }
    bool Remove(Trial t,U n,U& reason) {
        gsmplayer::Record request;
        U p=P(&request);
        Word(p+16)=t.Id(n);
        B(p+40)=n==t.Local()?t.Target():t.Slot(n);
        B(p+42)=n==1;
        return Call(0xadb3b0,{0,current},{p,P(&reason)})&255;
    }
    void Show() { Display(); }
};
} // namespace gsmrequests
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    HookJump(0xaee4c0,reinterpret_cast<void*>(gsmrequests::Publish));
    return gsmrequests::Run<gsmrequests::Original>(argc,argv);
}
