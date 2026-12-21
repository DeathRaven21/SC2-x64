#pragma once
#include "height_map.h"
#include "../buildoccupancy_fixture.h"
#include <array>

namespace occupancy {
struct Spatial {
    terrain32::Map heights{dim,dim};
    U map[0x1578/4]{P(&heights)};
    unsigned char cells[dim*dim]{};
    U sim[0x92c/4]{};
    std::array<U,0x50160/4> storage{};
    U unit[0x1a0/4]{},bp[0xfc/4]{};

    U Object() const { return P(storage.data()); }
    U BitsAt(U index) const { return Object()+0x50138+20*index; }
    Spatial() {
        storage[0]=P(sim);
        sim[0x8d0/4]=P(map);
        sim[0x928/4]=Object();
        unit[0x19c/4]=P(bp);
        map[0x1428/4]=P(cells);
        map[0x142c/4]=map[0x1430/4]=dim;
        reinterpret_cast<unsigned char*>(map)[0x1434+9]=1;
        for (U j:{0,1}) Call(0xb5a790,{BitsAt(j),dim},{dim});
    }
    ~Spatial() {
        for (U j:{0,1}) Call(0xb5a800,{0,BitsAt(j)});
    }
    void Begin(const Sample& s) {
        std::memcpy(heights.Data(),s.heights,sizeof(s.heights));
        heights.UpdateRanges({0,0,dim,dim});
        std::memset(cells,0,sizeof cells);
        if (U(s.blockX)<dim && U(s.blockZ)<dim) cells[s.blockX+s.blockZ*dim]=9;
        map[0x1534/4]=s.active;
        map[0x1538/4]=Bits(s.water);
        std::memcpy(bp+0xdc/4,&s.primary,16);
        std::memcpy(bp+0xec/4,&s.alternate,16);
    }
    void Clear() {
        for (U j:{0,1}) Fill(j,{0,0,dim,dim},false);
    }
    void Fill(U j,Rect2i rect,bool value) { Call(0x83bf90,{0,P(&rect),0,0,0,BitsAt(j)},{U(value)}); }
    bool Any(U j,Rect2i rect) { return Call(0x83bfb0,{0,P(&rect)},{BitsAt(j)})&255; }
    bool Occupied(U j,Pos pos) { return Call(0x83bf50,{0,U(pos.x),U(pos.z)},{BitsAt(j)})&255; }
    U Cell(Pos p,const Footprint& f,int layers) { return Call(0x83c820,{Object(),0,0,0,0,P(&p)},{P(&f),U(layers)}); }
    U Layers(Pos p,const Footprint& f,int layers) { return Call(0x83c8c0,{P(&p),0,0,0,P(&f)},{Object(),U(layers)}); }
    U CenterLayers(Center p,const Footprint& f) { return Call(0x83c980,{P(&p),P(&f)},{Object()}); }
    U PathLayers(Pos p,const Footprint& f,int layer) { return Call(0x83ca00,{P(&f),0,0,0,0,P(&p)},{Object(),U(layer)}); }
    bool Path(Pos a,Pos b,Center offset,bool alt,int layer) {
        unit[0x154/4]=layer;
        reinterpret_cast<unsigned char*>(unit)[0x18f]=alt;
        return Call(0x83ca40,{P(&offset),P(&b)},{Object(),P(unit),P(&a)})&255;
    }
};
} // namespace occupancy
