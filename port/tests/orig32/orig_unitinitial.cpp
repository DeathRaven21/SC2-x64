#include "engine_stats.h"
#include "entity_category.h"
#include "sim_spawn.h"
#include "unit_runtime.h"
#include "../unitinitial_fixture.h"

namespace unitinitial {
using bvser32::Word;
using bvser32::Slot;
using reftest::Text;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static std::string Name(U p) {
    auto& text=*reinterpret_cast<Text*>(p);
    return std::string(reftest::Data(text),text.size);
}

// Execute the three contiguous initialization blocks in the mapped constructor.
// The retained stack offsets are relative to its saved local frame.
static __attribute__((naked)) void RunFields(U,spawn32::Creation*,U) {
    asm volatile(
        "pushl %ebp\n\tpushl %esi\n\tpushl %edi\n\tpushl %ebx\n\t"
        "movl 20(%esp),%ebp\n\tmovl 24(%esp),%esi\n\tmovl 28(%esp),%edx\n\t"
        "subl $0x120,%esp\n\tmovl %esi,0x114(%esp)\n\tmovl 4(%esi),%eax\n\t"
        "movl %eax,0x44(%esp)\n\tleal 0x2f8(%ebp),%edi\n\txorl %ebx,%ebx\n\t"
        "movl $0x795cbc,%eax\n\tjmp *%eax");
}
static __attribute__((naked)) void StartCosts() {
    asm volatile("movl 0x44(%esp),%edi\n\tmovl $0x7966f2,%eax\n\tjmp *%eax");
}
static __attribute__((naked)) void StartAbilities() {
    asm volatile("movl $0x796931,%eax\n\tjmp *%eax");
}
static __attribute__((naked)) void ReturnFields() {
    asm volatile("addl $0x120,%esp\n\tpopl %ebx\n\tpopl %edi\n\tpopl %esi\n\tpopl %ebp\n\tret");
}

struct Ability { U pad[0x64/4]{}; Text id;U rest[0x280/4]{}; };
struct Rules {
    U* vt;
    U methods[51]{};
    category32::Category category{};
    Ability abilities[6];
    const Sample& q;
    explicit Rules(const Sample& q):vt(methods),q(q) {
        category.Init();category.helper=P(this);category.Add(3);category.Add(390);
        methods[0xc8/4]=P(reinterpret_cast<void*>(LookupCategory));
        methods[0x9c/4]=P(reinterpret_cast<void*>(FindAbility));
        for (U j=0;j<6;++j) {
            auto id=q.Id(j);
            abilities[j].id.assign(id.c_str(),id.size());
            Byte(P(&abilities[j])+0x2c2)=q.Enabled(j);
        }
    }
    ~Rules() { category.Reset(); }
    static U __thiscall LookupCategory(Rules* self,const char* name) {
        Check(!*name);return P(&self->category);
    }
    static U __thiscall FindAbility(Rules* self,U resource) {
        U i=self->q.Lookup(Name(resource));
        return i==6?0:P(&self->abilities[i]);
    }
};
struct Pair { Text requested,slot; };
struct Group { U kind,enabled,unused,begin,end,cap; };

static void Run(const Sample& q) {
    Rules rules(q);
    unit32::Unit unit,builder;
    U raw[0xb70/4]{},blueprint[0x900/4]{},other[0x900/4]{};
    U sim=P(raw),u=unit.Obj(),b=builder.Obj(),bp=P(blueprint),c=u+0x2d4,attrs=u+0x690;
    Word(sim+0x8cc)=P(&rules);Word(sim+0x920)=800+q.n;
    Word(u+0x1ac)=sim;Word(u+0x19c)=bp;Word(b+0x19c)=P(other);
    Check(Call(0x68d250,{0,0,0,0,0,c})==c);
    U owner=Word(c+8);
    auto* stats=reinterpret_cast<stats32::Stats*>(Word(c+4));
    Check(stats && Word(owner+4)==1 && Word(owner+8)==1 && Word(owner+12)==P(stats));
    Check(!Byte(c) && !Byte(c+12) && !Byte(c+28));
    Check(stats->Root() && Name(P(&stats->Root()->mName))=="Root" && stats32::Lookup(*stats,"unit_condition"));
    Check(!Call(0x68d150,{0,owner},{0}));
    for (U j=0;j<3;++j) Check(Word(c+16+4*j)==Bits(1));
    Check(Call(0x68ce80,{},{u+0x2f8})==u+0x2f8);
    constexpr U intel[]{0x6f8,0x6fc,0x6ec,0x6f0,0x6f4,0x704,0x708,0x70c};
    for (U j=0;j<8;++j) Word(bp+intel[j])=q.Intel(j);
    constexpr U entries[]{0x370,0x738,0,0,0,0,0,0,0,0,0,0x530,0x534,0x538,0x500,0x50c,0x540,
                         0x380,0x37c,0x52c,0x414,0x4f8,0x4fc,0x508,0x410,0x400,0,0x65c,0x668,
                         0x408,0x40c,0x504,0x524,0x520};
    for (U j=0;j<34;++j) if (entries[j]) Word(bp+entries[j])=Bits(q.F(j));
    Word(bp+0x678)=q.Gain();Word(bp+0x224)=q.Fire();Word(bp+0x5d8)=q.Command();Word(bp+0x5dc)=q.Toggle();
    Word(bp+0x5c)=q.Ordinal();Word(b+0x198)=q.BuilderId();
    U mask=1u<<(q.Ordinal()&31);
    Word(P(other)+0x3b0)=q.Ordinal()/32;
    Word(P(other)+0x3b8)=P(&mask);Word(P(other)+0x3bc)=P(&mask)+(q.Excluded()?4:0);
    for (U j=0;j<3;++j) Word(b+0x714+4*j)=Bits(q.F(34+j));
    Pair pairs[11];
    for (U j=0;j<q.Count();++j) {
        auto requested=q.Requested(j),slot=q.Slot(j);
        pairs[j].requested.assign(requested.c_str(),requested.size());
        pairs[j].slot.assign(slot.c_str(),slot.size());
    }
    Word(bp+0x8c4)=P(pairs);Word(bp+0x8c8)=P(pairs+q.Count());
    Group groups[6]{};
    Text names[6][4];
    for (U j=0;j<q.Groups();++j) {
        for (U k=0;k<q.Members(j);++k) {
            auto name=q.Name(j,k);names[j][k].assign(name.c_str(),name.size());
        }
        groups[j]={0,j&1,0,P(names[j]),P(names[j]+q.Members(j)),P(names[j]+4)};
    }
    Word(bp+0x8f4)=P(groups);Word(bp+0x8f8)=P(groups+q.Groups());
    spawn32::Creation data{};
    data.bp=bp;data.flag30=q.Complete();
    if (q.HasBuilder()) Call(0x630860,{u+0x774,0,0,0,b});
    RunFields(u,&data,sim);
    Check(Word(attrs)==bp && Word(attrs+8)==P(&rules));
    Check(!Word(attrs+0x10) && Word(attrs+0x18)==Word(attrs+0x1c) && Word(attrs+0x18)==Word(attrs+0x24));
    Check(Byte(u+0x1a8) && !Byte(u+0x18c));
    Out(Word(u+0x2f8));Out(Word(u+0x2fc));Out(Word(u+0x94));Out(Word(u+0x98));Out(Word(u+0xdc));
    for (U j=0;j<8;++j) Out(Word(u+0x160+4*j));
    for (U j=0;j<29;++j) Out(Word(attrs+0x30+4*j));
    for (U j=0;j<3;++j) Out(Word(attrs+0xa8+4*j));
    for (U j=0;j<3;++j) Out(Word(c+16+4*j));
    Out((Word(u+0x5bc)-Word(u+0x5b8))/56);
    for (U p=Word(u+0x5b8);p!=Word(u+0x5bc);p+=56) {
        Emit(Name(Word(p+4)+0x64));Emit(Name(p+0x18));Out(Byte(p+0x14));
        Check(Word(p+8)==~0u && Word(p+12)==~0u && !Word(p+0x34) && !Byte(p+0x15));
    }
    Out((Word(u+0x604)-Word(u+0x600))/32);
    for (U p=Word(u+0x600);p!=Word(u+0x604);p+=32) { Out(Byte(p));Emit(Name(p+4)); }
    Call(0x7af190,{attrs});
    for (U j=0;j<3;++j) Check(Word(attrs+0x5c+4*j)==(Bits(q.F(11+j))|
        ((q.n+11+j)%37==1?0x400000u:0)));
    Call(0x630860,{u+0x774,0,0,0,0});
    Call(0x620d30,{},{u+0x2f8});
    Call(0x68d0a0,{c});
    // Same cleanup used if construction of the shared control block throws.
    U temporary=Call(0xefe00e,{},{16});
    Call(0x40b650,{0,0,0,0,temporary});
    Call(0x68d180,{0,0,0,0,temporary});
}
} // namespace unitinitial
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    using namespace unitinitial;
    HookJump(0x795d9d,reinterpret_cast<void*>(StartCosts));
    HookJump(0x79685f,reinterpret_cast<void*>(StartAbilities));
    HookJump(0x796b7a,reinterpret_cast<void*>(ReturnFields));
    return Cases(argc,argv,Run);
}
