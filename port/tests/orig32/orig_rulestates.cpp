#include "rules_states.h"
#include "../rulestates_fixture.h"

namespace rulestates {
using namespace states32;
struct Driver {
    U rules=Make("__active_mods={{value=19}}");
    script32::State children[8];
    Driver() {
        for (auto& child:children) Prepare(child);
        reftest::Text name;
        name.assign("ALL",3);
        Blueprint bp{};
        Call(0x606020,{0,Word(rules+0x1ec)},{P(&name),P(&bp)});
    }
    ~Driver() { Drop(rules); }
    void Attach(unsigned n) {
        auto& state=children[n];
        Call(0x5b4d60,{0,rules},{P(state.wrapper)});
        blueprint32::Run(state,"assert(type(__blueprints)=='table' and next(__blueprints)==nil) "
                               "assert(__active_mods[1].value==19 and not EntityCategoryEmpty(categories.ALL)) "
                               "__active_mods[1].value=20");
    }
    void Detach(unsigned n) {
        auto& state=children[n];
        Call(0x5b5a00,{0,rules},{P(state.wrapper)});
        blueprint32::Run(state,"assert(__blueprints==nil and categories.ALL and __active_mods[1].value==20)");
    }
    void Apply(U id,U serial) { states32::Apply(rules,id,Input(id,serial)); }
    void CheckLatest(U id,U serial) {
        U object[5]{},copy[5]{};
        Get(Wrapper(rules),object,"input");
        Require(Call(0x5bae90,{0,0,0,0,P(copy),P(object)})==P(copy));
        Release(object);
        Set(State(rules),copy,"copy");
        Release(copy);
        runtime32::Run(rules,"assert(copy==input) local t=__blueprints["+std::to_string(id)+"] "
                  "assert(t==input and t.Description=='revision"+std::to_string(serial)+"')");
    }
    void Helpers() {
        auto& source=*List(rules).first;
        Entry a{},b{},c{};
        Call(0x5d5a50,{0,P(&source)},{P(&a)});
        Require(a.size==source.size && a.head!=source.head);
        Require(Call(0x5cb0f0,{P(a.head->parent)})==P(a.head->right));
        Require(Call(0x5cb110,{P(a.head->parent)})==P(a.head->left));
        Call(0x5acb70,{a.wrapper,0,0,0,P(&b)});
        Require(Call(0x5d5260,{P(&a)},{P(&b)})==P(&b));
        Require(Call(0x5d5260,{P(&b)},{P(&b)})==P(&b));
        Require(a.size==b.size && a.head!=b.head);
        while (a.size>4) {
            Node* first=a.head->left;
            Node* last=first;
            Node* result=nullptr;
            for (U n=0;n<3;++n) Call(0x5cd660,{0,0,P(&last)});
            Call(0x5bfc00,{0,0,0,0,P(&a.proxy),P(&result)},{P(first),P(last)});
            Require(result==last);
        }
        Call(0x5acb70,{0,0,0,0,P(&c)});
        Call(0x5cfd70,{},{P(&a),P(&a+1),P(&c)});
        Require(c.wrapper==a.wrapper && c.size==a.size);
        States scratch{};
        scratch.first=scratch.last=reinterpret_cast<Entry*>(Call(0x5cfee0,{0,8}));
        scratch.end=scratch.first+8;
        for (auto p:{&b,&a,&b}) Call(0x5bfe20,{},{P(&scratch),P(scratch.last),P(p)});
        Call(0x5bfe20,{},{P(&scratch),P(scratch.first+1),P(&c)});
        for (auto p=scratch.first;p!=scratch.last;++p) Print(*p);
        Call(0x5b7f50,{0,0,0,0,P(&scratch)});
        Require(!scratch.first && !scratch.last && !scratch.end);
        Call(0x5b5360,{P(&a)});
        Call(0x5d5380,{P(&b)});
        Call(0x5bb930,{P(&c.proxy)});
        Require(!a.head && !b.head && !c.head);
    }
    void Trace() {
        auto& states=List(rules);
        for (auto p=states.first;p!=states.last;++p) {
            unsigned index=0;
            while (index<8 && P(children[index].wrapper)!=p->wrapper) ++index;
            Require(index<8);
            std::printf("%u/",index);
            Print(*p);
        }
        std::putchar(' ');
        Require(!Word(rules+0x34));
    }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    states32::Install();
    unsigned state=Call(0x5d6130,{},{Call(0xefe00e,{},{32})});
    Call(0x5b7d70,{P(&state)});
    for (unsigned f:{0x5cff40u,0x5d0000u,0x5d0270u,0x5d24f0u})
        rulestates::Require(Call(f,{39})==39);
    rulestates::Require(Call(0x5c4dc0)==0xfffffff);
    return rulestates::Run<rulestates::Driver>(argc>1 ? std::atoi(argv[1]) : 64);
}
