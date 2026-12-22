#include "ai_marker.h"
#include "../markertrees_fixture.h"

namespace markertrees {
using bvser32::Word;
struct Original {
    U g[10]{};
    U graphs=P(g)+24,categories=P(g)+8;
    Original() { Require(Call(0x911df0,{},{P(g)})==P(g)); }
    ~Original() { Call(0x913f20,{},{P(g)}); }
    U Count() const { Require(g[4]==g[8]);return g[4]; }
    static const char* Name(U p) { return reinterpret_cast<stats32::Text*>(p)->c_str(); }
    static U Item(U head,U pos,U inc) {
        U it=Word(head);
        while (pos--) Call(inc,{0,0,P(&it)});
        return it;
    }
    U Graph(const std::string& key) {
        stats32::Text name{};
        stats32::Init(name,key.c_str());
        U tree=Call(0x914910,{0,P(&name)},{graphs});
        Call(0x4034a0,{0,P(&name)});
        return tree;
    }
    void Put(int k,const std::string& key,const std::string& value,U j) {
        U graph=Graph(key);
        if (!*Name(graph+16)) Call(0x405770,{0,graph+16},{P(value.c_str()),U(value.size())});
        Call(0x914ad0,{0,categories,P(&k)});
        Call(0x913fc0,{0,P(g),0,0,0,P(value.c_str())},
             {U(k),marker32::Utility::Bits(float(j)),marker32::Utility::Bits(2),marker32::Utility::Bits(-3)});
    }
    void Copy(int k,const std::string& key,bool duplicate,U pos) {
        pos%=Count()+1;
        U pair[18]{},category[5]{},it=0;
        stats32::Text name{};
        stats32::Init(name,(duplicate?key:key+"_alt").c_str());
        Require(Call(0x9165f0,{0,0,0,0,0,Graph(key)},{P(pair),P(&name)})==P(pair));
        Call(0x4034a0,{0,P(&name)});
        Require(Call(0x915af0,{graphs,0,0,0,P(&it)},{Item(g[7],pos,0x918e50),P(pair)})==P(&it));
        Require(it!=g[7] && !std::strcmp(Name(it+12),Name(P(pair))));
        Call(0x915930,{},{P(pair)});
        category[0]=U(duplicate?k:k+100);
        U list=Call(0x914ad0,{0,categories,P(&k)});
        Require(Call(0x915500,{},{P(category+1),list})==P(category+1));
        Require(Call(0x915d60,{categories,0,0,0,P(&it)},{Item(g[3],pos,0x918f60),P(category)})==P(&it));
        Require(it!=g[3] && Word(it+12)==category[0]);
        Call(0x9159a0,{0,0,0,0,P(category)});
        Require(!category[2] && !category[3] && !category[4]);
    }
    template<class F> void Walk(U head,U inc,U dec,U first,U last,F visit) const {
        U root=Word(head+4),it=Word(head);
        if (Count()) {
            Require(Call(first,{root})==it);
            Require(Call(last,{root})==Word(head+8));
        }
        for (U i=0;i<Count();++i) {
            Require(it!=head);
            visit(it);
            Call(inc,{0,0,P(&it)});
        }
        Require(it==head);
        for (U i=0;i<Count();++i) Call(dec,{0,0,P(&it)});
        Require(it==Word(head));
    }
    void Snapshot(Digest& out) const {
        out.Word(Count());
        Walk(g[7],0x918e50,0x918df0,0x919000,0x918fe0,[&](U p) {
            out.Name(Name(p+12));out.Name(Name(p+56));
        });
        Walk(g[3],0x918f60,0x918f00,0x919080,0x919060,[&](U p) {
            auto& list=*reinterpret_cast<marker32::Markers*>(p+16);
            out.Word(Word(p+12));out.Word(U(list.end-list.begin));
            for (auto* m=list.begin;m!=list.end;++m) out.Value(m->name.c_str(),m->x);
        });
    }
    static void EraseOne(U map,U pos,U inc,U erase) {
        U it=Item(Word(map+4),pos,inc),next=it,out=0;
        Call(inc,{0,0,P(&next)});
        Require(Call(erase,{},{map,P(&out),it})==P(&out) && out==next);
    }
    void Erase(U pos) {
        EraseOne(graphs,pos,0x918e50,0x918430);
        EraseOne(categories,pos,0x918f60,0x9188c0);
    }
};
} // namespace markertrees
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return markertrees::Run<markertrees::Original>(argc,argv);
}
