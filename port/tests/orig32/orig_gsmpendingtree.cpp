#include "session_storage.h"
#include "gsm_trees.h"
#include "../gsmpendingtree_fixture.h"

namespace gsmtrees {
struct OriginalPending {
    U peers[maxPeers]{};
    Tree list,timers,ids;
    OriginalPending() {
        for (U n=0;n<maxPeers;++n) peers[n]=n;
        Check(Call(0xaf1b10,{0,0,0,0,P(&list)})==P(&list));
        Check(Call(0xaf1c20,{0,0,0,0,P(&timers)})==P(&timers));
        Check(Call(0xaf2100,{0,0,0,0,P(&ids)})==P(&ids));
    }
    void Add(U n,std::uint64_t time,bool hasId,U id) {
        U peer=P(peers+n),out[2]{},pair[]={peer,0,U(time),U(time>>32)};
        Call(0xaf1b70,{P(&peer)},{P(&list)});
        Check(Call(0xaf1c90,{P(&timers)},{P(out),P(pair)})==P(out) && (out[1]&255));
        Check(Call(0xaf1c90,{P(&timers)},{P(out),P(pair)})==P(out) && !(out[1]&255));
        if (hasId) {
            pair[1]=id;
            Check(Call(0xaf2170,{P(&ids)},{P(out),P(pair)})==P(out) && (out[1]&255));
            Check(Call(0xaf2170,{P(&ids)},{P(out),P(pair)})==P(out) && !(out[1]&255));
        }
    }
    void Remove(U n,bool eraseId) {
        U peer=P(peers+n),entry=list.First();
        while (entry!=list.head && Word(entry+8)!=peer) entry=Word(entry);
        Check(entry!=list.head);
        U out=0,next=Word(entry);
        Check(Call(0xaf1ba0,{0,0,0,0,P(&list),P(&out)},{entry})==P(&out) && out==next);
        Check(Call(0xaf2010,{P(&timers)},{P(&peer)})==1);
        Check(!Call(0xaf2010,{P(&timers)},{P(&peer)}));
        if (eraseId) {
            Check(Call(0xaf2230,{P(&ids)},{P(&peer)})<=1);
            Check(!Call(0xaf2230,{P(&ids)},{P(&peer)}));
        }
    }
    void Show() {
        U count=0;
        std::printf(" |");
        for (U entry=list.First();entry!=list.head;entry=Word(entry)) {
            Check(++count<=list.size);
            std::printf(" p%u",Word(Word(entry+8)));
        }
        Check(count==list.size);
        if (timers.size) {
            Check(Call(0xaf3350,{timers.Root()})==timers.Last());
            Check(Call(0xaf3370,{timers.Root()})==timers.First());
        }
        for (U node:timers.Nodes(0xaf4bc0,0xaf56b0))
            std::printf(" t%u.%x.%x",Word(Word(node+16)),Word(node+28),Word(node+24));
        if (ids.size) {
            Check(Call(0xaf5600,{ids.Root()})==ids.Last());
            Check(Call(0xaf5620,{ids.Root()})==ids.First());
        }
        for (U node:ids.Nodes(0xaf5c80,0xaf5720))
            std::printf(" i%u.%x",Word(Word(node+12)),Word(node+16));
    }
    void Clear() {
        Call(0xaf1be0,{0,0,0,0,P(&list)});
        Call(0xaf2070,{P(&timers)});
        Call(0xaf2290,{P(&ids)});
    }
    void Test(Trial t) { PendingTest(*this,t); }
    ~OriginalPending() {
        ids.Release(anires::sequence%2?0xae50f0:0xaf2130);
        timers.Release(anires::sequence%2?0xae50c0:0xaf1c50);
        list.Release(0xaf1b30);
    }
};
} // namespace gsmtrees

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    storage32::Blocks(0xaf6120,12,1,{0xaf2ec5,0xaf4375});
    storage32::Blocks(0xaf62e0,40,1,{0xaf45d5,0xaf5595});
    storage32::Blocks(0xaf6350,24,1,{0xaf4ae5,0xaf5645});
    gsmadapter32::Prepare();
    return gsmtrees::Run<gsmtrees::OriginalPending>(argc,argv);
}
