#include "army_research.h"
#include "research_queue.h"
#include "unit_runtime.h"
#include "../airesearch_fixture.h"

namespace airesearch {
using namespace aibrain32;
struct Set {
    U prev=P(this),next=P(this),begin=P(items),end=P(items),cap=P(items+4),original=P(items);
    U items[4]{};
    void Add(U entity) { Check(end<cap);Word(end)=entity;end+=4; }
};
struct Original {
    script32::State vm;
    Brain self;
    Stats stats{self};
    rules32::Rules rules{0x3c};
    research32::World world{vm};
    U army=world.entries[1];
    armyresearch32::Data data{army};
    research32::Queue queue;
    unit32::Unit units[6];
    Set sets[3];
    Blueprint bp[3]{};
    static inline Original* current=nullptr;
    static U __thiscall At(void*,U index) {
        Check(index>=32 && index<=34);
        return P(current->bp+(index-32));
    }
    static U __thiscall Parse(void* rules,category32::Category* out,const char* name) {
        out->Init();
        out->helper=P(rules);
        U mask=Categories(name);
        for (U j=0;j<3;++j) if (mask&(1u<<j)) out->Add(32+j);
        return P(out);
    }
    Original() {
        current=this;
        Apply(vm);
        blueprint32::Run(vm,init);
        self.Attach(vm,"brain");
        self.At(0x34)=army;
        self.At(0xcc)=world.sim;
        Word(army+0x26c)=P(&self);
        Word(army+0x2b4)=P(&stats);
        Word(army+0x2f4)=P(sets);
        Word(army+0x2f8)=Word(army+0x2fc)=P(sets+3);
        Word(army+0x300)=32;
        Word(army+0x304)=34;
        Word(world.sim+0x8cc)=P(&rules);
        rules.vt[7]=P(reinterpret_cast<void*>(At));
        rules.vt[0xcc/4]=P(reinterpret_cast<void*>(Parse));
        queue.Init(army);
        armyresearch32::Load(army);
        Check(data.Count()==5);
        for (U j=0;j<6;++j) {
            auto& unit=units[j];
            Call(0x4fb060,{},{unit.Entity()});
            unit32::SetupEntity(unit.Entity(),true);
            scripttask32::Attach(vm,unit.Entity(),("u"+std::to_string(j)).c_str());
            Word(unit.Obj()+0x198)=j+1;
            Word(unit.Obj()+0x19c)=P(bp+j/2);
            bp[j/2].ordinal=32+j/2;
            sets[j/2].Add(unit.Entity());
        }
        Check(!vm.Top());
    }
    ~Original() {
        for (auto& unit:units) Call(0x4fb400,{},{unit.Entity()});
        current=nullptr;
    }
    void Step(U i) {
        for (U j=0;j<6;++j) {
            auto u=units[j].Obj(),flags=Flags(i,j);
            Word(u+0x18c)=(flags&1)|((flags&2)<<7);
            Word(u+0x1a8)=(flags&4)<<6;
        }
        for (U key=0;key<data.Count();++key) {
            auto def=data.Find(key);
            Word(def)=Level(i,key);
            Word(def+4)=Status(i,key);
        }
        blueprint32::Run(vm,"exercise("+std::to_string(i)+")");
        if (i%3==1) Call(0x810210,{0,army});
        if (i%3==2) Call(0x810340,{0,army});
        blueprint32::Run(vm,"finish()");
        std::printf("%s ",Result(vm).c_str());
        auto item=Call(0x64fbe0,{0,P(&stats)},{P(learned)});
        Show(Word(item+0x24));
        for (U key=0;key<data.Count();++key) {
            U def=data.Find(key);
            Show(Word(def));Show(Word(def+4));
        }
        Show(Word(data.changes+8));
        armyresearch32::Walk(data.changes,[](U id,U value) {
            Show(id);Show(Word(value));Show(Word(value+4));
        });
        U copy[3]{};
        armyresearch32::InitMap(P(copy),false);
        U head=Word(data.changes+4);
        Call(0x817d80,{0,data.changes,P(copy)});
        Check(copy[1]==head && !Word(data.changes+8));
        Call(0x817d80,{0,P(copy),data.changes});
        Check(Word(data.changes+4)==head && !copy[2]);
        armyresearch32::ReleaseMap(P(copy),false);
        armyresearch32::ClearMap(data.changes,false);
        Show(queue.values.Size());
        for (U j=0;j<queue.values.Size();++j) {
            U c=queue.Get(j);
            for (U offset=0x40;offset<0x58;offset+=4) Show(Word(c+offset));
        }
        queue.Clear();
        research32::Frame frame;
        world.Advance(frame,false);
        U digest[4]{};
        world.Digest(digest);
        for (U v:digest) Show(v);
    }
};
static void __cdecl Log(const char* format,const char* name) {
    char line[512]{};
    if (!std::strncmp(format,"HasResearchedTechnology",23)) {
        std::snprintf(line,sizeof line,format,name);
        std::printf("[%s] ",line);
    }
}
} // namespace airesearch
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    armyresearch32::Prepare();
    using bvser32::Word;
    if (Word(0x145b1e8)!=0x817d31 ||
        std::strcmp(reinterpret_cast<const char*>(Word(0x145b1e0)+8),".?AVruntime_error@std@@"))
        std::abort();
    unit32::RegisterUnits(false);
    research32::RegisterTypes();
    Call(0xb661b0);
    aibrain32::Bind(0x106d430,0x106d480);
    aibrain32::Describe();
    HookJump(0xb7d2b0,reinterpret_cast<void*>(airesearch::Log));
    int rc=airesearch::Cases<airesearch::Original>(argc>1 ? std::atoi(argv[1]):256);
    Call(0x109bca0);Call(0x109bc40);Call(0x109bbb0);
    return rc;
}
