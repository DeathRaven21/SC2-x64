#include "bdf.h"
#include "ai_marker.h"
#include "../mapmarkers_fixture.h"

namespace mapmarkers {
using bvser32::Word;
static void __cdecl Once(void*,void*) {}
static stats32::Text* __thiscall Resolve(void*,stats32::Text* out,const char* name,U flag) {
    Require(!flag);
    stats32::Init(*out,Virtual(name).c_str());
    return out;
}
static const char* Text(U at) { return reinterpret_cast<const stats32::Text*>(at)->c_str(); }
template<class F> void Traverse(U head,U node,F& visit) {
    if (node==head) return;
    Traverse(head,Word(node),visit);
    visit(node);
    Traverse(head,Word(node+8),visit);
}
template<class F> void Sorted(U head,F visit) { Traverse(head,Word(head+4),visit); }

struct Original {
    U sim[0xb70/4]{},map[0x1578/4]{},vm[4]{},vt=P(vm),disk[24]{};
    Reader input;
    bool allocateNext=false;
    Original() {
        vm[3]=P(reinterpret_cast<void*>(Resolve));
        disk[0x58/4]=P(&vt);
        Word(0x18ca488)=P(disk);
        HookJump(0x47b920,reinterpret_cast<void*>(Once));
        Word(0x1527ca0)=Word(P(&input));
        sim[0x8d0/4]=P(map);
        stats32::Init(*reinterpret_cast<stats32::Text*>(P(map)+0x154c),source);
    }
    ~Original() { Call(0x4034a0,{0,P(map)+0x154c}); }
    void Sample(Digest& out) {
        bool allocated=allocateNext;
        allocateNext=!allocateNext;
        U local[10]{};
        U* g=allocated ? reinterpret_cast<U*>(Call(0x914560,{},{P(sim)})) : local;
        Require(g!=nullptr);
        if (!allocated) Require(Call(0x9135e0,{0,P(sim)},{P(g)})==P(g));
        Require(g[0]==0x1388190 && g[1]==P(sim) && g[4]==11);
        out.Word(g[9]);
        for (U k=0;k<11;++k) {
            U p=Call(0x914ad0,{0,P(g)+8,P(&k)});
            auto& list=*reinterpret_cast<marker32::Markers*>(p);
            out.List(k,U(list.end-list.begin));
            for (auto* m=list.begin;m!=list.end;++m) {
                out.Position(m->x,m->y,m->z);out.Name(m->name.c_str());
            }
        }
        Sorted(g[7],[&](U graph) {
            ++out.graphs;
            out.Name(Text(graph+12));out.Name(Text(graph+0x38));
            Sorted(Word(graph+0x30),[&](U node) {
                ++out.nodes;
                out.Name(Text(node+12));out.Name(Text(node+0x2c));
                for (U p:{0x48,0x4c,0x50,0x64,0x68,0x6c,0x70}) out.Word(Word(node+p));
                out.Word(*reinterpret_cast<std::uint8_t*>(node+0x74));
                U p=Word(node+0x58),end=Word(node+0x5c);
                out.Word((end-p)/28);
                for (;p!=end;p+=28) {
                    ++out.edges;
                    out.Name(Text(p));
                }
                U before=(end-Word(node+0x58))/28;
                Call(0x9119c0,{node+0x2c},{node+0x28});
                auto last=Word(node+0x5c);
                Require((last-Word(node+0x58))/28==before+1 && !std::strcmp(Text(last-28),Text(node+12)));
            });
        });
        Call(0x913f20,{},{P(g)});
        if (allocated) Call(0xbbc8a0,{},{P(g)});
    }
};
} // namespace mapmarkers
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    SetImport(0x10c5464,reinterpret_cast<void*>(Counter));
    SetImport(0x10c5468,reinterpret_cast<void*>(Frequency));
    return mapmarkers::Run<mapmarkers::Original>(argc,argv);
}
