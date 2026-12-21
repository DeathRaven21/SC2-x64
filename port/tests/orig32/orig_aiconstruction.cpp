#include "ai_brain_lua.h"
#include "catalog_tree.h"
#include "unit_runtime.h"
#include "statvalues.h"
#include "../aiconstruction_fixture.h"

namespace {
using namespace aibrain32;
using namespace aiconstruction;
struct Driver {
    script32::State vm;
    Sim sim;
    rulecatalog::Tree tree;
    U catalog[3]{},bp[ids.size()][24]{},storage[13]{},object=0,calls=0;
    inline static Driver* current=nullptr;
    static U __thiscall Units(void*) {
        ++current->calls;
        return P(current->catalog);
    }
    explicit Driver(int trial) {
        current=this;
        sim.rules.vt[10]=P(reinterpret_cast<void*>(Units));
        sim.data[0x8dc/4]=P(vm.wrapper);
        for (unsigned i=0;i<ids.size();++i) {
            stats32::Init(*reinterpret_cast<stats32::Text*>(bp[i]+2),ids[i]);
            if (trial%13) tree.Add(Key(trial,i),bp[i]);
        }
        tree.Finish(P(catalog));
        U copy[3]{};
        Check(Call(0x812840,{},{P(copy),P(catalog)})==P(copy));
        Check(copy[1]!=catalog[1] && copy[2]==catalog[2]);
        if (copy[2]) {
            Check(Word(copy[1])!=Word(catalog[1]));
            Check(Word(Word(copy[1])+0x28)==Word(Word(catalog[1])+0x28));
        }
        Call(0x5bbbb0,{P(copy)});
        Check(!copy[1] && !copy[2]);
        if (trial%3==0) {
            object=Call(0x90b370,{},{P(storage)});
            Word(object+4)=P(&sim);
        } else if (trial%3==1) object=Call(0x90b950,{},{P(storage),P(&sim)});
        else object=Call(0x90c580,{},{P(&sim)});
        Check(Word(object)==0x1387f18 && Word(object+4)==P(&sim) && !Done() && !Size() && !Factions() && !Count());
    }
    ~Driver() {
        Call(0x90b9f0,{},{object});
        if (object!=P(storage)) Call(0xbbc8a0,{},{object});
        for (auto& item:bp) Call(0x4034a0,{0,P(item)+8});
        current=nullptr;
    }
    U Done() const { return Word(object+0x30)&255; }
    U Size() const { return Word(object+0x10); }
    U Factions() const { return (Word(object+0x1c)-Word(object+0x18))/12; }
    U Count() const { return Word(object+0x2c); }
    U Index(U i) const {
        unit32::Unit u;
        Word(u.Obj()+0x19c)=P(bp[i]);
        return Call(0x90c290,{0,u.Obj()});
    }
    std::string Read(const std::string& script) {
        Run(vm,script);
        Call(0x90bac0,{},{object});
        Check(!vm.Top());
        return Result(vm);
    }
    U Find(const char* key) const {
        stats32::Text name{};
        stats32::Init(name,key);
        auto* w=reinterpret_cast<U*>(&name);
        U found=Call(0x90c140,{0,0,0,0,0,object},{w[0],w[1],w[2],w[3],w[4],w[5],w[6]});
        for (unsigned i=0;i<ids.size();++i) if (P(bp[i])==found) return i+1;
        Check(!found);
        return 0;
    }
    std::string Build(const char* key,U faction) const {
        stats32::Text name{},out{};
        stats32::Init(name,key);
        auto* w=reinterpret_cast<U*>(&name);
        Check(Call(0x90c1d0,{0,0,0,0,0,P(&out)},{object,w[0],w[1],w[2],w[3],w[4],w[5],w[6],faction})==P(&out));
        return stats32::Take(out);
    }
};
} // namespace

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 1;
    script32::Runtime runtime;
    aibrain32::Setup();
    blueprint32::Check(bvser32::Word(0x146f234)==0x8128af && bvser32::Word(0x14618b4)==0x8162a0);
    aiconstruction::Cases<Driver>(argc>1 ? std::atoi(argv[1]):128);
}
