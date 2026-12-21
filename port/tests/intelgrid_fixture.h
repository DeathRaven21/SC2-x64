#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <algorithm>
#include <initializer_list>

namespace intelgrid {
using gpg::Vector3;
using U=uint32_t;
using floats::Print;
inline void Check(bool ok) { if (!ok) std::abort(); }

template<class Grid>
void Trace(Grid& grid) {
    static const char digits[]="0123456789abcdef";
    for (int z=0;z<grid.Height();++z) {
        for (int x=0;x<grid.Width();++x) {
            auto value=uint8_t(grid.Cell(x,z));
            std::putchar(digits[value/16]);
            std::putchar(digits[value%16]);
        }
    }
    std::putchar(' ');
    grid.TraceQueue();
}

template<class Grid>
int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):2048;
    floats::Random rng{0x53b6b0};
    for (U i=0;i<n;++i) {
        int width=1+int(rng.Next()%29),height=1+int(rng.Next()%25);
        int step=1+int(i%7);
        Grid grid(width,height,step);
        Check(grid.Width()==width/step && grid.Height()==height/step);
        Print(grid.Width());
        Print(grid.Height());
        for (int z=0;z<grid.Height();++z) for (int x=0;x<grid.Width();++x) {
            auto& v=grid.Cell(x,z);
            Check(!v);
            constexpr int8_t edge[]{-128,-127,-126,0,125,126,127};
            v=edge[rng.Next()%7];
        }
        auto pos=[&]() {
            return Vector3{float(int(rng.Next()%U((width+8)*16))-64)/16,
                           rng.Finite(),float(int(rng.Next()%U((height+8)*16))-64)/16};
        };
        auto p=pos();
        switch (i%16) {
            case 0: p={float(width)/2,0,float(height)/2}; break;
            case 1: p={-0.0000001f,1,-0.f}; break;
            case 2: p={-float(step),-1,float(step)}; break;
            case 3: p={float(width),-5,float(height)}; break;
            case 4: p={rng.Finite(),rng.Finite(),rng.Finite()}; break;
            case 5: p={floats::FromBits(0xff800000),1,floats::FromBits(0x7f800001)}; break;
            case 6: p.y=floats::FromBits(0x7f800001); break;
            default: break;
        }
        grid.Coordinates(p,step);
        grid.Coordinates(p,-step);
        grid.Coordinates(p,0);
        int radius=int(i%13);
        if (i%17==16) radius=55000;
        grid.Apply(p,radius,true);
        Trace(grid);
        grid.Apply(p,radius,false);
        for (U j=0;j<=i%12;++j) {
            U r=rng.Next()%32;
            auto center=pos();
            grid.Add(center,r);
            if (j%4==0) grid.Remove(center,r);
            else grid.Delay(center,r,float(int(rng.Next()%33)-5)*.09999f);
        }
        if (i%31==0) {
            for (int j=0;j<257;++j) grid.Add({0,0,0},90);
            Trace(grid);
            for (int j=0;j<257;++j) grid.Remove({0,0,0},90);
            Trace(grid);
        }
        grid.Delay(p,i%7 ? 13u : 0xffffffffu,.3f);
        if (i%11==0) grid.Delay(p,8,floats::FromBits(0x7fc00000));
        if (i%13==0) grid.Delay(p,17,0x1p31f);
        Trace(grid);
        for (int ticks:{0,1,-1,3,9,45}) {
            grid.Advance(ticks);
            Trace(grid);
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace intelgrid
