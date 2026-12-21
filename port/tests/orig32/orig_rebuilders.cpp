#include "command_list.h"
#include "entity_category.h"
#include "unit_runtime.h"
#include "../rebuilders_fixture.h"

namespace rebuilders {
using bvser32::Word;
struct Set {
    U prev=P(this),next=P(this),start=P(items),end=P(items+4),cap=end,original=start;
    U items[4]{};
};
struct Rules {
    U* vt=methods;
    U methods[51]{},calls=0;
    U blueprints[2][0x100/4]{};
    category32::Category category{};
    static U __thiscall At(Rules* self,U i) {
        Check(i<2);
        return P(self->blueprints[i]);
    }
    static U __thiscall Lookup(Rules* self,const char* name) {
        Check(!std::strcmp(name,"REBUILDER"));
        ++self->calls;
        return P(&self->category);
    }
    Rules() {
        methods[7]=P(reinterpret_cast<void*>(&At));
        methods[50]=P(reinterpret_cast<void*>(&Lookup));
        for (U i=0;i<2;++i) blueprints[i][0x5c/4]=i;
    }
};
struct Builder {
    U* vt=methods;
    U methods[21]{},expected=0;
    Result result;
    static void __thiscall SetSite(Builder* self,const U* pos,U bp) {
        Check(bp==self->expected);
        self->result.Record(*pos);
    }
    Builder() { methods[20]=P(reinterpret_cast<void*>(&SetSite)); }
};
struct Queue {
    U header[4]{},start=P(links),end=start,cap=P(links+orders);
    U links[orders][2]{};
};
struct Original {
    U sim[0x8d0/4]{},army[0x308/4]{0x137c9bc};
    Set groups[2];
    Rules rules;
    Builder builders[actors];
    cmdlist32::Command commands[actors][orders];
    Queue queues[actors];
    unit32::Unit source,units[actors];
    U bp=P(rules.blueprints[0]);
    Original() {
        sim[0x8cc/4]=P(&rules);
        army[0x268/4]=P(sim);
        army[0x2f4/4]=P(groups);
        army[0x2f8/4]=army[0x2fc/4]=P(groups+2);
        army[0x304/4]=1;
        Word(source.Obj()+0x19c)=bp;
        Word(source.Obj()+0x1ac)=P(sim);
        Word(source.Obj()+0x1b0)=P(army);
        for (U j=0;j<actors;++j) {
            Word(units[j].Obj()+0x198)=100+j;
            Word(units[j].Obj()+0x75c)=P(&queues[j]);
            builders[j].expected=bp;
            groups[j/4].items[j%4]=units[j].Entity();
        }
    }
    void Run(const Sample& s) {
        rules.calls=0;
        auto& category=rules.category;
        category.Init();category.helper=P(&rules);
        for (U i=0;i<2;++i) if (s.groups&(1u<<i)) category.Add(i);
        Word(bp+0xdc)=s.sx|(U(s.sz)<<8);
        Word(bp+0xec)=s.sz|(U(s.sx)<<8);
        *reinterpret_cast<unsigned char*>(source.Obj()+0x18f)=s.alternate;
        std::memcpy(&Word(source.Obj()+0xb0),&s.position,12);
        for (U j=0;j<actors;++j) {
            const auto& a=s.data[j];
            U p=units[j].Obj();
            Word(p+0x18c)=a.building|(U(a.dead)<<8);
            *reinterpret_cast<unsigned char*>(p+0x1a9)=a.destroyed;
            Word(p+0x85c)=a.builder ? P(&builders[j]):0;
            builders[j].result={};
            auto& queue=queues[j];
            queue.end=queue.start+a.length*8;
            for (U i=0;i<a.length;++i) {
                auto k=a.kind[i];
                U cmd=commands[j][i].Addr();
                Word(cmd+0x98)=k==WrongOrder ? 22:17;
                Word(cmd+0x5c)=k==WrongBlueprint ? P(rules.blueprints[1]):bp;
                Word(cmd+0x124)=2;
                auto target=s.Target(k);
                std::memcpy(&Word(cmd+0x130),&target,12);
                queue.links[i][0]=k==Expired ? 0:cmd+4;
                Word(cmd+4)=k==Expired ? 0:P(queue.links[i]);
            }
        }
        Call(0x79a7f0,{},{source.Obj()});
        Emit(rules.calls);
        for (U j=0;j<actors;++j) {
            builders[j].result.Show();
            for (U i=0;i<s.data[j].length;++i) {
                auto* link=queues[j].links[i];
                Check(commands[j][i].head==(link[0] ? P(link):0) && !link[1]);
            }
        }
        category.Reset();
    }
};
} // namespace rebuilders
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return rebuilders::Cases<rebuilders::Original>(argc,argv);
}
