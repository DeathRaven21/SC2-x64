#pragma once
#include "mapplacement_fixture.h"
#include <initializer_list>

namespace occupancy {
using namespace placement;

struct Query : Sample {
    Pos end;
    Center offset;
    Rect2i area;
    U mask;
    bool fill;
    explicit Query(U i) : Sample(i) {
        end={std::int16_t(Next()%dim),std::int16_t(Next()%dim)};
        if (i%11==0) end=cell;
        offset={float(Next()%5)*.25f,float(Next()%5)*.25f};
        if (i%7==0) offset={0,0};
        int x=int(Next()%22)-3,z=int(Next()%22)-3;
        area={x,z,x+int(Next()%7),z+int(Next()%7)};
        mask=Next()%2;
        fill=(Next()%3)!=0;
        if (i%6==0) primary.sx=primary.sz=1;
        if (i%4==0) {
            primary.layers=15;
            primary.flags=0;
            primary.minimum=-50;
            primary.maximum=50;
            primary.slope=0;
            blockX=-1;
        }
    }
};

template<class Driver> int Run(U n) {
    Driver d;
    for (U i=0;i<n;++i) {
        Query s(i);
        if (i%32==0) d.Clear();
        d.Begin(s);
        d.Fill(s.mask,s.area,s.fill);
        for (U j=0;j<2;++j) {
            Word(d.Any(j,s.area));
            Word(d.Occupied(j,s.cell));
            Word(d.Occupied(j,s.end));
            Word(d.Occupied(j,{15,15}));
        }
        for (auto* fp:{&s.primary,&s.alternate}) {
            for (int layers:{-1,0,1,3,4,8,15,31,s.layers}) {
                Word(d.Cell(s.cell,*fp,layers));
                Word(d.Layers(s.cell,*fp,layers));
            }
            Word(d.CenterLayers(s.center,*fp));
            for (int layer:{1,8}) {
                Word(d.PathLayers(s.cell,*fp,layer));
                Word(d.Path(s.cell,s.end,s.offset,fp==&s.alternate,layer));
                Word(d.Path(s.end,s.cell,s.offset,fp==&s.alternate,layer));
            }
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace occupancy
