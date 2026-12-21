#include "orig32.h"
#include "../pathregion_fixture.h"

namespace pathregion {
struct Original {
    const Input& q;
    struct Grid {
        std::uint16_t w=width,h=height;
        U pad=0;
        Cell origin;
        const B* bytes;
        Grid(const Input& v,Cell start) : origin(start),bytes(v.cost) {}
    } grid,costGrid;
    U region=P(&grid),cost=P(&costGrid);
    U handles[2]{P(&region),P(&cost)};
    U path[5]{0,P(handles),P(handles+1),P(handles+1),P(handles+2)},manager=P(path);
    U sim[0x930/4]{};
    Original(const Input& v,const Input& c) : q(v),grid(v,v.origin),costGrid(c,v.origin) {
        sim[0x92c/4]=P(&manager);
        *reinterpret_cast<U*>(0x18ca52c)=P(sim);
    }
    ~Original() { *reinterpret_cast<U*>(0x18ca52c)=0; }
    U Test(Op op,Cell& out,Cell& other,U r,U e,U type) {
        U g=P(&grid),o=P(&out),a=Pack(q.a),b=Pack(q.b),p=Pack(q.p);
        switch (op) {
        case Clamp: return Call(0xb54a00,{o,0,g},{a})==o;
        case Interior: return Call(0xb54bd0,{0,g},{a})&255;
        case Adjacent: return Call(0xb58480,{0,0,g,0,0,o},{p,r})&255;
        case Around: return Call(0xb58520,{g,o},{p,r})&255;
        case OnLine: return Call(0xb58620,{g},{o,a,b,r,q.skip})&255;
        case Rect: return Call(0xb587d0,{0,0,0,0,0,g},{o,Pack(q.low),Pack(q.high),b,r,e})&255;
        case Radius: return Call(0xb58770,{q.span,0,0,0,0,g},{o,a,b,r,e})&255;
        case Any: return Call(0xb58200,{g},{o,b,q.span})&255;
        case ToRegion: return Call(0xb582d0,{g,0,0,0,o},{b,r})&255;
        case Both: return Call(0xb58380,{P(&other),0,0,0,0,g},{o})&255;
        case Landing: return Call(0x83b2a0,{0,0,0,0,0,q.span},{type,o,q.limit})&255;
        default: std::abort();
        }
    }
};
} // namespace pathregion
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return pathregion::Run<pathregion::Original>(argc,argv);
}
