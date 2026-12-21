#include "rules_runtime.h"
#include "entity_category.h"
#include "../ruleboot_fixture.h"

namespace ruleboot {
using namespace runtime32;
struct Entry {
    U* vtable;
    U index;
    static U __thiscall Destroy(Entry* item,U flags) {
        Require(flags==1);
        std::printf(" %u",item->index);
        return P(item);
    }
};
struct Driver {
    Entry objects[17]{};
    U control=0,rules;
    explicit Driver(unsigned i) {
        rules=Make(Script(i),Mods(i),i%2 ? P(&control) : 0);
    }
    ~Driver() { Drop(rules); std::putchar('\n'); }
    void Exec(const std::string& code) { runtime32::Run(rules,code); }
    void Add(const char* key,int id) {
        reftest::Text name;
        name.assign(key,std::strlen(key));
        Blueprint bp{};
        bp.ordinal=id;
        Call(0x606020,{0,Word(rules+0x1ec)},{P(&name),P(&bp)});
    }
    void Publish() {
        for (const char* name:{"FIRST","SECOND","missing"}) {
            U cat=Call(0x5b6f90,{0,rules},{P(name)}),begin[3]{},end[3]{};
            Require(Call(0x5bb5b0,{0,0,0,0,P(begin)},{cat})==P(begin));
            Require(Call(0x5bb5e0,{P(end),cat})==P(end));
            Require(begin[0]==rules && end[0]==rules && begin[1]==cat+8 && end[1]==cat+8);
            std::printf("%u %u ",begin[2],end[2]);
        }
        Call(0x5b47a0,{},{rules});
    }
    void Event(const char* path) {
        auto* listener=reinterpret_cast<watch32::Listener*>(rules+4);
        watch32::SendEvent(listener,path,1,997);
        std::printf("%d ",int(Call(0x47e610,{0,0,0,0,P(listener)})&255));
    }
    void Report() {
        U L=State(rules);
        Call(0x46f8c0,{},{L,P("result")});
        auto value=reinterpret_cast<char*>(Call(0x41b060,{},{L,U(-1)}));
        std::printf("%u %u %u %s\n",loads,evictions,Word(rules+0x58),value);
        Call(0x426690,{},{L,1});
        static U methods[]{0,0,P(reinterpret_cast<void*>(Entry::Destroy))};
        for (U i=0;i<loads%17;++i) {
            objects[i]={methods,i};
            U token=P(&objects[i]);
            if (i%3==0) Call(0x5ba610,{P(&token),0,0,0,rules+0x1dc});
            else {
                U index=i%3==1 ? i/2 : i;
                Call(0x5c41e0,{P(&token)},{rules+0x1dc,Word(rules+0x1e0)+4*index});
            }
        }
    }
};
} // namespace ruleboot

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    blueprint32::Register();
    rules32::RegisterRules();
    category32::RegisterCategory();
    runtime32::Install();
    unsigned empty[3]{};
    ruleboot::Require(Call(0x5b38f0,{0,0,0,0,P(empty)})==P(empty) && empty[1] && !empty[2]);
    Call(0x5b3910,{0,0,0,0,P(empty)});
    ruleboot::Require(!empty[1]);
    unsigned values[4]{},element=1;
    Call(0x5ba610,{P(&element),0,0,0,P(values)});
    Call(0x5ba5b0,{0,0,0,0,P(values)});
    ruleboot::Require(!values[1] && !values[2] && !values[3]);
    unsigned category=Call(0xefe00e,{},{64});
    Call(0x605b90,{},{category});
    Call(0x5ba660,{P(&category)});
    for (unsigned f:{0x5acf10,0x5b2f50,0x5b2fe0,0x106a3b0,0x106b300,0x106b320,0x106b330,
                     0x106b340,0x106b350,0x106b360}) Call(f);
    return ruleboot::Run<ruleboot::Driver>(argc>1 ? std::atoi(argv[1]) : 128);
}
