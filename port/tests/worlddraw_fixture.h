#pragma once
#include "prim_batch_fixture.h"
#include <array>
#include <cstdio>

namespace dragdraw {
struct Stroke {
    float x0,y0,x1,y1;
    explicit Stroke(unsigned i) {
        x0=float(i*67%1000)-40;
        y0=float(i*77%800)-80;
        x1=float(i*13%1123)-30.25f;
        y1=float(i*41%671)+.125f;
        switch (i%12) {
        case 0: x1=x0+4;y1=y0;break;
        case 1: x1=x0;break;
        case 2: y1=y0;break;
        case 3: y1=y0+0.5f;break;
        case 4: x1=x0+1;break;
        case 5: x1=x0-1;y1=y0+2;break;
        }
    }
};
template<class Set,class Draw> void Run(unsigned count,Set set,Draw draw) {
    for (unsigned i=0;i<count;++i) {
        switch (i&63) {
        case 1: set("ui_DragSelectColor 0");break;
        case 9: set("ui_DragSelectColor 0xff123456");break;
        case 18: set("ui_DragSelectColor -1");break;
        case 22: set("ui_DragSelectColor 12345678");break;
        case 31: set("ui_DragSelectColor 0xa0ffffff");break;
        case 45: set("ui_DragSelectColor 0x80000000");break;
        }
        std::printf("%u ",i);
        draw(Stroke(i));
    }
}
} // namespace dragdraw
