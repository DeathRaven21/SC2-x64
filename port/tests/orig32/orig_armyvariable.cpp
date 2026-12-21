#include "army_variable.h"
#include "vector_length.h"
#include "blueprint_types.h"
#include "../armyvariable_fixture.h"

namespace armyvariable {
using namespace bvser32;
using army32::Variable;
static U variableType,armyType,blueprintType;

struct Original {
    rules32::Rules rules{0x9c};
    ability32::Ability bp{};
    U root[2]{P(&bp),blueprintType};
    army32::Army src,dst;
    Variable restored{};
    U storage[4]{};
    static void Init() {
        blueprintType=ability32::RegisterAbility();
        army32::RegisterVariables();
        Call(0xb661b0);
        variableType=bptest::Describe(0x153cc38,0x1e0);
        armyType=bptest::Describe(0x153cc60,0x260);
    }
    static void Finish() {
        for (U t:{armyType,variableType}) bptest::ReleaseType(t);
        for (auto f:{0x10a2e60,0x10a2e00,0x10a2dd0,0x10a2d70}) Call(f);
        army32::ReleaseConstants();
        army32::ReleaseAbilities();
        for (auto f:{0x10a45a0,0x10a4570,0x10a4510,0x10a44e0,0x10a4480,0x10a4450,0x10a4440,
                    0x109dcb0,0x109dc80,0x109dc20,0x10a1950}) Call(f);
        ability32::EndTypes();
        vector32::CheckLengthError(0x6217c0);
    }
    Original() {
        bp.Init(rules,"test");
        restored.Init();
        restored.Flag(0x10d,true);
        restored.Flag(0x10e,true);
        restored.Add(0x118,511);
        restored.SetName("overwritten by archive");
    }
    ~Original() {
        Call(0x621720,{storage[1],0,0,0,0,storage[2]});
        Call(0xbbc8a0,{},{storage[1]});
        restored.Destroy();
        Call(0x547410,{0,P(&bp)},{0});
    }
    void Populate(const Sample& s) {
        Variable& v=src.variable;
        src.constants[0]=s.i;
        Call(0x405770,{0,P(&src)+4},{P("army"),4});
        Call(0x405770,{0,P(&src)+0x20},{P(s.name.c_str()),U(s.name.size())});
        src.constants[15]=s.Flag(0);
        s.Economy(v.words);
        unsigned offsets[]{0x54,0xb8,0x10c,0x10d,0x10e,0x10f,0x160};
        for (U k=0;k<7;++k) v.Flag(offsets[k],s.Flag(1+k));
        U sets[]{0x58,0x78,0x98,0xc0,0x118,0x140};
        s.PopulateSets([&](U k,U id){v.Add(sets[k],id);});
        for (U i=0;i<3;++i) v.words[0xe0/4+i]=s.Value(30+i);
        v.SetName(s.name);
        v.words[0x108/4]=s.Value(33);
        v.words[0x110/4]=s.i&1?P(&rules):0;
        v.words[0x138/4]=s.i&2?P(&rules):0;
        for (U i=0;i<10;++i) v.words[0x164/4+i]=i==2?s.Value(34):Bits(s.Number(i+40));
        if (s.Signals()) v.words[0x164/4]=v.words[0x180/4]=Sample::signal;
        v.SetCount(s.Count());
        for (U k=0;k<s.Count();++k) {
            auto& item=v.Ability(k);
            item.bp=k&1?P(&bp):0;
            item.activation=int(s.Value(k));
            item.uses=int(s.i+k);
            stats32::Init(item.name,s.name.c_str());
        }
        // Copy twice by the placement wrappers, then force vector relocation.
        Call(0x61c560,{},{P(storage),2});
        for (U thunk:{0x61d640,0x61d920}) {
            Call(thunk,{0,P(&v)},{storage[2]});
            storage[2]+=sizeof(Variable);
        }
        Call(0x61c560,{},{P(storage),1});
        Call(0x61c560,{},{P(storage),3+s.i%5});
        Check(storage[2]==storage[1]+2*sizeof(Variable) && storage[3]==storage[1]+(3+s.i%5)*sizeof(Variable));
        auto& copy=*reinterpret_cast<Variable*>(storage[1]);
        Check(!std::memcmp(v.words,copy.words,84));
        if (s.Signals()) Check(copy.words[0x164/4]==Sample::quiet && copy.words[0x180/4]==Sample::quiet);
        Check(v.words[0x190/4]!=copy.words[0x190/4]);
        if (s.Count()) {
            copy.Ability(0).uses=64;
            Check(v.Ability(0).uses==int(s.i));
        }
        copy.SetName("independent allocation");
    }
    template<class Archive> void Bind(Archive& a,U fn) {
        rules.Bind(a);
        if (fn==0xb67050) Call(fn,{P(root),0,0,0,0,P(&a)});
        else Call(fn,{0,0,0,0,0,P(&a)},{P(root)});
    }
    void Write(FILE* file,int version,bool first) {
        Writer w(file);
        Bind(w,0xb67050);
        w.Write(armyType,first?&src:&dst);
        if (first) {
            w.Write(armyType,&dst);
            w.Write(variableType,reinterpret_cast<void*>(storage[1]));
            Call(Word(variableType+20),{},{P(&w),storage[1]+sizeof(Variable),U(version),0});
        } else w.Write(variableType,&restored);
    }
    void Read(FILE* file,int version) {
        Reader r(file);
        Bind(r,0xb668c0);
        r.Read(armyType,&dst);
        army32::Army blank;
        r.Read(armyType,&blank);
        Check(blank.variable.words[0x170/4]==Bits(100.f) && blank.variable.words[0x17c/4]==Bits(1.f));
        Check(blank.variable.Flag(0xb8) && blank.variable.Flag(0x10f));
        r.Read(variableType,&blank.variable);
        Call(Word(variableType+28),{},{P(&r),P(&restored),U(version),0});
        Check(restored.Flag(0x10d)==(version<=1 || src.variable.Flag(0x10d)));
        Check(restored.Flag(0x10e)==(version<=2 || src.variable.Flag(0x10e)));
        Check(restored.words[0x110/4]==(version>0?src.variable.words[0x110/4]:0));
    }
};
} // namespace armyvariable

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return armyvariable::Cases<armyvariable::Original>(argc>1?std::atoi(argv[1]):192,"armyvariable32.tmp");
}
