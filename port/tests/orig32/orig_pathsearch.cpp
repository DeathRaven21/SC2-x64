#include "orig32.h"
#include "../path_search.h"

namespace pathsearch {
struct Original {
    const Input& q;
    struct Grid {
        std::uint16_t w,h;
        U pad;
        Cell origin;
        const B* costs;
    } grid;
    Original(const Input& input) : q(input),grid{width,height,0,q.origin,q.cost} {}
    void DirectionLength(U i) {
        float pair[]{float(q.a.x-q.b.x),float(q.a.z-q.b.z)};
        if (i%13==0) pair[0]=pair[1]=1.e-7f;
        auto length=reinterpret_cast<double(__thiscall*)(float*)>(0x730190)(pair);
        std::printf(" %x:%x:%x",Bits(float(length)),Bits(pair[0]),Bits(pair[1]));
    }
    U Run(Test op,Cell& result,Cell& source) {
        U g=P(&grid),out=P(&result),p=Pack(q.p),a=Pack(q.a),b=Pack(q.b);
        U low=Pack(q.low),high=Pack(q.high),k=q.limit,s=q.span;
        switch (op) {
        case Lower: return Call(0xb559d0,{0,0,g},{out,p})&255;
        case Cardinal: return Call(0xb55920,{0,g,0,0,0,out},{p})&255;
        case Direction: {
            U index=(q.p.z-q.origin.z)*width+(q.p.x-q.origin.x);
            return Call(0xb55a40,{0,0,g,0,index})&255;
        }
        case Nearest: return Call(0xb55b40,{},{g,out,low,high,b,k})&255;
        case NearestRadius: return Call(0xb55ae0,{s},{g,out,a,b,k})&255;
        case Before: return Call(0xb55f00,{0,0,0,0,0,g},{out,a,b,k})&255;
        case BeforeDir: return Call(0xb55e20,{0,q.dir,0,0,0,g,Bits(q.distance)},{out,a})&255;
        case First: return Call(0xb56030,{g},{out,a,b,k})&255;
        case FirstDir: return Call(0xb55e90,{0,q.dir,0,0,0,0,Bits(q.distance)},{g,out,a})&255;
        case Blocked:
            if (Pack(q.origin)) return 0;
            return Call(0xb56160,{0,0,0,0,0,g},{a,b,k,q.length,q.skip})&255;
        case Adjust: return Call(0xb56260,{0,0,0,0,g},{out,b,k,s})&255;
        case Pair: return Call(0xb56350,{g,0,0,0,0,P(&source)},{out,k,s})&255;
        case Redirect: return Call(0xb563a0,{g},{out,b,low,high,k,s})&255;
        case Outside: return Call(0xb56440,{0,0,0,0,out},{g,b,low,high,k,s})&255;
        default: std::abort();
        }
    }
};
} // namespace pathsearch

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return pathsearch::Cases<pathsearch::Original>(argc,argv);
}
