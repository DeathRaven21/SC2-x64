#include "sti_snapshot.h"
#include "vector_length.h"

namespace snaps {
// Exercise the separately emitted STL adapters as well as reserve's inlined
// forms. The source and all scratch storage belong to this test process.
template<U slot,class T> void Inspect(const Vector<T>& v) {
    constexpr U size[]{0x61c680,0x61c7c0,0x61c900,0x61ca20,0x61cb20};
    constexpr U capacity[]{0x61cb30,0x61cb80,0x61cbd0,0x61cc20,0x61cc60};
    constexpr U begin[]{0x61cb60,0x61cbb0,0x61cc00,0x61cc40,0x61cc80};
    Check(Call(size[slot],{P(&v),P(&v)})==Size(v));
    Check(Call(capacity[slot],{P(&v),P(&v)})==Capacity(v));
    U a=0,b=0,it=0;
    Call(begin[slot],{P(&a),P(&v)});
    Call(begin[slot]+16,{P(&b),P(&v)});
    Check(a==P(v.begin) && b==P(v.end));
    for (U j=0;j<2;++j) {
        const U deref=(j ? 0x61d830 : 0x61d710)+48*slot;
        Check(Call(0x61cca0+slot*32+j*16,{P(&it),a})==P(&it));
        for (U k=0;k<=Size(v);++k) {
            Check(Call(deref,{P(&it)})==a+sizeof(T)*k);
            Check(Call(deref+32,{P(&it),0,P(&b)})==U(j ? it==b : it!=b));
            if (it!=b) Call(deref+16,{P(&it)});
        }
        Check(it==b);
    }
}
template<U slot,class T> void Copies(const Vector<T>& v) {
    T tmp[3]{};
    const U first=P(v.begin),last=P(v.end),out=P(tmp),stop=P(tmp+Size(v));
    Check(Size(v)<=3);
    for (U base:{0x61cd70,0x61ce90,0x61cfc0,0x61d120}) {
        U f=base+slot*((base==0x61cfc0) ? 64:48);
        Check(Call(f,{0,0,out},{first,last,out})==stop);
        for (U j=0;j<Size(v);++j) {
            if constexpr (slot==0) {
                Check(tmp[j].words[0xe0/4]==v.begin[j].words[0xe0/4]);
                Check(tmp[j].words[0x190/4]!=v.begin[j].words[0x190/4]);
            }
            if constexpr (slot==1) {
                Check(tmp[j].id==v.begin[j].id && tmp[j].value.i18==v.begin[j].value.i18);
                Check(*tmp[j].value.arrays.attach!=*v.begin[j].value.arrays.attach);
            }
            if constexpr (slot==2) {
                Check(tmp[j].id==v.begin[j].id && tmp[j].extra==v.begin[j].extra);
                Check(tmp[j].value.lists[1].begin!=v.begin[j].value.lists[1].begin);
            }
            if constexpr (slot==3) {
                Check(tmp[j].key==v.begin[j].key && tmp[j].value.extra[4]==v.begin[j].value.extra[4]);
                Check(tmp[j].value.entities.first!=v.begin[j].value.entities.first);
            }
            if constexpr (slot==4) Check(!std::memcmp(tmp+j,v.begin+j,sizeof(T)));
        }
        if constexpr (slot==0) Call(0x621700,{out,0,0,0,0,stop});
        if constexpr (slot==1) Call(0x621350,{out,0,0,0,0,stop});
        if constexpr (slot==2) Call(0x621020,{out,0,0,0,0,stop});
        if constexpr (slot==3) Call(base==0x61cd70 ? 0x620980 : 0x6209a0,{0,stop},{out});
    }
}

static void SingleCopies(Snapshot& v) {
    if (v.units.begin==v.units.end) return;
    Variable army{};
    for (U f:{0x6216a0,0x6216b0,0x6216c0}) {
        Call(0x61d640,{0,P(v.armies.begin)},{P(&army)});
        Call(f,{P(&army),0,0,0,P(&army)});
    }
    EntityPair entity{};
    UnitEntry unit{};
    CommandPair command{};
    ResearchEntry research{};
    for (U j=0;j<4;++j) {
        const U e=P(v.entities.begin),u=P(v.units.begin),c=P(v.commands.begin);
        if (j==0) {
            Call(0x61d690,{P(&entity),e});
            Call(0x61d6a0,{0,0,0,0,P(&unit),u});
            Call(0x61d6b0,{P(&command),c});
        } else if (j==1) {
            Call(0x61d970,{0,e},{P(&entity)});
            Call(0x61d9c0,{0,0,0,0,P(&unit),u});
            Call(0x61da20,{0,c},{P(&command)});
        } else {
            Check(Call(0x61da90,{e,0,0,0,P(&entity)})==P(&entity));
            Check(Call(0x61dab0,{0,0,0,0,P(&unit),u})==P(&unit));
            Check(Call(0x61dad0,{c,0,0,0,P(&command)})==P(&command));
        }
        Call(j%2 ? 0x61d6c0:0x61da70,{P(&research),P(v.research.begin)});
        Check(!std::memcmp(&research,v.research.begin,16));
        Check(entity.id==Word(e) && unit.id==Word(u) && unit.extra==Word(u+0x458) && command.key==Word(c));
        Call(0x621310+16*j,{P(&entity),0,0,0,P(&entity)});
        Call(0x620fb0+16*j,{P(&unit),0,0,0,P(&unit)});
        Call(0x6208d0+16*j,{P(&command),0,0,0,0,P(&command)});
    }
    auto& a=*v.armies.begin;
    U source=P(&a)+0x190,first=Word(source),last=Word(source+4);
    for (U f:{0x620260,0x620280}) Check(Call(f,{source})==first);
    for (U f:{0x620270,0x620290}) Check(Call(f,{source})==last);
    for (U f:{0x6214d0,0x621530}) {
        army32::AbilityVector dst;
        U p=P(&dst);
        Check(Call(0x61ff10,{p,P(&dst.item)})==p);
        Check(dst.first==P(&dst.item) && dst.cap==dst.first+60);
        Check(Call(0x620380,{source,0,0,0,p})==p);
        for (U g:{0x61ff80,0x620010}) Check(Call(g,{},{first,last,dst.last})==dst.first);
        Check(Call(0x620230,{},{first,last,dst.first})==dst.last);
        Check(dst[0].uses==a.Ability(0).uses);
        Call(f,{0,0,0,0,p});
        Check(dst.first==dst.original && dst.Size()==0 && dst.Capacity()==1);
    }
}

static void AllocationChecks() {
    for (U f:{0x61cfb0,0x61cff0,0x61d030,0x61d070,0x61d0b0,0x61d210,0x61d300,0x61d3b0,
              0x61d470,0x61d540,0x61d5f0,0x620210,0x620220,0x620700,0x620710,0x620720,0x620730,
              0x620740,0x620750,0x620760,0x620970,0x620ad0,0x621010,0x6216f0}) Call(f);
    constexpr U allocate[]{0x6217a0,0x621420,0x6210c0,0x620a20,0x6207d0};
    constexpr U release[]{0x621740,0x6213c0,0x621060,0x6209c0,0x620770};
    constexpr U maximum[]{0x621830,0x6214b0,0x621150,0x620ab0,0x620860};
    constexpr U stride[]{0x1e0,0x128,0x460,0x80,0x10};
    for (U j=0;j<5;++j) {
        Check(Call(maximum[j])==~0u/stride[j] && Call(maximum[j]+16)==~0u/stride[j]);
        for (U count:{0,2}) {
            auto p=Call(allocate[j],{0,count});
            if (count) Check(p);
            Call(release[j],{p});
        }
    }
}

struct Original {
    PoseOwner owner;
    Snapshot v{};
    ~Original() {
        v.Destroy();
        Check(owner.control[1]==1);
    }
    void Reserve(const Counts& a) { v.Reserve(a); }
    void CountsAndCapacity() {
        Inspect<0>(v.armies);
        Inspect<1>(v.entities);
        Inspect<2>(v.units);
        Inspect<3>(v.commands);
        Inspect<4>(v.research);
        auto c=v.Count();
        Check(c==Counts{Size(v.sounds),Size(v.armies),Size(v.entities),Size(v.units),Size(v.commands),Size(v.research)});
        for (auto n:c) Show(n);
        for (auto n:{Capacity(v.sounds),Capacity(v.armies),Capacity(v.entities),Capacity(v.units),
                     Capacity(v.commands),Capacity(v.research)}) Show(n);
    }
    void Fill(U i,const Counts& used) {
        for (U j=0;j<used[0];++j) Add(v.sounds).Init(i+j);
        for (U j=0;j<used[1];++j) {
            auto& r=Add(v.armies);
            r.Init();
            r.SetName(Name(i+j));
            r.words[0xe0/4]=Key(i+j,1);
            r.Add(0x58,3);
            r.Add(0x58,200+i+j);
            FillAbilities(r,i+j);
        }
        for (U j=0;j<used[2];++j) {
            auto& r=Add(v.entities);
            r.id=Key(i+j,2);
            r.value.Init();
            r.value.i18=int(Key(i+j,6));
            r.value.f60=floats::FromBits(sticmd::Float(i+j,6));
            U ids[]{i,j,i+j};
            auto* list=r.value.arrays.attach;
            Call(0x611f60,{4,P(ids),0,0,0,*list},{P(list),P(ids+(i+j)%4)});
        }
        for (U j=0;j<used[3];++j) {
            auto& r=Add(v.units);
            r.id=Key(i+j,3);
            r.extra=Key(i+j,7);
            r.value.Init();
            Set(r.value.strings[0],Name(i+j));
            owner.Add(r.value.poses[0]);
            for (U k=0;k<(i+j)%14;++k) r.value.lists[1].Push(Value(i+j,k));
            auto& set=r.value.attributes.category;
            Check(set.Add(3) && set.Add(300+i+j));
        }
        for (U j=0;j<used[4];++j) {
            auto& r=Add(v.commands);
            r.key=Key(i+j,4);
            r.value.Init(i+j);
        }
        for (U j=0;j<used[5];++j) Add(v.research)={Key(i+j,5),Key(i+j,8),(i+j)%2,Key(i+j,9)};
        Check(v.Count()==used);
    }
    void Trace(U) {
        Copies<0>(v.armies);
        Copies<1>(v.entities);
        Copies<2>(v.units);
        Copies<3>(v.commands);
        Copies<4>(v.research);
        SingleCopies(v);
        for (auto* p=v.sounds.begin;p!=v.sounds.end;++p) p->Trace();
        for (auto* p=v.armies.begin;p!=v.armies.end;++p) {
            Text(*reinterpret_cast<stats32::Text*>(P(p)+0xec));
            Show(p->words[0xe0/4]);
            for (U w=p->words[0x60/4];w!=p->words[0x64/4];w+=4) Show(Word(w));
            for (U w=p->words[0x190/4];w!=p->words[0x194/4];w+=60) {
                auto& a=*reinterpret_cast<army32::AbilityInfo*>(w);
                Text(a.name);
                Show(a.uses);
            }
        }
        for (auto* p=v.entities.begin;p!=v.entities.end;++p) {
            Show(p->id);
            Show(p->value.i18);
            Show(floats::Bits(p->value.f60));
            auto* list=p->value.arrays.attach;
            for (U w=list[0];w!=list[1];w+=4) Show(Word(w));
        }
        Show(owner.control[1]);
        for (auto* p=v.units.begin;p!=v.units.end;++p) {
            Show(p->id);
            Show(p->extra);
            Text(p->value.strings[0]);
            Check(p->value.poses[0].object==P(&owner.sample));
            auto& ids=p->value.lists[1];
            for (auto* w=ids.begin;w!=ids.end;++w) Show(*w);
            auto& set=p->value.attributes.category;
            for (auto* w=set.begin;w!=set.end;++w) Show(*w);
            Call(0x620d00,{0,0,0,0,P(&p->value.attributes)});
            Check(set.begin==set.end && set.begin==set.small && set.cap==set.begin+2);
        }
        for (auto* p=v.commands.begin;p!=v.commands.end;++p) { Show(p->key); p->value.Trace(); }
        for (auto* p=v.research.begin;p!=v.research.end;++p) sticmd::Raw(p,16);
    }
};
} // namespace snaps

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    Call(0x106f570);
    snaps::AllocationChecks();
    snaps::Cases<snaps::Original>(argc>1 ? std::atoi(argv[1]) : 256);
    for (auto f:{0x6207f0,0x620a40,0x6210e0,0x621440,0x6217c0,0x621aa0}) vector32::CheckLengthError(f);
}
