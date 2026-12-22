#pragma once
#include "float_fixture.h"
#include "modelsight_fixture.h"
#include "../include/gpg/Collision.h"
#include "../include/gpg/Rect.h"
#include <algorithm>
#include <limits>

namespace worldheights {
using modelsight::Check;
using modelsight::U;
using floats::Print;
using Rect=gpg::Rect2i;
constexpr int side=32;

template<class Map> void Trace(Map& map) {
    U hash=2166136261u;
    auto add=[&](U v) { hash=(hash^v)*16777619u; };
    for (int i=0;i<map.Width()*map.Height();++i) add(map.Data()[i]);
    Print(hash);
    for (int i=1;i<=map.LevelCount();++i) {
        auto& level=map.GetLevel(i);
        for (int j=0;j<level.width*level.height;++j) {
            add(level.ranges[j].low);
            add(level.ranges[j].high);
            add(level.errors[j]);
        }
    }
    Print(hash);
}

template<class Host> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    floats::Random random{0xa96190};
    for (U i=0;i<count;++i) {
        modelsight::Sample sample(i);
        Host host(sample);
        Print(i);
        constexpr float limits[]{128.f,42.f,41.99f,0.f,-.25f,128.5f,512.f};
        host.Limit(limits[i%7]);
        for (int j=0;j<16;++j) {
            auto coord=[&] { return int(random.Next()%58)-13; };
            Rect r{coord(),coord(),coord(),coord()};
            Print(U(host.Visible(j%4,r)));
        }
        for (U stage=0;stage<6;++stage) {
            if (stage==0 || stage==3) {
                host.Queue({0,0,4,6});
                host.Queue({3,5,9,9});
                host.Queue({24,24,side,side});
                host.Queue({16,16,16,16});
                for (int j=0;j<10;++j) {
                    auto coord=[&] { return int(random.Next()%side); };
                    int x=coord(),z=coord();
                    host.Queue({x,z,std::min(x+1+coord()%6,side),std::min(z+1+coord()%6,side)});
                }
            }
            for (int j=0;j<(side+1)*(side+1);++j)
                host.source.Data()[j]=std::uint16_t(random.Next());
            float distance=stage==1?128.01f:stage==2?128.f:
                           stage==3?std::numeric_limits<float>::quiet_NaN():42.f;
            float x=stage==4?64.f:float((i*3+stage*5)%24);
            gpg::Plane planes[]={{{-1,0,0},-x},{{1,0,0},x+8},
                                 {{0,0,-1},-2},{{0,0,1},18}};
            host.Apply(stage!=0,distance,planes,stage==5?0:4,stage==5);
            host.Trace();
        }
        host.Apply(true,0,nullptr,0,true);
        host.Trace();
        std::putchar('\n');
    }
    return 0;
}
} // namespace worldheights
