#include "recon_create.h"
#include "vector_unwind.h"
#include "../reconown_fixture.h"

namespace reconown {
using bvser32::Word;

// The runner's delete and delete[] both release with free. Observe only
// allocations under test and forward every release to the same allocator.
static U watched[4]{},freed=0;
static void __cdecl Release(void* p) {
    if (p) for (U k=0;k<4;++k) if (watched[k]==P(p)) {
        freed|=1u<<k;
        watched[k]=0;
    }
    std::free(p);
}
// Supply the constructor's original +8 argument slot, enter its cleanup,
// and finish at the rethrow boundary instead of crossing runtimes.
__attribute__((naked)) static U __cdecl Rollback(U,U) {
    __asm__ volatile("pushl %ebp\n\tmovl %esp,%ebp\n\tpushl %esi\n\tcall *12(%ebp)\n\tud2");
}
__attribute__((naked)) static void __stdcall Rethrow(U,U) {
    __asm__ volatile("movl 4(%esp),%edx\n\torl 8(%esp),%edx\n\tmovl $0,%eax\n\t"
                     "setz %al\n\tmovl -4(%ebp),%esi\n\tleave\n\tret");
}
struct Original : spawn32::World {
    U dims[3]{0,33,25},map=P(dims);
    void Assign(Constant a,Constant b) {
        U refs[][3]{{0,1,1},{0,1,1}};
        for (auto* v:{&a,&b}) if (v->tag) {
            auto* ref=refs[v->tag-1];
            v->control=P(ref);++ref[1];
        }
        for (auto* v:{&b,&a}) {
            Check(Call(0x689b90,{0,0,0,0,P(&a),P(v)})==P(&a));
            Check(a.control==v->control);
            a.Show();
            for (auto& r:refs) Print(r[1]);
        }
        for (auto* v:{&a,&b}) if (v->control) Call(0x429250,{0,v->control});
        for (auto& r:refs) Check(r[1]==1);
    }
    U CreateGrid(U step,U count) {
        U g=Call(0xefe00e,{},{36});
        Check(Call(0x53b890,{},{g,P(&map),step})==g);
        for (U k=0;k<count;++k) {
            float point[]{float(k),0,3};
            Call(0x53b810,{P(point)},{g,k+1,Bits(.5f)});
        }
        Print(Word(g+8));Print(Word(g+12));
        Print((Word(g+24)-Word(g+20))/20);
        watched[0]=g;watched[1]=Word(g+4);watched[2]=Word(g+20);
        freed=0;
        return g;
    }
    void Grid(U step,U count,bool empty) {
        U p[2]{},copy[2]{};
        Check(Call(0x68ba70,{P(copy),P(p)})==P(copy) && !copy[0] && !copy[1]);
        p[0]=empty?0:CreateGrid(step,count);
        freed=0;
        Check(Call(0x689f60,{0,P(p+1)},{p[0]})==P(p+1));
        U ctrl=watched[3]=p[1];
        Check(Word(ctrl)==0x136753c && Word(ctrl+12)==p[0]);
        Check(!Call(0x68aa00,{0,ctrl},{P(copy)}));
        Check(Call(0x68ba70,{P(copy),P(p)})==P(copy));
        Check(copy[0]==p[0] && copy[1]==ctrl);
        Print(Word(ctrl+4));
        Call(0x429250,{0,copy[1]});
        Print(Word(ctrl+4));
        Check(!freed);
        Call(0x429250,{0,ctrl});
        Check(freed==(empty?8u:count?15u:11u));

        // Observe the non-deleting form of the count destructor separately.
        Check(Call(0x689f60,{0,P(&ctrl)},{0})==P(&ctrl));
        Check(Call(0x68aa10,{0,ctrl},{0})==ctrl && Word(ctrl)==0x133fcbc);
        Call(0xbbc8a0,{},{ctrl});
        U raw=CreateGrid(step,count);
        Check(Rollback(raw,0x689fce)==1);
        Check(freed==(count?7u:3u));
        Check(Rollback(0,0x689fce)==1);
    }
    void Delete(U flag) {
        U b=Call(0xefe00e,{},{0x768});
        std::memset(reinterpret_cast<void*>(b),0,0x768);
        Check(Call(0x67b6f0,{},{b,sim})==b);
        auto id=Allocate(0x30000000);
        Call(0x75dec0,{0,sim},{b,id});
        Print(taskcounts32::Count(0x682610));
        Check(Find(id)==b && Word(Word(b+0x34))==0x68baf0);
        watched[0]=b;freed=0;
        Check(Call(0x68baf0,{0,b+0x34},{flag})==b);
        Check(freed==flag && !Find(id));
        if (!flag) Call(0xbbc8a0,{},{b});
        Print(taskcounts32::Count(0x682610));
        Call(0x408ec0,{0,stage});
    }
};
} // namespace reconown

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    spawn32::Prepare();
    SetImport(0x10c5588,reinterpret_cast<void*>(reconcreate::ThreadId));
    Call(0x9d3d90);
    vector32::Cleanup(0x689f60,{0x689fce});
    HookJump(0xbbc8a0,reinterpret_cast<void*>(reconown::Release));
    HookJump(0xefe003,reinterpret_cast<void*>(reconown::Release));
    HookJump(0xf0dc2a,reinterpret_cast<void*>(reconown::Rethrow));
    int rc=reconown::Run<reconown::Original>(argc,argv);
    Call(0x9d3e00);
    weaponvm::Finish();
    return rc;
}
