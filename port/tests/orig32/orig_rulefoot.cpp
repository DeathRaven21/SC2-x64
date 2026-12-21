#include "blueprint.h"
#include "../rulefoot_fixture.h"

namespace rulefoot {
using namespace blueprint32;
struct Value { Data data; stats32::Text name; int index; };
struct Node { Node *next,*previous; Value value; };
struct List { U proxy; Node* sentinel; U count; };
static_assert(sizeof(Value)==48 && sizeof(Node)==56 && sizeof(List)==12);
struct Fixture {
    script32::State vm;
    struct State { U raw[20]{0x135e86c}; List entries; } rules;
    Node root{&root,&root,{}};
    Fixture() {
        Word(P(OrigTlsBlock())+4)=P(&rules);
        rules.entries={0,&root,0};
        Call(0x1066540);
        Call(0x5acf10);
        const auto* binder=reinterpret_cast<const char* const*>(0x18d2ea0);
        std::printf("%s %s %s\n",binder[2],binder[1],binder[3]);
        Call(0x500e80,{0x1528284,0,0,0,0,P(vm.wrapper)});
        Check(Call(0x5acc40,{0,P(&rules)})==P(&rules.entries));
    }
    ~Fixture() { Clear(); Word(P(OrigTlsBlock())+4)=0; }
    void Apply(const std::string& input) { blueprint32::Run(vm,input); }
    void SetInput() {
        U table[5]{};
        Call(0x46f450,{0,P(table)},{P(vm.wrapper),U(-1)});
        Call(0x426690,{},{vm.Get(),1});
        Set(vm.Get(),table,"input");
        Release(table);
    }
    void Clear() { Call(0x566d30,{},{P(&rules.entries)}); }
    void Print() {
        for (auto* p=root.next;p!=&root;p=p->next) {
            floats::Print(p->value.data);
            std::printf("%s.%d ",p->value.name.c_str(),p->value.index);
        }
    }
    int Find(const Data& q,const char* name) {
        auto* v=reinterpret_cast<Value*>(Call(0x5b5b30,{0,P(&rules)},{P(&q),P(name)}));
        return v ? v->index : -1;
    }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv)) || !OrigTlsBlock()) return 2;
    script32::Runtime runtime;
    blueprint32::Register();
    return rulefoot::Run<rulefoot::Fixture>(argc,argv);
}
