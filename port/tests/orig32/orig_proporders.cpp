#include "local_client.h"
#include "../proporders_fixture.h"

namespace propcreate {
struct Client : LocalClient {
    using LocalClient::LocalClient;
    void Allow(bool enabled) { *reinterpret_cast<unsigned char*>(sim+0x906)=enabled; }
    void Create(const Item& p) { Call(0x7f10e0,{0,P(send)},{P(p.name),P(p.pose+4)}); }
    void Warp(U id,const Item& p) { Call(0x7f1290,{0,P(send)},{id,P(p.pose)}); }
    void Destroy(U id) { Call(0x7f11d0,{0,P(send)},{id}); }
    void Check(U expected) {
        using armycreate::Show;
        Advance();
        ShowState();
        Show(Word(sim+0x954));
        Show((Word(sim+0x910)-Word(sim+0x90c))/4);
        Show(taskcounts32::Count(0x807da0));
        U live=0;
        for (U id=first;id<first+3;++id) {
            U p=Call(0x76ce10,{0,0,0,0,Word(sim+0x9cc)},{id});
            Show(p!=0);
            if (!p) continue;
            bool retired=(Word(p+0x1a2)&255)!=0;
            Show(retired);
            if (!retired) ++live;
            Verify(Word(p)==0x137bf74 && !Word(p+0x1a8));
            Show(Word(p+0x190));
            Show(Word(p+0x2cc));
            Show(Word(p+0x2d0));
            Show(Word(p+0x14c));
            Show((Word(p+0x2e4)>>8)&255);
            for (U off=0xb4;off<0xd0;off+=4) Show(Word(p+off));
        }
        Verify(live==expected);
    }
};
static void Drain(U sim,const Request&) {
    Call(0x76ce40,{},{Word(sim+0x9cc)});
}
static void Test(const Scene& d) {
    HookJump(0xefdd2e,reinterpret_cast<void*>(runtime32::TypeName));
    bind32::EntitiesSession catalog(d.records.c_str());
    catalog.Publish();
    std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
    World w{Sample(0)};
    RunGame(w,d,catalog.rules,P(reinterpret_cast<void*>(FileInfo)),true,
            [&](U sim,const Request&){ Client client(sim);Orders(client,d); },0,Drain);
    Verify(!taskcounts32::Count(0x807da0));
}
} // namespace propcreate

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using namespace propcreate;
    Prepare();
    int n=argc>1 ? std::atoi(argv[1]):16;
    for (int i=0;i<n;++i) Test(Scene(i));
    FinishSpawn();
}
