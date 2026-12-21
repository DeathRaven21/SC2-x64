#include "particle_stream_probe.h"
#include "../particlebatch_fixture.h"

namespace batchtest {
using namespace stream32;
constexpr U m=0x18cd430;

static Particle MakeParticle(const Record& r) {
    Particle p{};
    std::memcpy(p.values,r.values,112);
    for (U j=0;j<3;++j) p.textures[j]=tex[r.textures[j]];
    p.features=r.features;
    p.blend=r.blend;
    p.depth=r.depth;
    p.drag=r.drag;
    p.distortion=r.distortion;
    return p;
}
static Trail MakeTrail(const Record& r) {
    Trail t{};
    std::memcpy(static_cast<void*>(&t),r.values,80);
    for (U j=0;j<2;++j) t.textures[j]=tex[r.textures[j]];
    t.blend=r.blend;
    return t;
}

template<class T> static void QueueTest(T a,T b) {
    constexpr bool t=sizeof(T)==0x5c;
    Vector<T> v{};
    const U p=P(&v);
    Call(t ? 0x4c34f0 : 0x4c33e0,{p});
    if (t) Call(0x4c5480,{8,0,0,0,0,p});
    else Call(0x4c52d0,{0,0,0,0,8,p});
    Require(Call(t ? 0x4c53c0 : 0x4c51c0,{0,p})==8);
    T* result{};
    auto insert=[&](T* pos,T* item) {
        Call(t ? 0x4c5410 : 0x4c5200,{0,0,0,0,0,p},{P(&result),P(pos),P(item)});
        Require(result==pos);
    };
    Call(t ? 0x4c3570 : 0x4c3440,{p},{P(&a)});
    insert(v.begin,&b);
    insert(v.end,&b);
    insert(v.begin+2,&a);
    T *first=nullptr,*last=nullptr;
    Call(t ? 0x4c3510 : 0x4c3400,{P(&first),p});
    Call(t ? 0x4c53f0 : 0x4c51f0,{P(&last),p});
    Require(first==v.begin && last==v.end && Call(t ? 0x4c3520 : 0x4c3410,{p})==4);
    for (U i=0;i<4;++i) {
        auto* item=reinterpret_cast<T*>(Call(t ? 0x4c3560 : 0x4c3430,{i,p}));
        Print(item->values);
    }
    Call(t ? 0x4c3610 : 0x4c5270,{},{p,P(&result),P(first+1),P(first+3)});
    Require(result==first+1 && v.end==first+2);
    Print(first[1].values);
    Call(t ? 0x4c3670 : 0x4c34d0,{p});
    Require(first==v.end);
    if (t) Require(Call(0x4c3540,{p}));
    Call(t ? 0x4c3500 : 0x4c33f0,{p});

    // Range adapters used by MSVC's overlap and unwind paths.
    T items[2]{};
    for (U fn:{t ? 0x4cc4a0u : 0x4cc410u,t ? 0x4ccf50u : 0x4ccf00u}) {
        Call(fn,{0,0,P(&a+1)},{P(&a),P(items)});
        Require(items[0].textures[0]==a.textures[0]);
        Call(t ? 0x4cc4c0 : 0x4cc430,{P(&b),P(items)},{P(items+2)});
        Require(items[0].textures[0]==b.textures[0] && items[1].textures[0]==b.textures[0]);
        Call(t ? 0x4cc4f0 : 0x4cc470,{P(&a+1),P(items+2)},{P(&a)});
        Require(items[1].textures[0]==a.textures[0]);
        Call(t ? 0x4ccf70 : 0x4ccf20,{P(items+2),P(&b+1)},{P(&b)});
        Require(items[1].textures[0]==b.textures[0]);
        Call(t ? 0x4c54d0 : 0x4c7340,{P(items),0,0,0,0,P(items+2)});
    }
    Call(t ? 0x4cd160 : 0x4cd140,{P(items),P(&a)});
    Call(t ? 0x4cd170 : 0x4cd150,{P(items)});
    Call(t ? 0x4ccd30 : 0x4ccd10,{P(items),P(&b)});
    Call(t ? 0x4ccd40 : 0x4ccd20,{P(items)});
}

static void QueueTests() {
    Random r{0x4c3440};
    Record a(r,1),b(r,2);
    QueueTest(MakeParticle(a),MakeParticle(b));
    QueueTest(MakeTrail(a),MakeTrail(b));
    Beam beams[2]{};
    beams[0].textures[0]=tex[1];
    beams[1].textures[1]=tex[2];
    ++tex[1]->count;
    ++tex[2]->count;
    Call(0x4c7b80,{0,0,0,0,0,P(beams+2)},{P(beams)});
    U key[4]{};
    Require(Call(0x4c1670,{0,0,0,0,P(key)})==1);
    Verify();
}

struct Link { Link *next,*prev; U page; };
static void PageTests(bool trail) {
    U list[3]{};
    auto l=P(list);
    Call(trail ? 0x4c4d50 : 0x4c4a00,{0,0,0,0,l});
    U a=7,b=9;
    for (auto* value:{&a,&b}) Call(trail ? 0x4c4dd0 : 0x4c4a80,{P(value)},{l});
    Link *first=nullptr,*end=nullptr;
    Call(trail ? 0x4c4d90 : 0x4c4a40,{P(&first),l});
    Call(trail ? 0x4c4da0 : 0x4c4a50,{P(&end),l});
    Require(Call(trail ? 0x4c4db0 : 0x4c4a60,{l})==2);
    Require(first->page==a && end->prev->page==b);
    Require(Call(trail ? 0x4c4dc0 : 0x4c4a70,{l})==P(&end->prev->page));
    Link* it=first;
    Require(Call(trail ? 0x4c4ec0 : 0x4c4bf0,{P(&it)})==P(&it->page));
    Call(trail ? 0x4c4ed0 : 0x4c4c00,{P(&it)});
    Require(it->page==b && Call(trail ? 0x4c4ef0 : 0x4c4c20,{P(&it),0,P(&end)}));
    Link* old{};
    Call(trail ? 0x4c4ee0 : 0x4c4c10,{P(&old),0,P(&it)});
    Require(it==end && old->page==b);
    Call(trail ? 0x4c4e00 : 0x4c4ab0,{0,0,0,0,l,P(&it)},{P(first)});
    Require(it==old && list[2]==1);
    Call(trail ? 0x4c4d70 : 0x4c4a20,{l});
    auto page=Call(0xefe00e,{},{32});
    Word(page+8)=Call(0xefe00e,{},{8});
    Call(trail ? 0x4c2680 : 0x4c1640,{0,0,0,0,page});
    Require(!Word(page+8) && !Word(page+12) && !Word(page+16));
    Word(page+8)=Call(0xefe00e,{},{8});
    Call(trail ? 0x4c2640 : 0x4c1600,{0,0,0,0,page});
}

struct OriginalWorld {
    std::vector<U> particles,trails;
    OriginalWorld() {
        Require(Call(0x4bf0b0)==m);
        Call(0x4bf410,{},{m});
    }
    ~OriginalWorld() { Call(0x4bf250); }
    void Drain() {
        while (auto p=Call(0x4bf910,{m},{0})) particles.push_back(p);
        while (auto t=Call(0x4bf9b0,{0,m})) trails.push_back(t);
    }
    void Restore() {
        for (auto p:particles) Call(0x4bf970,{m},{p});
        for (auto t:trails) Call(0x4bf9e0,{},{m,t});
        particles.clear();
        trails.clear();
    }
    void Verify() const {
        Require(Word(m+24)==400 && Word(m+36)==50 && Word(m+48)==100);
        render32::Verify();
    }
};

struct Original {
    U p,t;
    bool deleting;
    Original(OriginalWorld&,const Record& r,U seed) : deleting(seed&1) {
        p=Call(0xefe00e,{},{0x6c});
        t=Call(0xefe00e,{},{0x4c});
        auto particle=MakeParticle(r);
        auto trail=MakeTrail(r);
        Call(0x4c01b0,{0,P(&particle)},{p,m});
        Call(0x4c1a80,{},{t,P(&trail),m});
    }
    ~Original() {
        if (deleting) {
            Call(0x4c30b0,{0,0,0,0,t});
            Call(0x4c3090,{0,0,0,0,p});
        } else {
            Call(0x4c2010,{},{t});
            Call(0x4c0d00,{},{p});
            Call(0xbbc8a0,{},{t});
            Call(0xbbc8a0,{},{p});
        }
    }
    void Add(const Record& r) {
        auto particle=MakeParticle(r);
        auto trail=MakeTrail(r);
        Call(0x4c11c0,{P(&particle)},{p});
        Call(0x4c23d0,{P(&trail)},{t});
    }
    void Upload(float f) { Call(0x4c1000,{},{p,Bits(f)}); Call(0x4c2260,{},{t,Bits(f)}); }
    void Prune(float f) { Call(0x4c0ef0,{},{p,Bits(f)}); Call(0x4c2190,{},{t,Bits(f)}); }
    void Draw(int frame,bool refract,bool available) {
        Shared color{available ? surfaces+1 : nullptr,nullptr};
        U particle=refract ? Call(0x4c1460,{},{p,U(frame),P(&color)}) : Call(0x4c1580,{p},{U(frame)});
        U trail=Call(0x4c25c0,{0,0,0,0,0,t},{U(frame)});
        Drawn(particle&255,trail&255);
    }
    void Clear() { Call(0x4c0e10,{},{p}); Call(0x4c20f0,{},{t}); }
    void State() const {
        auto data=[](U q,U stride,U bytes) {
            U begin=Word(q+4),end=Word(q+8);
            Pending((end-begin)/stride,reinterpret_cast<void*>(begin),bytes);
            U head=Word(q+20);
            for (U it=Word(head);it!=head;it=Word(it)) {
                U page=Word(it+8);
                Page(Word(page+20),Word(page+24),Word(page+28));
            }
        };
        data(p+0x4c,144,112);
        data(t+0x2c,92,80);
        Available(Word(m+24),Word(m+36),Word(m+48));
    }
};
} // namespace batchtest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    stream32::Start();
    batchtest::QueueTests();
    batchtest::PageTests(false);
    batchtest::PageTests(true);
    int rc=batchtest::Run<batchtest::Original,batchtest::OriginalWorld>(argc,argv);
    stream32::Stop();
    return rc;
}
