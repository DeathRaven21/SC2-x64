#include "army_ability.h"
#include "blueprint_types.h"
#include "../armyability_fixture.h"

namespace armyability {
using namespace bvser32;
using army32::AbilityInfo;
using army32::AbilityVector;
static U bpType,infoType,vectorType,indexed;
static void Trace(const AbilityInfo& a) {
    Show(a.enabled,a.active,a.state,a.activation,a.cooldown,a.uses,a.maxUses,a.name.c_str());
}
static void CheckDefaults(const AbilityInfo& a) {
    Check(a.vt==0x13602b0 && a.activation==-1 && a.cooldown==-1 && !a.state && !a.active &&
          !a.enabled && !a.name.size && a.uses==-1 && a.maxUses==-1);
}

struct Original {
    rules32::Rules rules{0x9c};
    ability32::Ability bp{};
    U root[2]{P(&bp),bpType};
    AbilityInfo source{};
    AbilityVector items;
    static void Init() {
        bpType=ability32::RegisterAbility();
        army32::RegisterAbilities();
        Call(0xb661b0);
        infoType=bptest::Describe(0x153c86c,60);
        vectorType=bptest::Describe(0x153cc7c,16);
        indexed=Call(Slot(vectorType,6),{0,vectorType});
        Check(indexed==vectorType+0x64);
        for (U poison:{0xababababu,0x35353535u}) {
            AbilityInfo tmp{};
            U ref[2]{};
            std::memset(&tmp,int(poison&255),sizeof tmp);
            Call(Word(infoType+0x54),{},{P(ref),P(&tmp)});
            Check(ref[0]==P(&tmp) && ref[1]==infoType && tmp.bp==poison);
            CheckDefaults(tmp);
            Call(Word(infoType+0x5c),{},{P(&tmp)});
            Call(Word(infoType+0x54),{},{P(ref),0});
            Check(!ref[0] && ref[1]==infoType);
            Call(Word(infoType+0x48),{},{P(ref)});
            Check(ref[0] && ref[1]==infoType);
            CheckDefaults(*reinterpret_cast<AbilityInfo*>(ref[0]));
            Call(Word(infoType+0x50),{},{ref[0]});
            Call(Word(infoType+0x50),{},{0});
        }
    }
    static void Finish() {
        bptest::ReleaseType(infoType);
        bptest::ReleaseType(vectorType);
        army32::ReleaseAbilities();
        for (auto f:{0x109dcb0,0x109dc80,0x109dc20,0x10a1950}) Call(f);
        ability32::EndTypes();
    }
    explicit Original(const Sample& s) {
        bp.Init(rules,"test");
        Word(P(&bp)+0x2a4)=s.i%3;
        Word(P(&bp)+0x2ac)=floats::Bits(s.i&1?0.f:.5f);
        Word(P(&bp)+0x2b0)=floats::Bits(s.i&2?.25f:0.f);
        *reinterpret_cast<unsigned char*>(P(&bp)+0x2c2)=s.i&1;
        script32::State vm;
        blueprint32::Run(vm,s.script);
        U settings[5]{};
        blueprint32::Get(P(vm.wrapper),settings,"x");
        reftest::Text name;
        name.assign(s.name.c_str(),s.name.size());
        Check(Call(0x81cf30,{},{P(&source),P(&bp),P(&name),P(settings)})==P(&source));
        blueprint32::Release(settings);
        Check(!vm.Top() && source.bp==P(&bp));
        U result[2]{};
        Call(0x5ffb70,{P(&source),0,0,0,P(result)});
        Check(result[0]==P(&source) && result[1]==infoType);
    }
    ~Original() {
        items.Reset();
        Call(0x601850,{0,0,0,0,P(&source)});
        Call(0x547410,{0,P(&bp)},{0});
    }
    void Timers(int tick) {
        U obj=P(&source);
        for (int k=0;k<4;++k) {
            Trace(source);
            for (int dt:{-1,0,1,3,5,11})
                std::printf("%d",int(Call(Slot(obj,6),{0,obj},{U(tick+dt)})&255));
            Call(Slot(obj,k==1?5:2),{0,obj},{U(tick)});
        }
    }
    void Dump(AbilityVector& v) {
        Check(Call(Slot(indexed,1),{0,indexed},{P(&v)})==v.Size());
        std::printf("(%u %u %d)",v.Size(),v.Capacity(),v.first==v.original);
        for (U i=0;i<v.Size();++i) {
            U ref[2]{};
            Call(Slot(indexed,0),{0,indexed},{P(ref),P(&v),i});
            Check(ref[0]==P(&v[i]) && ref[1]==infoType && v[i].bp==P(&bp));
            Trace(v[i]);
        }
    }
    void Arrays(U trial) {
        items.Resize(trial%5);
        for (U k=0;k<items.Size();++k) {
            CheckDefaults(items[k]);
            Call(0x6016d0,{P(&items[k]),P(&source)},{P(&source)+60});
            items[k].maxUses=int(k);
        }
        AbilityVector copy(items),other;
        other=items;
        other.Resize(items.Size()+6);
        other=copy;
        Dump(other);
        const U pos=trial%2 && items.Size()?1:0;
        Call(0x620040,{P(&other)},{other.first+pos*60,P(&source),P(&source)+60});
        Dump(other);
        Call(0x620040,{P(&other)},{other.last-60,items.first,items.last});
        Dump(other);
        Call(0x620040,{P(&copy)},{copy.first,other.first,other.last});
        Dump(copy);
        items=copy;
        items.Resize(trial%7<items.Size()?trial%7:items.Size());
        Dump(items);
        bptest::Lexical(vectorType,P(&items));
        other.Reset();
        Dump(other);
    }
    void Save(FILE* file) {
        Writer w(file);
        Call(0xb67050,{P(root),0,0,0,0,P(&w)});
        w.Write(infoType,&source);
        w.Write(vectorType,&items);
    }
    void Load(FILE* file) {
        Reader r(file);
        Call(0xb668c0,{0,0,0,0,0,P(&r)},{P(root)});
        U ref[2]{};
        AbilityInfo dest{};
        Call(Word(infoType+0x54),{},{P(ref),P(&dest)});
        r.Read(infoType,&dest);
        Check(dest.bp==P(&bp));
        Trace(dest);
        Call(Word(infoType+0x5c),{},{P(&dest)});
        AbilityVector loaded;
        loaded.Resize(3);
        r.Read(vectorType,&loaded);
        Dump(loaded);
    }
};
} // namespace armyability

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return armyability::Cases<armyability::Original>(argc>1?std::atoi(argv[1]):242,"armyability32.tmp");
}
