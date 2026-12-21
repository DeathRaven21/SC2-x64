#pragma once
#include "usermesh_fixture.h"

namespace meshprops {
using namespace usermesh;
struct Props {
    float start[7]{},end[7]{},axes[3]{};
    struct UV {
        float values[6];
        U index;
    };
    std::vector<UV> uv;
    explicit Props(const Sample& s) {
        std::memcpy(start,s.start,28);
        std::memcpy(end,trial%3==1?s.start:s.end,28);
        if (trial%13==4) {
            start[0]=.25f;
            std::memcpy(end,start,28);
        }
        axes[0]=s.scale;
        axes[1]=s.scale*(1+trial%7)*.25f;
        axes[2]=s.scale*(1+trial%3)*.5f;
        for (U i=0;i<trial%5;++i)
            uv.push_back({{float(i),s.scale,-.5f,s.fraction,.75f,-.8f},i+51});
    }
};
struct Selection {
    float values[6]={1,1,1,0,0,0};
    float fraction;
    bool present,active;
    Selection(const Sample& s,U phase) {
        present=phase!=5;
        active=(trial&8)==0;
        fraction=phase==2?.5f:s.fraction;
        if (phase>=1) values[3]=-0.f;
        if (phase>=3) values[3]=s.scale*.5f;
        if (phase>=4) values[2]=s.scale-.125f;
        if (phase>=5) values[0]=s.scale+1;
        if (phase>=7) values[4]=-s.scale*3.f;
    }
};
} // namespace meshprops
