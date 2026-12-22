#include "bvser.h"
#include "statvalues.h"
#include "../scoreboardorder_fixture.h"
#include <cstring>
namespace scoreboardorder {
using bvser32::Word;
struct Player {
    U fields[29]{};
    auto& Byte(U off) { return *reinterpret_cast<unsigned char*>(P(this)+off); }
    auto& Text(U off) { return *reinterpret_cast<stats32::Text*>(P(this)+off); }
    U& At(U off) { return fields[off/4]; }
    void Start() { Check(Call(0xc07650,{},{P(this)})==P(this)); }
    void Clear() {
        Call(0xc07880,{},{P(this)});
        for (U p:{4,36,64}) Check(!Text(p).size && Text(p).capacity==15);
    }
    void Set(U p,const std::string& value) {
        Call(0x405770,{0,P(this)+p},{P(value.c_str()),U(value.size())});
    }
};
static_assert(sizeof(Player)==0x74);

struct Original {
    std::vector<Player> players;
    explicit Original(Trial t):players(t.Size()) {
        for (U i=0;i<t.Size();++i) {
            players[i].At(0)=i;
            players[i].At(0x20)=U(t.Score(i));
        }
    }
    void CopyRecord(Trial t) {
        Player record,copy;
        record.Start();
        for (U offset:{0,32,96,100}) Check(record.At(offset)==~U(0));
        for (U offset:{4,36,64}) Check(!record.Text(offset).size);
        Check(!record.Byte(0x5c) && !record.Byte(0x68) && !record.At(0x6c) && !record.At(0x70));
        record.At(0)=t.i+5;
        record.At(0x20)=U(t.Score(0));
        record.Set(4,t.Name());record.Set(36,t.Flag());record.Set(64,t.Faction());
        record.Byte(0x5c)=t.i&1;
        record.At(0x60)=t.i%8;
        record.At(0x64)=t.i%4;
        record.Byte(0x68)=bool(t.i&2);
        record.At(0x6c)=t.i^234u;
        record.At(0x70)=t.i+42;
        Check(Call(0xc0a600,{0,0,0,0,0,P(&record)},{P(&copy)})==P(&copy));
        for (U off:{4,36,64}) Check(copy.Text(off).c_str()!=record.Text(off).c_str());
        record.Clear();
        Check(copy.At(0)==t.i+5 && copy.Text(4).c_str()==t.Name() && int(copy.At(0x20))==t.Score(0) &&
              copy.Text(36).c_str()==t.Flag() && copy.Text(64).c_str()==t.Faction() &&
              copy.Byte(0x5c)==bool(t.i&1) && copy.At(0x60)==t.i%8 && copy.At(0x64)==t.i%4 &&
              copy.Byte(0x68)==bool(t.i&2) && copy.At(0x6c)==(t.i^234u) && copy.At(0x70)==t.i+42);
        if (players.size()>1)
            std::printf(" %d",int(Call(0xc076f0,{P(&players.front()),P(&copy),P(&players.back())})));
        copy.Clear();
    }
    std::vector<U> Order(Trial t,int budget) {
        std::vector<Player*> order(t.Size()+1);
        for (U i=0;i<t.Size();++i) order[i]=&players[i];
        U args[32]{P(order.data()),P(order.data()+t.Size()),U(budget)};
        U n=budget<0?2:3;
        // The by-value comparator is destroyed by the original sort.
        Call(0xc07650,{},{P(args+n)});
        Regs r{};
        call_orig(budget<0?0xc0ddd0:0xc0e260,&r,args,n+29);
        Check(!order.back());
        std::vector<U> result;
        for (U i=0;i<t.Size();++i) result.push_back(order[i]->At(0));
        return result;
    }
};
} // namespace scoreboardorder
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return scoreboardorder::Run<scoreboardorder::Original>(argc,argv);
}
