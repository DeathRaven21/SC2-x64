#pragma once
#include "buildoccupancy_fixture.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/STIMap.h"
#include <algorithm>

namespace occupancy {
using namespace Moho;
inline SFootprint Make(const Footprint& f) {
    return {f.sx,f.sz,f.layers,f.flags,f.slope,f.minimum,f.maximum};
}
struct Spatial {
    HeightMap heights{dim,dim};
    STIMap map{heights};
    gpg::BitArray2D ground{dim,dim},water{dim,dim};
    BuildOccupancy view{map,ground,water};
    SFootprint main{},alternate{};
    Spatial() { const_cast<std::array<bool,256>&>(map.BlockingTable())[9]=true; }
    gpg::BitArray2D& BitsAt(U j) { return j ? water:ground; }
    void Begin(const Sample& s) {
        std::copy(std::begin(s.heights),std::end(s.heights),heights.Data());
        heights.UpdateRanges({0,0,dim,dim});
        map.SetWater(s.active,s.water);
        for (int z=0;z<dim;++z)
            for (int x=0;x<dim;++x) map.SetTerrainType(x,z,x==s.blockX && z==s.blockZ ? 9:0);
        main=Make(s.primary);
        alternate=Make(s.alternate);
    }
    void Clear() {
        for (U j:{0,1}) Fill(j,{0,0,dim,dim},false);
    }
    void Fill(U j,Rect2i rect,bool value) { view.Fill(BitsAt(j),rect,value); }
    bool Any(U j,Rect2i rect) { return view.Any(BitsAt(j),rect); }
    bool Occupied(U j,Pos p) { return view.Occupied(BitsAt(j),{p.x,p.z}); }
    U Cell(Pos p,const Footprint& f,int layers) { return view.CellLayers({p.x,p.z},Make(f),layers); }
    U Layers(Pos p,const Footprint& f,int layers) { return view.Layers({p.x,p.z},Make(f),layers); }
    U CenterLayers(Center p,const Footprint& f) { return view.CenterLayers({p.x,p.z},Make(f)); }
    U PathLayers(Pos p,const Footprint& f,int layer) { return view.PathLayers({p.x,p.z},Make(f),layer); }
    bool Path(Pos a,Pos b,Center offset,bool alt,int layer) {
        return view.PathClear({a.x,a.z},{b.x,b.z},{offset.x,offset.z},alt ? alternate:main,layer);
    }
};
} // namespace occupancy
