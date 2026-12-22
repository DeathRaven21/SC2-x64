#include "PathGridLine.h"
#include "PathSearch.h"
#include "CommandGroups.h"
#include "DrawMath.h"
#include "Sim.h"
#include "Unit.h"
#include "NavigationAgent.h"
#include <algorithm>
#include <climits>
#include <cstdlib>

namespace Moho {
namespace {
using Cell=SOCellPos;
using Byte=std::uint8_t;
bool Sentinel(Cell p) { return p.x==-1 && p.z==-1; }                         // 0x152b26c
Cell Offset(Cell p,int x,int z) {
    return {std::int16_t(p.x+x),std::int16_t(p.z+z)};
}
std::int16_t Trunc(float f) {
    return std::int16_t(f>=-0x1p31f && f<0x1p31f ? int(f):INT_MIN);
}
Cell Extend(Cell p,SCoordsVec2 direction,float length) {
    return {Trunc(p.x+direction.x*length),Trunc(p.z+direction.z*length)};
}

struct Neighbor { int x,z; unsigned dir; };
constexpr Neighbor neighbors[]{{-1,0,12},{1,0,4},{0,-1,0},{-1,-1,14},{1,-1,2},
                                {0,1,8},{-1,1,10},{1,1,6}};
} // namespace

SCoordsVec2 PathDirection(unsigned n) {
    constexpr float a=.3826834261417389f,b=.9238795638084412f,c=.7071067690849304f;
    constexpr SCoordsVec2 table[]{{0,-1},{a,-b},{c,-c},{b,-a},{1,0},{b,a},{c,c},{a,b},
                                   {0,1},{-a,b},{-c,c},{-b,a},{-1,0},{-b,-a},{-c,-c},{-a,-b}};
    return table[n&15];
}

double NormalizePathDirection(SCoordsVec2& p) {
    auto length=draw::Sqrt(p.x*p.x+p.z*p.z);
    if (!(length>1.e-6f)) { p={}; return 0; }
    float k=1.f/float(length);
    p.x*=k;
    p.z*=k;
    return length;
}

Cell PathSearch::Local(Cell p) const {
    return Offset(p,-mGrid.origin.x,-mGrid.origin.z);
}
Cell PathSearch::World(Cell p) const {
    return Offset(p,mGrid.origin.x,mGrid.origin.z);
}

bool PathSearch::LowerCost(Cell& out,Cell p) const {
    if (!Valid() || !mGrid.ContainsInterior(Local(p))) return false;
    auto best=mGrid.At(p);
    bool moved=false;
    for (auto n:neighbors) {                                                   // 0xb55830
        auto next=Offset(p,n.x,n.z);
        auto cost=mGrid.At(next);
        if (cost<best) {
            best=cost;
            out=next;
            moved=true;
        }
    }
    return moved;
}

unsigned PathSearch::CardinalIndex(unsigned index) const {
    unsigned w=mGrid.width;
    if (!Valid() || index<w || index>=w*(mGrid.height-1) || !((index+1)%w) || !(index%w))
        return index;
    const auto* cost=mGrid.data;
    auto z=cost[index-w]<cost[index+w] ? index-w:index+w;
    auto x=cost[index-1]<cost[index+1] ? index-1:index+1;
    return cost[x]<cost[z] ? x:z;
}

bool PathSearch::Cardinal(Cell& out,Cell p) const {
    out=p;
    if (!Valid() || !mGrid.ContainsInterior(Local(p))) return false;
    auto left=mGrid.At(Offset(p,-1,0)),right=mGrid.At(Offset(p,1,0));
    auto up=mGrid.At(Offset(p,0,-1)),down=mGrid.At(Offset(p,0,1));
    auto horizontal=left<right ? left:right;
    if (up<down && up<=horizontal) --out.z;
    else if (down<=up && down<horizontal) ++out.z;
    else if (left<right) --out.x;
    else if (up<down || right<0xfe) ++out.x;
    else return false;
    return true;
}

unsigned PathSearch::LowerDirection(Cell p) const {
    if (!Valid() || !mGrid.ContainsInterior(Local(p))) return 15;
    unsigned direction=15;
    // This pass keeps the last cheaper direction, comparing every
    // neighbor against the original cell's cost.
    for (auto n:neighbors)
        if (mGrid.At(Offset(p,n.x,n.z))<mGrid.At(p)) direction=n.dir;
    return direction;
}

bool PathSearch::Nearest(Cell& out,Cell low,Cell high,Cell source,Byte limit) const {
    if (!Valid()) return false;
    low=Local(ClampPathCell(mGrid,low));
    high=Local(ClampPathCell(mGrid,high));
    auto mid=Offset(low,(high.x-low.x)>>1,(high.z-low.z)>>1);
    if (!Sentinel(source)) {
        // These comparisons use the source directly against the local
        // midpoint even on grids with a nonzero origin.
        if (source.x<mid.x-1) high.x=mid.x;
        else if (source.x>mid.x+1) low.x=mid.x;
        if (source.z<mid.z-1) high.z=mid.z;
        else if (source.z>mid.z+1) low.z=mid.z;
    }
    int best=INT_MAX;
    out=World(mid);
    for (int z=low.z;z<high.z;++z) for (int x=low.x;x<high.x;++x) {
        Cell p{std::int16_t(x),std::int16_t(z)};
        if (mGrid.At(World(p))>=limit) continue;
        int distance=std::abs(x-mid.x)+std::abs(z-mid.z);
        if (distance<best) {
            best=distance;
            out=World(p);
        }
    }
    return best!=INT_MAX;
}

bool PathSearch::Nearest(Cell& out,Cell p,Cell source,Byte limit,unsigned span) const {
    int d=std::int16_t(span>>1);
    return Nearest(out,Offset(p,-d,-d),Offset(p,d,d),source,limit);
}

bool PathSearch::BeforeBlock(Cell& out,Cell a,Cell b,Byte limit) const {
    if (!Valid() || Sentinel(a) || Sentinel(b)) return false;
    a=Local(ClampPathCell(mGrid,a));
    b=Local(ClampPathCell(mGrid,b));
    out=a;
    Cell prev=a;
    for (GridLine line(a,b);line;line.Next()) {
        auto p=line.Point();
        if (mGrid.At(World(p))>=limit) {
            out=World(prev);
            return true;
        }
        prev=p;
    }
    return false;
}
bool PathSearch::BeforeBlock(Cell& out,Cell a,unsigned direction,float distance) const {
    return BeforeBlock(out,a,Extend(a,PathDirection(direction),distance),Byte(254));
}
bool PathSearch::FirstOpen(Cell& out,Cell a,Cell b,Byte limit) const {
    if (!Valid() || Sentinel(a) || Sentinel(b)) return false;
    a=ClampPathCell(mGrid,a);
    b=ClampPathCell(mGrid,b);
    for (GridLine line(a,b);line;line.Next()) {
        auto p=line.Point();
        if (mGrid.At(p)<limit) { out=p; return true; }
    }
    return false;
}
bool PathSearch::FirstOpen(Cell& out,Cell a,unsigned direction,float distance) const {
    return FirstOpen(out,a,Extend(a,PathDirection(direction),distance),Byte(254));
}
bool PathSearch::LineBlocked(Cell a,Cell b,Byte limit,unsigned length,unsigned skip) const {
    if (!Valid() || Sentinel(a) || Sentinel(b)) return false;
    GridLine line(ClampPathCell(mGrid,a),ClampPathCell(mGrid,b));
    while (line && skip) { line.Next(); --skip; }
    for (;line;line.Next()) {
        if (!--length) break;
        // This routine addresses the cost array directly, without
        // subtracting the grid origin used by the other two line walks.
        auto p=line.Point();
        if (!mGrid.ContainsLocal(p)) return false;
        if (mGrid.data[p.z*mGrid.width+p.x]>=limit) return true;
    }
    return false;
}

bool PathSearch::Adjust(Cell& cell,Cell source,Byte limit,unsigned span) const {
    if (!Valid()) return false;
    Cell p=ClampPathCell(mGrid,cell);
    if (mGrid.At(p)<limit || (LowerCost(p,p) && mGrid.At(p)<=limit) ||
        FirstOpen(p,p,source,limit) || Nearest(p,p,source,limit,span)) {
        cell=p;
        return true;
    }
    return false;
}
bool PathSearch::AdjustPair(Cell& a,Cell& b,Byte limit,unsigned span) const {
    if (!Adjust(a,b,limit,span)) return false;
    if (!Adjust(b,a,limit,span)) b=a;
    return true;
}
bool PathSearch::Redirect(Cell& cell,Cell source,Cell low,Cell high,Byte limit,unsigned span) const {
    if (!Valid()) return false;
    auto side=[](int p,int a,int b) { return std::int16_t(p>b ? b+1:p<a ? a-1:p); };
    cell=ClampPathCell(mGrid,{side(source.x,low.x,high.x),side(source.z,low.z,high.z)});
    return Adjust(cell,source,limit,span);
}
bool PathSearch::MoveOutside(Cell& cell,Cell center,Cell low,Cell high,Byte limit,unsigned span) const {
    SCoordsVec2 d{float(std::int16_t(cell.x-center.x)),float(std::int16_t(cell.z-center.z))};
    if (!d.x && !d.z) d.z=1;
    NormalizePathDirection(d);
    return Redirect(cell,Extend(cell,d,float(int(span))),low,high,limit,span);
}

Cell ClampToPathGrid(const PathGrid& grid,Cell p) {
    auto clamp=[](int v,int start,int size) {
        return std::int16_t(std::max(start,std::min(v,start+size-1)));
    };
    return {clamp(p.x,grid.origin.x,grid.width),clamp(p.z,grid.origin.z,grid.height)};
}

bool InPathInterior(const PathGrid& grid,Cell p) {
    return grid.ContainsInterior(Offset(p,-grid.origin.x,-grid.origin.z));
}

bool PathSearch::RegionNeighbor(Cell& out,Cell p,Byte region,bool diagonal) const {
    constexpr int delta[][2]{{-1,0},{1,0},{0,-1},{0,1},{-1,-1},{1,-1},{-1,1},{1,1}};
    out=p;
    if (!Valid() || !mGrid.Contains(p)) return false;
    for (int i=0;i<(diagonal?8:4);++i) {
        auto next=Offset(p,delta[i][0],delta[i][1]);
        auto value=mGrid.At(next);
        if (region==255 ? value!=255 : value==region) {
            out=next;
            return true;
        }
    }
    return false;
}

bool PathSearch::RegionOnLine(Cell& out,Cell a,Cell b,Byte region,unsigned skip) const {
    if (!Valid() || Sentinel(a) || Sentinel(b)) return false;
    auto start=Local(ClampPathCell(mGrid,a));
    auto end=Local(ClampPathCell(mGrid,b));
    Cell last{-1,-1};
    for (GridLine line(start,end);line;line.Next()) {
        auto point=World(line.Point());
        auto value=mGrid.At(point);
        if (value==255 || (region!=255 && value!=region)) continue;
        last=point;
        if (!skip) break;
        --skip;
    }
    if (Sentinel(last)) return false;
    out=last;
    return true;
}

bool PathSearch::NearestRegion(Cell& out,Cell low,Cell high,Cell source,Byte region,Byte exclude) const {
    if (!Valid()) return false;
    low=Local(ClampPathCell(mGrid,low));
    high=Local(ClampPathCell(mGrid,high));
    auto mid=Offset(low,(high.x-low.x)>>1,(high.z-low.z)>>1);
    auto matches=[&](Cell p) {
        auto value=mGrid.At(World(p));
        return value!=255 && value!=exclude && (region==255 || region==value);
    };
    out=World(mid);
    if (matches(mid)) return true;
    // Like 0xb55b40, the source coordinates are compared with a local
    // midpoint. The region search includes the far edges of the rectangle.
    if (!Sentinel(source)) {
        if (source.x<mid.x-1) high.x=mid.x;
        else if (source.x>mid.x+1) low.x=mid.x;
        if (source.z<mid.z-1) high.z=mid.z;
        else if (source.z>mid.z+1) low.z=mid.z;
    }
    int best=INT_MAX;
    for (int z=low.z;z<=high.z;++z) for (int x=low.x;x<=high.x;++x) {
        Cell p{std::int16_t(x),std::int16_t(z)};
        if (!matches(p)) continue;
        int distance=std::abs(x-mid.x)+std::abs(z-mid.z);
        if (distance<best) {
            best=distance;
            out=World(p);
        }
    }
    return best!=INT_MAX;
}

bool PathSearch::NearestRegion(Cell& out,Cell point,Cell source,Byte region,Byte exclude,unsigned span) const {
    int d=std::int16_t(span>>1);
    return NearestRegion(out,Offset(point,-d,-d),Offset(point,d,d),source,region,exclude);
}

bool PathSearch::AdjustRegion(Cell& cell,Cell source,unsigned span) const {
    if (!Valid()) return false;
    auto p=ClampPathCell(mGrid,cell);
    if (mGrid.At(p)!=255 || RegionNeighbor(p,p,255,true) ||
        RegionOnLine(p,p,source,255,0) || NearestRegion(p,p,source,255,255,span)) {
        cell=p;
        return true;
    }
    return false;
}

bool PathSearch::PlaceInRegion(Cell& cell,Cell source,Byte region) const {
    if (!Valid()) return false;
    auto p=ClampPathCell(mGrid,cell);
    // Test neighbors of the supplied cell before the line and square
    // searches. Treat reads outside the grid as a blocked border.
    if (mGrid.At(p)==region || RegionNeighbor(p,cell,region,true) ||
        RegionOnLine(p,cell,source,region,3) || NearestRegion(p,cell,source,region,255,20)) {
        cell=p;
        return true;
    }
    return false;
}

bool PathSearch::AdjustRegions(Cell& a,Cell& b) const {
    if (!AdjustRegion(a,b,20)) return false;
    if (!PlaceInRegion(b,a,mGrid.At(a))) b=a;
    return true;
}

bool AdjustPathCell(const Sim& sim,EPathMoveType type,Cell& cell,Byte limit,unsigned span) {
    if (type==PMT_Air) return true;
    if (!sim.mPathGrids) return false;
    auto* regions=sim.mPathGrids->Regions(type);
    if (!regions || !PathSearch(*regions).AdjustRegion(cell,{-1,-1},span)) return false;
    auto* costs=sim.mPathGrids->Costs(type);
    return costs && PathSearch(*costs).Adjust(cell,{-1,-1},limit,span);
}

bool AdjustPathPair(const Sim& sim,EPathMoveType type,SOCellPos& from,SOCellPos& to,
                    unsigned span,std::uint8_t limit) {
    if (type==PMT_Air) return true;
    if (!sim.mPathGrids) return false;
    auto* regions=sim.mPathGrids->Regions(type);
    if (!regions || !PathSearch(*regions).AdjustRegions(from,to)) return false;
    auto* costs=sim.mPathGrids->Costs(type);
    return costs && PathSearch(*costs).AdjustPair(from,to,limit,span);
}

bool AdjustUnitPath(const Sim& sim,const Unit& unit,SOCellPos& to,unsigned span,std::uint8_t limit) {
    if (!unit.mNavigationAgent) return false;
    auto from=unit.mNavigationAgent->mCell;
    return AdjustPathPair(sim,unit.mUnitVariable.mPathMove,from,to,span,limit);
}
} // namespace Moho
