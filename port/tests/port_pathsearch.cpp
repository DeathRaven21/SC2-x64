#include "path_search.h"
#include "../src/moho/PathSearch.h"
#include <windows.h>
namespace pathsearch {
using namespace Moho;
inline SOCellPos Make(Cell p) { return {p.x,p.z}; }
struct Native {
    const Input& q;
    PathGrid grid;
    PathSearch search;
    Native(const Input& input)
        : q(input),grid{width,height,Make(q.origin),q.cost},search(grid) {}
    void DirectionLength(U i) {
        SCoordsVec2 pair{float(q.a.x-q.b.x),float(q.a.z-q.b.z)};
        if (i%13==0) pair.x=pair.z=1.e-7f;
        auto length=NormalizePathDirection(pair);
        std::printf(" %x:%x:%x",Bits(float(length)),Bits(pair.x),Bits(pair.z));
    }
    U Run(Test op,Cell& result,Cell& source) {
        auto out=Make(result),p=Make(q.p),a=Make(q.a),b=Make(source);
        auto lo=Make(q.low),hi=Make(q.high);
        U r=0;
        switch (op) {
        case Lower: r=search.LowerCost(out,p); break;
        case Cardinal: r=search.Cardinal(out,p); break;
        case Direction: r=search.LowerDirection(p); break;
        case Nearest: r=search.Nearest(out,lo,hi,b,q.limit); break;
        case NearestRadius: r=search.Nearest(out,a,b,q.limit,q.span); break;
        case Before: r=search.BeforeBlock(out,a,b,q.limit); break;
        case BeforeDir: r=search.BeforeBlock(out,a,q.dir,q.distance); break;
        case First: r=search.FirstOpen(out,a,b,q.limit); break;
        case FirstDir: r=search.FirstOpen(out,a,q.dir,q.distance); break;
        case Blocked:
            if (!Pack(q.origin)) r=search.LineBlocked(a,b,q.limit,q.length,q.skip);
            break;
        case Adjust: r=search.Adjust(out,b,q.limit,q.span); break;
        case Pair: r=search.AdjustPair(out,b,q.limit,q.span); break;
        case Redirect: r=search.Redirect(out,b,lo,hi,q.limit,q.span); break;
        case Outside: r=search.MoveOutside(out,b,lo,hi,q.limit,q.span); break;
        default: std::abort();
        }
        result={out.x,out.z};
        source={b.x,b.z};
        return r;
    }
};
} // namespace pathsearch

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return pathsearch::Cases<pathsearch::Native>(argc,argv);
}
