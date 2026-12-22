#include "gsm_adapter.h"
#include "../gsmpeerstate_fixture.h"

namespace gsmpeerstate {
using namespace gsmadapter32;
static void __thiscall Send(void* peer,U msg) {
    std::printf(" to%u",Word(P(peer)+4));
    gsmreceive::Sent(reinterpret_cast<const char*>(Word(msg)),Word(msg+4)-Word(msg));
}
static U __thiscall Address(void*,U out) {
    std::memset(reinterpret_cast<void*>(out),0,28);
    Word(out+24)=15;
    return out;
}
static void __thiscall Disconnect(void* peer) { std::printf(" disconnect%u",Word(P(peer)+4)); }
static void __stdcall RemoveProvider(U) { std::printf(" provider"); }
static void __stdcall RemoveVoice(U id) { std::printf(" voice%u",id); }
static U __cdecl Publish() { std::printf(" publish");return 0; }
struct Original {
    Adapter adapter;
    U manager=0;
    U slots[9]{},peers[3][2]{};
    explicit Original(Trial t) {
        gsmgame::Record game;
        slots[4]=P(reinterpret_cast<void*>(Send));
        slots[6]=P(reinterpret_cast<void*>(Address));
        slots[7]=P(reinterpret_cast<void*>(Disconnect));
        U nodes[3]{};
        for (U n:{2,0,1}) {
            const U id=23+n;
            gsmgame::PlayerPair pair{n,{}};
            U data=P(&pair.data);
            Word(data+16)=id;
            B(data+40)=Byte(n);
            Word(data+36)=n+1;
            U result[2]{};
            Check(Call(0xadd560,{P(&game)+0x18,0,0,0,P(result)},{P(&pair)})==P(result));
            nodes[n]=result[0];
            peers[n][0]=P(slots);
            peers[n][1]=id;
            adapter.SetPeer(id,P(peers[n]));
        }
        // The standalone selection helper uses the same unsigned comparison
        // as the failed-connect handler, including its first-on-tie rule.
        for (U a:nodes) for (U b:nodes) {
            U chosen=0;
            Check(Call(0xae78c0,{P(&chosen)},{a,b})==P(&chosen));
            Check(chosen==(Word(a+32)>=Word(b+32)?a:b));
        }
        manager=Call(0xad5420,{},{P(&game),23});
        Check(manager);
        if (t.Attached()) Field(0x28)=manager;
        Field(0x88)=t.Host();
        U local=Call(0xaf0040,{0,0,0,0,link});
        Check(local==(t.Attached()?Call(0xad81d0,{0,0,0,0,0,manager}):link+0xd0));
        Check(Word(local+0x10)==(t.Attached()?23u:~0u));
    }
    ~Original() {
        Field(0x28)=0;
        Call(bvser32::Slot(manager,2),{0,manager},{1});
    }
    void Introduce(bool response) {
        Call(response?0xae9f50:0xae9e00,{0,link},{P(peers[1])});
    }
    void Failure(U id) { Call(0xae9a10,{},{id}); }
    void Announce() { Call(0xae9b90,{0,0,0,0,link}); }
    void Receive(U type,const void* data,U size) {
        gsmplayer::Message message(type,size);
        std::memcpy(message.start+3,data,size);
        adapter.Dispatch(message,P(peers[1]));
    }
    std::set<U> ReadRow(U id) {
        std::set<U> result;
        U head=Field(0x58);
        U it=Word(head+4);
        while (it!=head && Word(it+12)!=id) it=Word(it+(Word(it+12)<id?8:0));
        if (it!=head) {
            U nil=Word(it+20);
            for (U p=Word(nil);p!=nil;Call(0xaf4c60,{0,0,P(&p)})) {
                Check(B(p+16)==1);
                result.insert(Word(p+12));
            }
            Check(result.size()==Word(it+24));
        }
        return result;
    }
    void NetworkTest(const U* settings) {
        Call(0xaf0d20,{0,0,0,0,link},{settings[0],settings[1]});
    }
    void ShowSettings() { std::printf(" test%x.%u",Field(0x21c),Field(0x220)); }
    void ShowPeers() {
        U head=Field(0x4c);
        for (U it=Word(head);it!=head;Call(0xaf4c60,{0,0,P(&it)})) std::printf(" peer%u",Word(it+12));
    }
};
} // namespace gsmpeerstate
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    gsmadapter32::Prepare();
    HookJump(0xaee4c0,reinterpret_cast<void*>(gsmpeerstate::Publish));
    HookJump(0xb02a70,reinterpret_cast<void*>(gsmpeerstate::RemoveProvider));
    HookJump(0xa9af20,reinterpret_cast<void*>(gsmpeerstate::RemoveVoice));
    return gsmpeerstate::Run<gsmpeerstate::Original>(argc,argv);
}
