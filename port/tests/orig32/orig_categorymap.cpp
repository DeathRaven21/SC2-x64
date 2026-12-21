#include "entity_category.h"
#include "../categorymap_fixture.h"

namespace catmaptest {
using bvser32::Word;
using category32::Category;
struct Rules : rules32::Rules {
    blueprint32::Blueprint temp{};
    Rules() : rules32::Rules(0x70) { vt[7]=P(reinterpret_cast<void*>(AtOrdinal)); }
    static U __thiscall AtOrdinal(Rules* r,int ordinal) {
        r->temp.ordinal=catmaptest::Resolve(ordinal);
        return P(&r->temp);
    }
};
struct Original {
    Rules rules;
    alignas(8) U map[16]{};
    U head=0;
    Original() {
        Check(Call(0x605b90,{0,0,0,0,0,P(&rules)},{P(map)})==P(map));
        head=map[1];
        Check(head && map[4]==P(&rules) && map[14]==P(&rules) && !map[2]);
    }
    void Erase(U first,U last) {
        U it=0;
        Check(Call(0x5d3170,{0,0,0,0,P(map),P(&it)},{first,last})==P(&it) && it==last);
    }
    ~Original() {
        U end=Word(head+8);
        U first=end;
        for (U i=0;i<map[2]-2;++i) Call(0x607990,{0,0,P(&first)});
        Erase(first,end);
        Check(map[2]==2);
        Erase(Word(head),head);
        Check(!map[2] && Word(head)==head && Word(head+8)==head);
        Call(0xbbc8a0,{},{head});
    }
    void Add(const std::string& key,U id) {
        reftest::Text name;
        name.assign(key.data(),key.size());
        rules.temp.ordinal=int(id);
        Call(0x606020,{0,P(map)},{P(&name),P(&rules.temp)});
    }
    void Validate(const std::vector<std::string>& keys) {
        Check(map[2]==keys.size());
        Check(Call(0x5bfb90,{Word(head+4)})==Word(head));
        Check(Call(0x5d43e0,{Word(head+4)})==Word(head+8));
        U p=head;
        for (U i=0;i<keys.size();++i) {
            Call(0x607990,{0,0,P(&p)});
            Check(p!=head);
            U result[2]{};
            Check(Call(0x606ba0,{},{P(map),P(result),p+16})==P(result));
            Check(result[0]==p && !result[1] && map[2]==keys.size());
        }
        Check(p==Word(head));
        U node=Call(0x607980);
        Check(node);
        Call(0x606e60,{0,0,0,0,0,p+0x30},{node+0x10,p+0x10});
        Call(0x5d4470,{node});
        Call(0xbbc8a0,{},{node});
    }
    void Print(Category& c) { Show(c.helper==P(&rules),c.first,c.begin,c.end); }
    void Lookup(const std::string& key) {
        reftest::Text name;
        name.assign(key.data(),key.size());
        U node=0;
        Call(0x606d10,{P(&name),0,0,0,P(map)},{P(&node)});
        Check(node);
        Print(*reinterpret_cast<Category*>(node==head ? P(map)+0x10:node+0x30));
    }
    void Parse(const char* text) {
        Category c{};
        Check(Call(0x605c90,{},{P(map),P(&c),P(text)})==P(&c));
        Print(c);
        c.Reset();
    }
};
} // namespace catmaptest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    blueprint32::Register();
    rules32::RegisterRules();
    return catmaptest::Run<catmaptest::Original>(argc,argv);
}
