#pragma once
#include "rules_runtime.h"
#include "entity_category.h"

namespace states32 {
using namespace runtime32;
inline void Install() {
    blueprint32::Register();
    rules32::RegisterRules();
    category32::RegisterCategory();
    runtime32::Install();
    for (U f:{0x106a3b0,0x106b300,0x106b320,0x106b330,0x106b340,0x106b350,0x106b360}) Call(f);
}
inline void Prepare(script32::State& vm) {
    Call(0x500e80,{0x1528284,0,0,0,0,P(vm.wrapper)});
    Check(vm.Top()==1);
    Call(0x426690,{},{vm.Get(),1});
}

struct Node {
    Node *left,*parent,*right;
    U key;
    unsigned char color,nil;
};
struct Entry { U wrapper,proxy; Node* head; U size; };
struct States { U proxy; Entry *first,*last,*end; };
static_assert(sizeof(Node)==20 && sizeof(Entry)==16);
inline States& List(U rules) { return *reinterpret_cast<States*>(rules+0x40); }
inline void Apply(U rules,U key,const std::string& input) {
    reftest::Text name;
    name.assign("id",2);
    Blueprint bp{};
    Check(Call(0x55b380,{0,P(&name)},{P(&bp),rules})==P(&bp));
    bp.ordinal=int(key);
    Run(rules,input);
    U table[5]{};
    Get(Wrapper(rules),table,"input");
    Call(0x5b46b0,{0,P(table),P(&bp)},{rules});
    Release(table);
    Call(0x547430,{},{P(&bp)});
}
inline void Print(const Entry& entry) {
    Node* p=entry.head->left;
    std::printf("%u:",entry.size);
    for (U k=0;k<entry.size;++k) {
        Check(p!=entry.head && !p->nil);
        std::printf("%u,",p->key);
        Call(0x5cd660,{0,0,P(&p)});
    }
    Check(p==entry.head);
}
}
