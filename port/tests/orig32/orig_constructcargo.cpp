#include "engine_stats.h"
#include "user_order.h"
#include "../constructcargo_fixture.h"

namespace cargo {
using bvser32::Word;
static void Print(U it,U head) {
    if (it==head) { std::printf(" end");return; }
    auto* key=reinterpret_cast<stats32::Text*>(it+0xc);
    Value(key->c_str(),Word(it+0x28),Word(it+0x34));
}
static U At(U head,U index) {
    U it=Word(head);
    while (index--) Call(0xbdd870,{0,0,P(&it)});
    return it;
}

static void Case(Plan p) {
    orders32::Unit units[3];
    for (U k=0;k<3;++k) units[k].Init(k+1);
    U rows[3]{};
    Check(Call(0xbdca00,{},{P(rows)})==P(rows));
    const U head=rows[1];
    Check(Word(head)==head && Word(head+4)==head && Word(head+8)==head && !rows[2]);
    std::printf("%u ",p.n);
    for (U i=0;i<p.Size();++i) {
        auto key=p.Key(i);
        U source[5]{P(key.c_str()),p.Count(i)},pair[5]{},node[15]{},inserted[2]{};
        Call(0x9c5d40,{0,0,0,0,P(source+2)});
        for (U k=0;k<3;++k) if (p.Passenger(i,k)) {
            U out[3]{};
            Call(0x9c5d70,{0,0,0,0,P(out)},{P(source+2),units[k].Address()});
        }
        Check(Call(0xbde700,{0,0,P(source+1)},{P(pair),P(source)})==P(pair));
        Call(0x9c2560,{P(source+2)});
        Check(Call(0xbde3c0,{0,P(pair)},{P(node+3)})==P(node+3));
        Call(0x9c2560,{P(pair+2)});
        Check(Call(0xbdcab0,{},{P(rows),P(inserted),P(node+3)})==P(inserted));
        constexpr U release[]{0xbdd800,0xbde480,0xbde6b0};
        Call(release[i%3],{},{P(node)});
        Check(node[8]==0 && node[9]==15);
        std::printf("%u",inserted[1]&255);
    }
    auto dump=[&] {
        std::printf("|%u",rows[2]);
        if (rows[2]) {
            Check(Call(0xbddff0,{Word(head+4)})==Word(head));
            Check(Call(0xbde2c0,{Word(head+4)})==Word(head+8));
        }
        for (U it=Word(head);it!=head;Call(0xbdd870,{0,0,P(&it)})) Print(it,head);
        std::printf("|");
        U it=head;
        for (U i=0;i<rows[2];++i) {
            Call(0xbde0f0,{0,0,P(&it)});
            Print(it,head);
        }
        Check(it==Word(head));
    };
    dump();
    auto [first,last]=p.Range(rows[2]);
    U result{};
    Check(Call(0xbdd560,{0,0,0,0,P(rows),P(&result)},{At(head,first),At(head,last)})==P(&result));
    std::printf(" ->");
    Print(result,head);
    dump();
    Call(0xbdca60,{P(rows)});
    Check(!rows[1] && !rows[2]);
    for (auto& unit:units) Check(!Word(unit.Address()+8));
    std::puts("");
}
} // namespace cargo

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) cargo::Case({cargo::U(i)});
}
