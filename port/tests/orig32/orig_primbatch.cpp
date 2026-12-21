#include "prim_batch.h"
using namespace prim32;

struct Session : Geometry {
    explicit Session(bool reserve) { if (reserve) Reserve(); }
    ~Session() { Cleanup(); }
    void UVs(UV b,UV s) { bias=b; scale=s; }
    void Draw(unsigned mode,const Vertex* p) {
        switch (mode) {
        case 0: Call(0x43aff0,{P(this)},{P(p),P(p+1),P(p+2),P(p+3)}); break;
        case 1: Call(0x43b570,{P(this)},{P(p),P(p+1),P(p+2)}); break;
        case 2: Call(0x43b8c0,{P(this)},{P(p),P(p+1)}); break;
        case 3: Call(0x43bb60,{P(p),P(this)}); break;
        case 4: Call(0x43b3d0,{p->color,P(p+3),0,0,P(p+1),P(p)},{P(this),P(p+2)}); break;
        case 5: Call(0x43c0e0,{P(p),P(this)}); break;
        }
    }
    void Bulk(unsigned mode,const Vertex* p,U vertices,const Index* indices,U count) {
        constexpr U simple[]{0x43bca0,0x43bac0,0x43b820,0x43b4d0};
        constexpr U indexed[]{0x43bcf0,0x43bb10,0x43b870,0x43b520};
        Regs r{0,0,0,0,P(this),count};
        if (!indices) Call(simple[mode],r,{P(p)});
        else if (mode==1) Call(indexed[mode],r,{P(p),vertices,P(indices),count});
        else Call(indexed[mode],r,{P(p),vertices,P(indices)});
    }
    void Matrices(unsigned mode,const Matrix& a,const Matrix& b) {
        struct Camera { U pad[7]; Matrix projection,view; } camera{{},b,a};
        if (mode==0) Call(0x43a8d0,{},{P(this),P(&a)});
        if (mode==1) Call(0x43a920,{},{P(this),P(&b)});
        if (mode==2) Call(0x43a970,{},{P(this),P(&camera)});
    }
    void Finish() { Trace(); Clear(); }
};
static void __stdcall Submit(Session* s) {
    if (!s->vertices.size()) std::abort();
    s->Finish();
}

#include "../primbatch_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    HookJump(0x43c680,reinterpret_cast<void*>(Submit));
    return Exercise(argc>1?std::atoi(argv[1]):3000);
}
