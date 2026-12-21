#include "../src/moho/PathSearch.h"
#include "../src/moho/Sim.h"
#include "pathregion_fixture.h"

namespace pathregion {
using namespace Moho;
SOCellPos Pos(Cell c) { return {c.x,c.z}; }
struct Native {
    const Input& q;
    PathGrid grid,costGrid;
    PathSearch search{grid};
    PathGrids grids;
    Sim sim;
    Native(const Input& v,const Input& c) : q(v),grid{width,height,Pos(q.origin),v.cost},
        costGrid{width,height,Pos(q.origin),c.cost} {
        grids.regions={&grid};grids.costs={&costGrid};sim.mPathGrids=&grids;
    }
    U Test(Op op,Cell& result,Cell& source,B region,B exclude,U type) {
        auto out=Pos(result),other=Pos(source),a=Pos(q.a),b=Pos(q.b),p=Pos(q.p);
        bool found=false;
        switch (op) {
        case Clamp: out=ClampToPathGrid(grid,a);found=true;break;
        case Interior: found=InPathInterior(grid,a);break;
        case Adjacent: found=search.RegionNeighbor(out,p,region,false);break;
        case Around: found=search.RegionNeighbor(out,p,region,true);break;
        case OnLine: found=search.RegionOnLine(out,a,b,region,q.skip);break;
        case Rect: found=search.NearestRegion(out,Pos(q.low),Pos(q.high),b,region,exclude);break;
        case Radius: found=search.NearestRegion(out,a,b,region,exclude,q.span);break;
        case Any: found=search.AdjustRegion(out,b,q.span);break;
        case ToRegion: found=search.PlaceInRegion(out,b,region);break;
        case Both: found=search.AdjustRegions(out,other);break;
        case Landing: found=AdjustPathCell(sim,EPathMoveType(type),out,q.limit,q.span);break;
        default: std::abort();
        }
        result={out.x,out.z};source={other.x,other.z};
        return found;
    }
};
} // namespace pathregion
int main(int argc,char** argv) {
    return pathregion::Run<pathregion::Native>(argc,argv);
}
