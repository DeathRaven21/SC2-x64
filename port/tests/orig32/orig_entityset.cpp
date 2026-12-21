#include "entity_set.h"
#include "vector_unwind.h"
#include "taskcounts.h"
#include "../entityset_fixture.h"

namespace entityset {
using namespace bvser32;
using entityset32::Set;
static U pointer,inner,outer,setTypes[types],entity,unit;
inline U Index(U t) { return Call(Slot(t,6),{0,t}); }
inline U Element(U t,U object,U n,U expected) {
    U ref[2]{};
    U index=Index(t);
    Call(Slot(index,0),{0,index},{P(ref),object,n});
    Check(ref[1]==expected);
    return ref[0];
}
inline U Size(U t,U p) {
    U index=Index(t);
    return Call(Slot(index,1),{0,index},{p});
}
inline void ResizeTo(U t,U p,U n) {
    U index=Index(t);
    Call(Slot(index,2),{0,index},{p,n});
}

struct Original {
    unit32::Unit actors[units];
    unit32::Entity plain;
    Set sets[types];
    U entries[4]{};
    ~Original() {
        Resize(0);
        if (entries[1]) Call(0xbbc8a0,{},{entries[1]});
    }
    static void Init() {
        Redirect(); taskcounts32::Prepare();
        vector32::Cleanup(0x8192a0,{0x819336});
        vector32::Cleanup(0x81b700,{0x81b77d});
        unit32::RegisterUnits();
        entityset32::Register();
        Call(0xb661b0);
        entity=Lookup(0x1543018);
        unit=Lookup(0x1541984);
        pointer=bptest::Describe(0x154e170,4);
        inner=bptest::Describe(0x15501a4,16);
        U n=0;
        for (U desc:{0x154e418,0x1548e44,0x1550168,0x1546cf8,0x1555f34})
            setTypes[n++]=bptest::Describe(desc,40);
        outer=bptest::Describe(0x1558de8,16);
        U slot{},ref[2]{},copy[2]{};
        Call(Word(pointer+0x54),{},{P(ref),P(&slot)});
        Check(ref[0]==P(&slot) && ref[1]==pointer);
        Call(Word(pointer+0x4c),{},{P(copy),P(ref)});
        Check(!Word(copy[0]) && copy[1]==pointer);
        Call(Word(pointer+0x50),{},{copy[0]});
        U value=1;
        Call(Word(pointer+0x58),{},{P(copy),P(&value),P(ref)});
        Check(!value && copy[0]==P(&value) && copy[1]==pointer);
        Call(Word(pointer+0x48),{},{P(copy)});
        Check(copy[0] && copy[1]==pointer);
        Call(Word(pointer+0x50),{},{copy[0]});
        reftest::Text lexical;
        Call(Slot(pointer,4),{0,pointer},{P(&lexical),P(ref)});
        Check(!std::strcmp(reftest::Data(lexical),"NULL"));
    }
    static void Finish() {
        for (U type:setTypes) bptest::ReleaseType(type);
        for (U type:{outer,inner,pointer}) bptest::ReleaseType(type);
        entityset32::Release();
    }
    U Count() { return types+Size(outer,P(entries)); }
    U At(U i) {
        if (i<types) return P(sets+i);
        auto p=Element(outer,P(entries),i-types,setTypes[3]);
        Check(p==entries[1]+(i-types)*40);
        U ref[2]{};
        Check(Call(0x817ed0,{p,0,0,0,P(ref)})==P(ref));
        Check(ref[0]==p && ref[1]==setTypes[3]);
        return p;
    }
    void Resize(U n) { ResizeTo(outer,P(entries),n); }
    U Address(U index) {
        return index<units ? actors[index].Entity():index==units ? 0:plain.Obj();
    }
    void SetCount(U i,U n) { ResizeTo(inner,At(i)+8,n); }
    void Set(U i,U j,U value) { Word(Element(inner,At(i)+8,j,pointer))=Address(value); }
    void CopySets() {
        U all[4]{},assigned[4]{},empty[4]{};
        Check(Call(0x8192a0,{},{P(all),P(entries)})==P(all));
        U n=(all[2]-all[1])/40;
        Check(all[2]==all[3] && n==(entries[2]-entries[1])/40);
        U half[]{0,all[1],all[1]+40*(n/2),all[3]};
        for (auto* source:{half,all,half,all,empty,all}) {
            Check(Call(0x819350,{P(assigned)},{P(source)})==P(assigned));
            U count=(assigned[2]-assigned[1])/40;
            Show(count);Show((assigned[3]-assigned[1])/40);
            Check(count==(source[2]-source[1])/40);
            for (U i=0;i<count;++i) {
                U set=assigned[1]+i*40,p=Word(set+8);
                Check(Word(set)==set && Word(set+4)==set && p!=Word(all[1]+i*40+8));
                Show((Word(set+12)-p)/4);
                for (;p!=Word(set+12);p+=4) {
                    U k=0;
                    while (k<=units+1 && Word(p)!=Address(k)) ++k;
                    Check(k<=units+1);Show(k);
                }
            }
        }
        Check(Call(0x819350,{P(assigned)},{P(assigned)})==P(assigned));
        U old=all[1];
        Call(0x818120,{P(all),0,P(assigned)});
        Check(assigned[1]==old);
        Call(0x818e80,{P(all),0,P(assigned)});
        Check(all[1]==old);
        Call(0x812710,{0,0,0,0,P(all)});
        Call(0x8144f0,{0,0,0,0,P(assigned)});
        for (auto* v:{all,assigned}) Check(!v[1] && !v[2] && !v[3]);
    }
    void Trace() {
        CopySets();
        bptest::Lexical(outer,P(entries));
        for (U i=0;i<Count();++i) {
            auto set=At(i);
            Check(Word(set)==set && Word(set+4)==set);
            bptest::Lexical(inner,set+8);
            for (U j=0;j<Size(inner,set+8);++j) {
                auto slot=Element(inner,set+8,j,pointer);
                U k=0;
                while (k<=units+1 && Word(slot)!=Address(k)) ++k;
                Check(k<=units+1);
                Show(k);
                Check(Size(pointer,slot)==U(k!=units));
                U value=Element(pointer,slot,0,k<units ? unit:entity);
                Check(value==(k<units ? actors[k].Obj():Address(k)));
            }
        }
    }
    void Bind(U a,bool read) {
        for (U i=0;i<=units;++i) {
            U ref[]{i<units?actors[i].Obj():plain.Obj(),i<units?unit:entity};
            if (read) Call(0xb668c0,{0,0,0,0,0,a},{P(ref)});
            else Call(0xb67050,{P(ref),0,0,0,0,a});
        }
    }
    void PruneAndConvert(U k) {
        auto object=actors[0].Entity();
        auto other=actors[1].Entity();
        U id{};
        Word(object+0x190)=k*0x4173c35bu;
        Word(other+0x190)=~k*0x6aa4317bu;
        Check(Call(0x62aa00,{P(&id),object})==P(&id));
        Show(id);
        Show(Call(0x62aa80,{other,object}));
        *reinterpret_cast<unsigned char*>(object+0x1a1)=k&1;
        Show(Call(0x62aa70,{object})&255);
        U blip[0x2d0/4]{};
        Word(P(blip)+0x2cc)=k%3?actors[2].Obj()+4:0;
        Show(Call(0x62ab80,{P(blip)})==actors[2].Obj());
        script32::State vm;
        blueprint32::Run(vm,setup);
        auto& set=sets[0];
        ResizeTo(inner,P(&set)+8,units);
        for (U i=0;i<units;++i) {
            U object=actors[i].Entity();
            *reinterpret_cast<unsigned char*>(object+0x1a2)=(k>>i)&1;
            blueprint32::Get(P(vm.wrapper),reinterpret_cast<U*>(object+0x20),("actor"+std::to_string(i+1)).c_str());
            Word(set.start+i*4)=actors[(i*5+k)%units].Entity();
            Check((Call(0x781c20,{object})&255)==((k>>i)&1));
            Check((Call(0x781c30,{object})&255)==((k>>i)&1));
        }
        U first=Call(0x782b40,{set.start,set.end});
        Check(Call(0x782c90,{set.start,set.end})==first);
        U a[units]{},b[units]{};
        U end=Call(0x782b60,{P(a),set.start,0,0,set.end});
        Check(Call(0x782cb0,{P(b),0,set.start,0,set.end})-P(b)==end-P(a));
        Call(0x781c40,{0,0,0,0,0,P(&set)});
        Check(set.end-set.start==end-P(a) && first-set.start<=end-P(a));
        Check(!std::memcmp(a,b,sizeof(a)) && !std::memcmp(a,reinterpret_cast<void*>(set.start),end-P(a)));
        {
            entityset32::Set copy,assigned;
            Check(Call(0x62a9a0,{0,0,P(&set)},{P(&copy)})==P(&copy));
            Check(Call(0x62a980,{P(&assigned)})==P(&assigned));
            Check(Call(0x62a9f0,{P(&copy),0,0,0,P(&assigned)})==P(&assigned));
            Check(copy.start!=assigned.start && copy.start!=set.start);
            for (auto* v:{&copy,&assigned}) {
                Check(v->link==P(v) && v->previous==P(v) && v->end-v->start==end-P(a));
                Check(!std::memcmp(a,reinterpret_cast<void*>(v->start),end-P(a)));
            }
            for (U fn:{0x81a520u,0x81aee0u}) {
                entityset32::Set slot;
                Call(fn,{0,0,P(&assigned)},{P(&slot)});
                Check(slot.link==P(&slot) && slot.previous==P(&slot) && slot.start!=assigned.start);
                Check(slot.end-slot.start==end-P(a));
                Check(!std::memcmp(a,reinterpret_cast<void*>(slot.start),end-P(a)));
            }
            entityset32::Set other;
            Check(Call(0x62aaf0,{0,0,P(&assigned),0,P(&other)})==P(&other));
            Check(other.end-other.start==end-P(a));
        }
        U result[5]{};
        Check(Call(0x781c90,{0,P(vm.wrapper)},{P(&set),P(result)})==P(result));
        blueprint32::Set(vm.Get(),result,"out");
        blueprint32::Run(vm,collect);
        std::printf("%s",blueprint32::Result(vm).c_str());
        Call(0x41f710,{0,P(result)});
        for (auto& actor:actors) Call(0x41f710,{0,actor.Entity()+0x20});
    }
    void Save(FILE* f) {
        for (U i=0;i<=types;++i) {
            U target=i<types?P(sets+i):0;
            U ref[2]{};
            Check(Call(0x782dd0,{target,0,0,0,P(ref)})==P(ref));
            Check(ref[0]==target && ref[1]==setTypes[0]);
        }
        Writer w(f);
        Bind(P(&w),false);
        for (U i=0;i<types;++i) w.Write(setTypes[i],sets+i);
        w.Write(outer,entries);
    }
    void Load(FILE* f) {
        Reader r(f);
        Bind(P(&r),true);
        for (U i=0;i<types;++i) r.Read(setTypes[i],sets+i);
        r.Read(outer,entries);
    }
};
} // namespace entityset

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return entityset::Cases<entityset::Original>(argc>1?std::atoi(argv[1]):256,"entityset32.tmp");
}
