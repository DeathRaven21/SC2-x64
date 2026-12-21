#include "army_research.h"
#include "statvalues.h"
#include "../armyresearch_fixture.h"

namespace armyresearch {
using namespace armyresearch32;
struct Original {
    script32::State vm;
    aibrain32::Sim sim;
    U raw[0x320/4]{0x137c9bc};
    U army=P(raw);
    armyresearch32::Data data{army};
    U changes[3]{};

    static U __thiscall Parse(void* rules,category32::Category* out,const char* name) {
        out->Init();
        out->helper=P(rules);
        Verify(out->Add(Ordinal(name)));
        return P(out);
    }
    Original() {
        U blank[12]{};
        Verify(Call(0x80adb0,{0,0,0,0,P(blank)})==P(blank));
        Verify(!blank[0] && !blank[1] && blank[3] && !blank[4] && !blank[10]);
        Call(0x80adf0,{P(blank+2)});
        Verify(!blank[3] && !blank[4]);
        aibrain32::Apply(vm);
        sim.data[0x8dc/4]=P(vm.wrapper);
        sim.rules.vt[0xcc/4]=P(reinterpret_cast<void*>(Parse));
        Word(army+0x268)=P(&sim);
        Check(Call(0x80bcd0,{0,army})==data.definitions);
        Call(0xb7f3f0,{P(&sim)+0x58});
        InitMap(P(changes),false);
        blueprint32::Run(vm,init);
    }
    ~Original() { ReleaseMap(P(changes),false); }
    void Data(FILE* fp) {
        std::string path,kind;
        Verify(bpdata::Read(fp,vm.Get(),path,kind) && kind=="ResearchDefinitions");
        U table[5]{};
        Call(0x46f450,{0,P(table)},{P(vm.wrapper),U(-1)});
        Call(0x426690,{},{vm.Get(),1});
        Set(vm.Get(),table,"definitions");
        Release(table);
    }
    void Load() {
        armyresearch32::Load(army);
        Verify(!vm.Top());
    }
    U Count() const { return data.Count(); }
    void Sample(int i) { blueprint32::Run(vm,"sample("+std::to_string(i)+")"); }
    void Update(U id,U mask,bool enable,U value) {
        data.Update(id,mask,enable,value);
        Show(Call(0x810120,{0,army},{id,mask})&255);
        Show(Call(0x810120,{0,army},{id,mask|2})&255);
    }
    void Swap() {
        Call(0x80ffe0,{0,army},{P(changes)});
        Show(changes[2]);
        Walk(P(changes),[](U id,U value) {
            Show(id);Show(Word(value));Show(Word(value+4));
        });
    }
    void Describe() {
        Verify(!data.Find(~0u));
        Walk(data.definitions,[&](U key,U def) {
            Verify(data.Find(key)==def);
            auto& name=*reinterpret_cast<stats32::Text*>(def+20);
            Show(key);std::printf("%s ",name.c_str());Show(Word(def));Show(Word(def+4));
            Show(Call(0x80fb80,{0,army},{P(&name)})&255);
            Show(Word(def+16));
            Walk(def+8,[&](U,U value) {
                U cats=value+8; // The aligned pair begins at node +0x10.
                Show(Word(value));
                Check(Word(cats)==P(&sim.rules));
                Show(Call(0x401460,{~0u,0,0,0,0,cats+8}));
            });
        });
    }
    void ReleaseDefinitions() {
        U map=data.definitions,h=Word(map+4);
        while (U count=Word(map+8)) {
            Check(Call(0x8156d0,{Word(h+4)})==Word(h));
            Check(Call(0x817510,{Word(h+4)})==Word(h+8));
            U it=h;
            for (U j=0;j<=count/2;++j) Call(0x817230,{0,0,P(&it)});
            U mods=it+24,copy[3]{},next=0;
            Check(Call(0x811700,{},{P(copy),mods})==P(copy));
            Check(copy[1]!=Word(mods+4) && copy[2]==Word(mods+8));
            while (copy[2]) {
                auto last=Call(0x814db0,{Word(copy[1]+4)});
                Check(last==Word(copy[1]+8));
                Show(Word(last+16));
                Check(Call(0x816540,{},{P(copy),P(&next),last})==P(&next) && next==copy[1]);
            }
            Call(0x813230,{P(copy)});
            Check(!copy[1] && !copy[2]);
            Show(Word(it+12));
            Check(Call(0x816cb0,{},{map,P(&next),it})==P(&next));
            Show(next==h?~0u:Word(next+12));
        }
        Check(Word(h)==h && Word(h+4)==h && Word(h+8)==h);
    }
    void Done() {
        Call(0x810650,{0,army});
        U digest[4]{};
        Call(0xb7fcd0,{0,0,0,0,P(&sim)+0x58,P(digest)});
        for (U v:digest) Show(v);
        ReleaseDefinitions();
        ClearMap(data.changes,false);
        ClearMap(P(changes),false);
    }
};
} // namespace armyresearch
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    armyresearch32::Prepare();
    using namespace armyresearch32;
    Check(Word(0x146196c)==0x81176f && Word(0x14504ac)==0x814d3f);
    Check(Word(0x1450454)==0x814f04 && Word(0x1494f98)==0x8157d2);
    for (U entry:{0x81d0d0u,0x81d100u}) {
        for (const char* s:{"tech","ability-name-that-needs-an-allocation"}) {
            U item[10]{};
            auto& name=*reinterpret_cast<stats32::Text*>(item+1);
            stats32::Init(name,s);
            Call(entry,{0,0,0,0,entry==0x81d0d0?P(item):P(item+1)});
            Check(name.size==0 && name.capacity==15 && !name.small[0]);
        }
    }
    return armyresearch::Cases<armyresearch::Original>(argc>1 ? std::atoi(argv[1]):256);
}
