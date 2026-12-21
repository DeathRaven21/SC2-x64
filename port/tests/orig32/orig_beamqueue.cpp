#include "particle_render_probe.h"
#include "../beamqueue_fixture.h"

namespace beamqueue {
using namespace render32;

struct Group { U key[10]; Vector<Beam> items; };
struct Node { Node *left,*parent,*right; Group value; bool color,nil; };
static_assert(sizeof(Node)==0x48);

static void CheckOwnership() {
    Shared key[2]{};
    Call(0x4bed00,{0,0,0,0,P(key)});
    Call(0x4bed20,{P(key)});
    Texture* ptr{};
    Call(0x4ca020,{0,P(&ptr)},{P(tex+1)});
    Call(0x4cd5d0,{P(ptr)});
    Require(ptr==tex[1] && ptr->count==3);
    Call(0x4cd5e0,{0,P(ptr)});
    Call(0x4c3360,{P(tex[2]),0,0,0,0,P(&ptr)});
    Require(ptr==tex[2] && tex[1]->count==1 && tex[2]->count==2);
    Call(0x4c33a0,{P(tex+1),0,0,0,0,P(&ptr)});
    Require(Call(0x4c3350,{P(&ptr)})==P(tex[1]) && tex[1]->count==2 && tex[2]->count==1);
    Call(0x4c3320,{0,P(&ptr)});
    Require(!ptr && tex[1]->count==1);
    constexpr U ctors[]={0x4c37d0,0x4c5840,0x4c80f0};
    constexpr U dtors[]={0x4becd0,0x4c3800,0x4c5aa0};
    for (U i=0;i<3;++i) {
        U map[3]{};
        Call(ctors[i],{0,0,0,0,P(map)});
        Require(map[1] && !map[2]);
        Call(0x4c3950,{P(map)});
        Call(dtors[i],{P(map)});
    }
}

static void CheckCopies(const Group& g,U seed) {
    auto& v=g.items;
    auto* first=v.begin;
    Node temp{};
    Call(0x4caec0,{0,P(&g)},{P(&temp.value)});
    Require(temp.value.items.end-temp.value.items.begin==v.end-v.begin);
    Call(seed&1 ? 0x4c82e0 : 0x4cb8b0,{P(&temp)});
    Beam b{};
    Call(seed&1 ? 0x4ccd50 : 0x4cd180,{0,P(&b),0,0,0,P(first)});
    Require(Call(0x4ccab0,{0,0,0,0,P(&b),P(v.end-1)})==P(&b));
    Call(seed&1 ? 0x4c9fa0 : 0x4ccda0,{P(&b)});
    // Alternate MSVC adapters for uninitialized ranges and overlapping assignment.
    Beam pair[2]{};
    switch (seed%5) {
    case 0: Call(0x4cb430,{0,0,P(pair)},{P(first),P(first+1)}); break;
    case 1: Call(0x4cb460,{0,0,1},{P(pair),P(first)}); break;
    case 2: Call(0x4cc550,{0,0,P(pair)},{P(first),P(first+1)}); break;
    case 3: Call(0x4ccfa0,{0,0,P(pair)},{P(first),P(first+1)}); break;
    default: Call(0x4cd300,{0,0,P(pair)},{P(first),P(first+1)}); break;
    }
    Require(!std::memcmp(pair,first,sizeof(first->values)));
    Call(0x4cc580,{P(first),P(pair+1)},{P(pair+2)});
    Call(0x4cc5c0,{P(first+1),P(pair+2)},{P(first)});
    Call(0x4ccfd0,{P(pair+2),P(first+1)},{P(first)});
    Require(!std::memcmp(pair+1,first,sizeof(first->values)));
    Call(0x4cd1d0,{P(pair)});
    Call(0x4cd270,{0,0,0,0,P(pair+1)});
    Vector<Beam> copy{};
    Call(0x4c55a0,{},{P(&copy),P(&v)});
    Require(copy.end-copy.begin==v.end-v.begin);
    Call(0x4c5760,{0,0,0,0,P(&copy)});
    Call(0x4c5720,{6,0,0,0,0,P(&copy)});
    Require(Call(0x4c5680,{0,P(&copy)})==6);
    for (int i=0;i<4;++i) {
        Beam* result{};
        Call(0x4c56b0,{0,0,0,0,0,P(&copy)},{P(&result),P(copy.begin),P(first)});
        Require(result==copy.begin && copy.end-copy.begin==i+1);
    }
    Print(*reinterpret_cast<const float(*)[4]>(copy.begin[3].values+36));
    Call(0x4c36a0,{0,0,0,0,P(&copy)});
}

static void Groups(U* q,U seed) {
    U m=P(q+2);
    Node *it=nullptr,*end=nullptr;
    Call(0x4c3830,{P(&it),m});
    Call(0x4c3840,{P(&end),m});
    Require(end->nil && Call(0x4ca350,{P(end->parent)})==P(end->left) &&
            Call(0x4caf90,{P(end->parent)})==P(end->right));
    while (Call(0x4c3a20,{P(&it),0,P(&end)})&255) {
        auto& g=it->value;
        U v=P(&g.items);
        Require(Call(0x4c39f0,{P(&it)})==P(&g));
        Node* bound{};
        Call(0x4c5870,{m,0,0,0,P(g.key),P(&bound)});
        Require(bound==it && !(Call(0x4c5b00,{P(g.key),P(g.key)})&255));
        U n=Call(0x4c3700,{v});
        std::printf("%d/%u ",int(g.key[5]),n);
        Beam *first=nullptr,*last=nullptr;
        Call(0x4c36e0,{P(&first),v});
        Call(0x4c36f0,{P(&last),v});
        Require(n && n==unsigned(last-first));
        Require(Call(0x4c3720,{n-1,v})==P(last-1));
        float color[4];
        Call(0x4cd5b0,{P(color),P(first->values+36)});
        Print(color);
        Require(Call(0x4c3bc0,{P(&first)})==P(first));
        Call(0x4c3bd0,{P(&first)});
        Require(bool(Call(0x4c3be0,{P(&first),0,P(&last)})&255)==(n>1));
        Node* original=it;
        Call(0x4c3a00,{0,0,0,0,P(&it)});
        Node* prev=it;
        Call(seed&1 ? 0x4c8320 : 0x4c5b50,{0,0,0,0,P(&prev)});
        Require(prev==original);
    }
    Require(Call(0x4c3a10,{P(&it),0,P(&end)})&255);
    if (q[4]) CheckCopies(end->left->value,seed);
}

static void EraseFirst(U* q) {
    U count=q[4];
    if (count<=1) return;
    auto* head=reinterpret_cast<Node*>(q[3]);
    Node *old=head->left,*next=old,*out=nullptr;
    Node* prior{};
    Call(0x4ca3e0,{0,0,P(&next),0,P(&prior)});
    Require(prior==old);
    Call(0x4c8030,{0,0,0,0,P(q+2),P(&out)},{P(old),P(next)});
    Require(out==next && count==q[4]+1 && head->left==next);
}

static void Programs(const Case& c) {
    Particle p{};
    Trail t{};
    for (U i=0;i<3;++i) {
        if (c.seed&(1u<<i)) p.textures[i]=tex[i+1];
        if (i<2) t.textures[i]=p.textures[i];
    }
    U pp[0x6c/4]{},tp[0x4c/4]{};
    Call(0x4c01b0,{0,P(&p)},{P(pp),0});
    Call(0x4c1a80,{},{P(tp),P(&t),0});
    Call(0x4c11d0,{0,0,0,0,0,P(pp)});
    Call(0x4c23e0,{},{P(tp)});
    Shared color{c.seed&1 ? surfaces+1 : nullptr,nullptr};
    Call(0x4c1460,{},{P(pp),c.seed,P(&color)});
    Call(0x4c2010,{},{P(tp)});
    Call(0x4c0d00,{},{P(pp)});
}

void Test(const Case& c) {
    CheckOwnership();
    Programs(c);
    Verify();
    U q[5]{};
    Require(Call(0x4bddc0,{},{P(q)})==P(q));
    for (unsigned i=0;i<c.beams.size();++i) {
        const auto& b=c.beams[i];
        Beam beam{};
        std::memcpy(beam.values,b.values,sizeof(b.values));
        for (int j=0;j<2;++j) {
            beam.textures[j]=tex[b.texture[j]];
            beam.parameters[j]=b.parameters[j];
        }
        auto* rgba=b.values+36;
        Call(0x4cd610,{P(beam.values+36)},{Bits(rgba[0]),Bits(rgba[1]),Bits(rgba[2]),Bits(rgba[3])});
        beam.repeat=b.repeat;
        beam.blend=b.blend;
        beam.separate=b.separate;
        *reinterpret_cast<bool*>(0x1527771)=(i+c.seed)%7!=0;
        Call(0x4bde60,{},{P(q),P(&beam)});
    }
    std::printf("G%u ",q[4]);
    Groups(q,c.seed);
    Call(0x4be830,{},{P(q),Bits(c.time)});
    blocked^=6;
    if (c.seed&1) Call(0x4be830,{},{P(q),Bits(-c.time)});
    if (c.seed&2) {
        Call(0x4bde30,{P(q)});
        Require(!q[4]);
        Call(0x4be830,{},{P(q),Bits(c.time)});
    }
    EraseFirst(q);
    if (c.seed&4) {
        Call(0x4becd0,{P(q+2)});
        Call(0x4bd8c0,{P(q)});
    } else Call(0x4bfd70,{},{P(q)});
    Verify();
}
} // namespace beamqueue

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    render32::Start();
    return beamqueue::Run(argc,argv);
}
