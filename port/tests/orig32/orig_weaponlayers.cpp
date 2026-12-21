#include "entity_category.h"
#include "../weaponlayers_fixture.h"

namespace weaponlayers {
using category32::Category;
using category32::Word;

struct Map {
    U proxy,head,count;
    U Lower(U key,U fn) {
        U node=0;
        Check(Call(fn,{P(&node),P(this)},{P(&key)})==P(&node));
        return node;
    }
    void Erase(U first,U end,U fn) {
        U result=0;
        Check(Call(fn,{0,0,0,0,P(this),P(&result)},{first,end})==P(&result));
        Check(result==end);
    }
};
struct Original {
    struct Fire { U strings[0x8c/4]; Map map; } fire{};
    struct Restrict { U strings[0xac/4]; Map map; } restrict{};
    Map& f=fire.map;
    Map& r=restrict.map;
    int alt;
    explicit Original(int index) : alt(index%3) {
        const U fi[]={0x5aa2a0,0x5aa7d0,0x5aafe0};
        const U ri[]={0x5aa410,0x5aaa70,0x5ab440};
        Call(fi[alt],{0,0,0,0,P(&f)});
        Call(ri[alt],{0,0,0,0,P(&r)});
    }
    ~Original() {
        const U fd[]={0x5a7910,0x5aa340,0x5aaa00};
        const U rd[]={0x5a7c20,0x5aa540,0x5aacd0};
        Call(fd[alt],{P(&f)});
        Call(rd[alt],{P(&r)});
        Check(!f.head && !r.head && !f.count && !r.count);
    }
    void Set(U key,U info) {
        *reinterpret_cast<U*>(Call(0x5aa2d0,{P(&f),P(&key)}))=info;
        auto& c=*reinterpret_cast<Category*>(Call(0x5aa440,{0,0,P(&key),0,0,P(&r)}));
        c.Add(info);
        c.Add(info+176);
    }
    void Remove(U first,U end) {
        f.Erase(f.Lower(first,0x5aa930),f.Lower(end,0x5aa960),0x5aaf20);
        r.Erase(r.Lower(first,0x5aabe0),r.Lower(end,0x5aac10),0x5ab380);
    }
    void Clear() {
        Call(0x5aa380,{P(&f)});
        Call(0x5aa580,{P(&r)});
    }
    void Trace(U key) {
        Check(f.count==r.count);
        std::printf("%u",f.count);
        U node=Word(f.head);
        Check(Call(0x5ac1f0,{Word(f.head+4)})==node);
        Check(Call(0x5ac1d0,{Word(f.head+4)})==Word(f.head+8));
        for (U i=0;i<f.count;++i) {
            Check(node!=f.head);
            std::printf(" %d:%d",int(Word(node+12)),int(Word(node+16)));
            U saved=node;
            Call(0x5ac080,{0,0,P(&node)});
            U prev=node;
            Call(0x5ac020,{0,0,P(&prev)});
            Check(prev==saved);
        }
        Check(node==f.head);
        node=r.head;
        Check(Call(0x5ac270,{Word(r.head+4)})==Word(r.head));
        Check(Call(0x5ac250,{Word(r.head+4)})==Word(r.head+8));
        for (U i=0;i<r.count;++i) {
            U next=node;
            Call(0x5ac0e0,{0,0,P(&node)});
            Check(node!=r.head);
            auto& c=*reinterpret_cast<Category*>(node+24);
            std::printf(" %d:%u",int(Word(node+16)),c.first);
            for (U* p=c.begin;p!=c.end;++p) std::printf(",%x",*p);
            U saved=node;
            Call(0x5ac140,{0,0,P(&saved)});
            Check(saved==next);
        }
        Check(node==Word(r.head));
        std::printf(" %d",int(Call(0x5a7ab0,{0,0,0,0,P(&fire)},{key})));
        struct Pair { U key,pad; Category value; } copy{};
        Check(Call(0x5a7f60,{0,0,0,0,P(&copy.value)},{P(&restrict),key})==P(&copy.value));
        std::printf(" %u",copy.value.first);
        for (U* p=copy.value.begin;p!=copy.value.end;++p) std::printf(",%x",*p);
        copy.value.Add(511);
        Call(0x5aa720,{0,0,0,0,P(&copy)});
        Check(copy.value.begin==copy.value.original && copy.value.begin==copy.value.end);
    }
};
} // namespace weaponlayers
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return weaponlayers::Run<weaponlayers::Original>(argc>1 ? std::atoi(argv[1]) : 4096);
}
