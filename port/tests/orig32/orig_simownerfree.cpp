#include "ai_marker.h"
#include "taskcounts.h"
#include "../simownerfree_fixture.h"

namespace ownerfree {
using bvser32::Word;
struct Effect {
    U vt,index;
    static void __thiscall Dispose(Effect* self,U deleting) {
        Check(deleting==1);
        Show(0x100+self->index);
    }
};
struct Original {
    U sim[2][0xb70/4]{},map[2]{},field[2][3]{};
    U vt=P(reinterpret_cast<void*>(Effect::Dispose));
    Effect effects[2]{{P(&vt),0},{P(&vt),1}};
    static U Allocate(U size) {
        U p=Call(0xefe00e,{},{size});
        Check(p!=0);
        std::memset(reinterpret_cast<void*>(p),0,size);
        return p;
    }
    U Make(Trial x,U n) {
        U s=P(sim[n]),w=x.Width(n),id=1;
        switch (x.kind) {
        case Effects: return P(effects+n);
        case Map: return Call(0x626fb0,{0,0,0,0,8},{Allocate(0x1578),w});
        case Construction: return Call(0x90b950,{},{Allocate(0x34),s});
        case Graphs: {
            U p=Call(0x911df0,{},{Allocate(40)});
            Word(p+4)=s;
            Call(0x914ad0,{0,p+8,P(&id)});
            Call(0x913fc0,{0,p,0,0,0,P(label)},{id,0,0,0});
            return p;
        }
        case Skirmish: {
            U p=Call(0x93e060,{},{Allocate(0xb0)});
            Word(p+8)=s;
            return p;
        }
        case Random: return Call(0x411510,{x.Seed(n),0,Allocate(0x9cc)});
        case Terrain:
            field[n][1]=w+1;
            field[n][2]=9;
            map[n]=P(field[n]);
            Word(s+0x8d0)=P(map+n);
            return Call(0x83c030,{},{Allocate(0x50178),s});
        default: std::abort();
        }
    }
    void Inspect(Kind kind,U p,U n) {
        if (!p) { Show(~0u);return; }
        switch (kind) {
        case Effects: Show(Word(p+4));break;
        case Map: Show(Word(Word(p)+4)-1);break;
        case Construction: Show(Word(p+4)==P(sim[n]));break;
        case Graphs: {
            U id=1;
            U v=Call(0x914ad0,{0,p+8,P(&id)});
            Show((Word(v+8)-Word(v+4))/40);
            break;
        }
        case Skirmish: Show(Word(p+8)==P(sim[n]));break;
        case Random: Show(Word(p));break;
        case Terrain: Show(Word(p+0x50140));break;
        default: std::abort();
        }
    }
    void Test(Trial x) {
        static constexpr U release[]={0x87fbb0,0x87fc00,0x87fc80,0x87fcd0,0x87fd20,0x87fd90,0x87fdd0};
        static constexpr U reset[]={0x87fbc0,0x87fc20,0x87fca0,0x87fcf0,0x87fd40,0x87fda0,0x87fdf0};
        U slot=x.Initial() ? Make(x,0):0;
        Inspect(x.kind,slot,0);
        if (x.Reset()) {
            U to=x.Replacement() ? Make(x,1):0;
            if (x.kind==Random) Call(reset[x.kind],{0,P(&slot),to});
            else if (x.kind==Effects) Call(reset[x.kind],{P(&slot),0,to});
            else Call(reset[x.kind],{P(&slot),to});
            Check(slot==to);
            Inspect(x.kind,slot,1);
        }
        Call(release[x.kind],{P(&slot)});
    }
};
} // namespace ownerfree

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    taskcounts32::Prepare();
    bvser32::Redirect();
    return ownerfree::Run<ownerfree::Original>(argc,argv);
}
