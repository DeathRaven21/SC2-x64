#include "sim_unit_map.h"
#include "ai_brain_lua.h"
#include "unit_runtime.h"
#include "../aiunits_fixture.h"

namespace aiunits {
using namespace aibrain32;
struct Set {
    U prev=P(this),next=P(this),start=P(items),finish=P(items),cap=P(items+4),original=P(items);
    U items[4]{};
    void Add(U value) {
        Check(finish<cap);
        Word(finish)=value;
        finish+=4;
    }
};
static_assert(sizeof(Set)==40);
struct Queue {
    U pad[4]{},start=P(command),finish=P(command),command[2]{};
};
struct Original {
    script32::State vm;
    Sim sim;
    Brain self;
    U armyData[0x308/4]{0x137c9bc};
    unitmap32::DB<count> db;
    Blueprint bp[8]{};
    unit32::Unit units[count];
    Queue queues[count];
    Set sets[6];
    std::string lookups;
    static inline Original* current=nullptr;
    static U __thiscall At(void*,U ordinal) {
        current->lookups+=std::to_string(ordinal)+",";
        U n=aiunits::Lookup(ordinal);
        return n<8 ? P(current->bp+n) : 0;
    }
    static U __thiscall FindBp(void*,stats32::Text* name) {
        std::string key(name->c_str(),name->size);
        current->lookups+=key+",";
        U n=aiunits::Find(key);
        return n<8 ? P(current->bp+n) : 0;
    }
    Original() {
        current=this;
        Apply(vm);
        blueprint32::Run(vm,init);
        self.Attach(vm,"brain");
        self.At(0x34)=P(armyData);
        self.At(0xcc)=P(&sim);
        sim.rules.vt[7]=P(reinterpret_cast<void*>(At));
        sim.rules.vt[15]=P(reinterpret_cast<void*>(FindBp));
        sim.data[0x9cc/4]=P(&db);
        armyData[2]=army;
        armyData[0x268/4]=P(&sim);
        armyData[0x2f4/4]=P(sets);
        armyData[0x2f8/4]=armyData[0x2fc/4]=P(sets+6);
        armyData[0x300/4]=32;
        armyData[0x304/4]=37;
        for (U i=0;i<8;++i) {
            std::strcpy(bp[i].id.small,ids[i]);
            bp[i].id.size=U(std::strlen(ids[i]));
            bp[i].id.capacity=15;
            bp[i].ordinal=32+i;
        }
        for (U j=0;j<count;++j) {
            auto& u=units[j];
            Word(u.Obj()+0x198)=db.nodes[j].key=Id(j);
            Word(u.Obj()+0x19c)=P(bp+index[j]);
            db.nodes[j].value=u.Entity();
            if (j && j+1<count) sets[index[j]].Add(u.Entity());
            Get(P(vm.wrapper),u.words+10,Name(j).c_str());
        }
        PutCategory(vm,sim.rules,"all",{32,33,34,35,36,37});
        PutCategory(vm,sim.rules,"some",{32,33});
        PutCategory(vm,sim.rules,"empty",{});
        PutCategory(vm,sim.rules,"same",{32,170});
        PutCategory(vm,sim.rules,"extra",{30,35,36,38,170,269});
        U iterator[3]{};
        Call(0x7b13f0,{0,0,0,0,P(iterator),P(armyData)});
        for (U j=1;j+1<count;++j) {
            Check(iterator[2]==units[j].Obj());
            Call(0x7b1460,{0,0,0,0,P(iterator)});
        }
        Check(!iterator[2]);
        Check(!vm.Top());
    }
    ~Original() {
        for (auto& u:units) Release(u.words+10);
        current=nullptr;
    }
    void Step(U i) {
        lookups.clear();
        float position[]{X(i),Y(i)};
        Call(0x80b6f0,{0,P(armyData)},{P(position)});
        armyData[0x1f4/4]=U(Ticks(i));
        for (U j=0;j<count;++j) {
            U f=Flags(i,j);
            auto& u=units[j];
            Word(u.Obj()+0x18c)=(f&1)|((f&2)<<7);
            Word(u.Obj()+0x1a8)=(f&4)<<6;
            auto& q=queues[j];
            Word(u.Obj()+0x75c)=(f&24) ? P(&q):0;
            q.finish=q.start+((f&16)?8:0);
            q.command[0]=(f&8)?P(this)+4:0;
            Check((Call(0x79a5f0,{u.Obj()})&255)==U((f&24)!=24));
        }
        blueprint32::Run(vm,"sample("+std::to_string(i)+")");
        std::printf("%u %s %s\n",i,Result(vm).c_str(),lookups.c_str());
    }
};
} // namespace aiunits
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    aibrain32::Bind(0x106cfd0,0x106cfe0);
    aibrain32::Bind(0x106d050,0x106d080);
    Call(0x106d090);
    Call(0x106d420);
    aibrain32::Describe();
    return aiunits::Run<aiunits::Original>(argc,argv);
}
