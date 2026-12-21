#include "particle_stream_probe.h"
#include "../particlepools_fixture.h"

namespace pooltest {
using namespace stream32;

struct Link { Link *next,*prev; U value; };
struct Node { Node *left,*parent,*right; U value; bool color,nil; };
struct Inserted { Node* it; bool ok; };
static_assert(sizeof(Link)==12 && sizeof(Node)==20);

static void Containers() {
    U list[3]{};
    auto l=P(list);
    for (U dtor:{0x4c3c10,0x4c5e00}) {
        Call(0x4c3bf0,{0,0,0,0,l});
        Require(Call(0x4c3c50,{0,l}));
        auto* head=reinterpret_cast<Link*>(list[1]);
        U a=7,b=9;
        Call(0x4c3c90,{P(&a)},{l});
        Call(0x4c5d70,{0,P(&b)},{l,P(head)});
        Link *first=nullptr,*end=nullptr;
        Call(0x4c3c30,{P(&first),l});
        Call(0x4c3c40,{P(&end),l});
        Require(list[2]==2 && end==head && first->value==a);
        Link* it=first;
        Require(Call(0x4c47d0,{P(&it)})==P(&first->value));
        Call(0x4c47e0,{P(&it)});
        Require(it->value==b && Call(0x4c4800,{P(&it),0,P(&end)}));
        Link* old{};
        Call(0x4c47f0,{P(&old),0,P(&it)});
        Require(it==end && old->value==b);
        Call(0x4c5da0,{0,0,0,0,l,P(&it)},{P(first)});
        Require(it==old && list[2]==1);
        Call(0x4c3c60,{0,0,0,0,l});
        Require(!list[2]);
        Call(dtor,{l});
    }
    constexpr U ctors[]={0x4c3d00,0x4c5ed0,0x4c8970};
    constexpr U dtors[]={0x4bfb40,0x4c3d30,0x4c6210};
    for (U i=0;i<3;++i) {
        U set[3]{};
        auto s=P(set);
        Call(ctors[i],{0,0,0,0,s});
        for (U k:{6,4,3,9,2,7,8,5,1,6}) {
            Inserted out{};
            Call(0x4c3d90,{s},{P(&out),P(&k)});
            Require(out.it->value==k && (out.ok || k==6));
        }
        Require(Call(0x4c3d80,{s})==9);
        Node *first=nullptr,*end=nullptr;
        Call(0x4c3d60,{P(&first),s});
        Call(0x4c3d70,{P(&end),s});
        Require(end->nil && first==end->left);
        Require(Call(0x4c6160,{P(end->parent)})==P(end->right));
        Require(Call(0x4c6180,{P(end->parent)})==P(first));
        Node* it=first;
        U expected=1;
        while (Call(0x4c47c0,{P(&it),0,P(&end)})) {
            Require(Call(0x4c47a0,{P(&it)})==P(&it->value));
            Require(it->value==expected++);
            Call(i ? 0x4c47b0 : 0x4c6a10,{0,0,0,0,P(&it)});
        }
        Require(Call(0x4c6a20,{P(&it),0,P(&end)}));
        Call(i ? 0x4c69f0 : 0x4c8fb0,{0,0,0,0,P(&it)});
        Require(Call(0x4c6a00,{P(&it)})==P(&it->value));
        Require(Call(0x4c6270,{P(&first->value),0,P(&it->value)})&255);
        Node* out{};
        Call(0x4c88b0,{0,0,0,0,s,P(&out)},{P(first),P(it)});
        Require(set[2]==1 && it==out);
        if (i==1) Call(0x4c4110,{s});
        Call(dtors[i],{s});
    }
}

struct OriginalPools {
    static constexpr U m=0x18cd430;
    OriginalPools() { Require(Call(0x4bf0b0)==m); }
    ~OriginalPools() { Call(0x4bf250); }
    void Initialize() { Call(0x4bf410,{},{m}); }
    void ResetCache() { Call(0x4bf7c0); }
    void Clear() { Call(0x4bf610); }
    U Acquire(bool large) { return Call(0x4bf910,{m},{U(large)}); }
    U Trail() { return Call(0x4bf9b0,{0,m}); }
    void Release(U p) { Call(0x4bf970,{m},{p}); }
    void ReleaseTrail(U p) { Call(0x4bf9e0,{},{m,p}); }
    U Capacity(U p) { return Word(p+4); }
    void Draw(U p) { Call(0x4bae10,{0,p},{1,3}); }
    void State() {
        std::printf("P%u/%u/%u/%u/%u ",Word(m+0xa8)&255,Word(m+12),Word(m+24),
                    Word(m+36),Word(m+48));
    }
};
} // namespace pooltest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    stream32::Start();
    pooltest::Containers();
    int result=pooltest::Run<pooltest::OriginalPools>(argc,argv);
    stream32::Stop();
    return result;
}
