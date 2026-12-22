#pragma once
#include "worldgraph_fixture.h"
#include "float_fixture.h"

namespace worldselect {
struct DrawPlan {
    U cursor,hover,member;
    bool from,to,live,highlighted,glow,texture;
    int tick;
    float fraction,width,rate,ratio,smooth,scale;
    int segments;
    U line[3],node[3];
    float power[3],size[3],position[2][4],tangent[2][3],extent;
    explicit DrawPlan(U i) {
        floats::Random r{0x7d251005u+i*1117};
        cursor=i%4;
        hover=i%5==1?42:~0u;
        member=i/4%3;
        from=i%19!=0;
        to=i%23!=0;
        live=i%11!=0;
        highlighted=i%4==2;
        glow=i%3==1;
        texture=i%5!=3;
        tick=int(i*7)-500;
        fraction=r.Value()*.0005f;
        width=r.Value()*.005f;
        rate=r.Value()*.0002f;
        ratio=r.Value()*.01f;
        smooth=i%4==0?50.f:r.Value()*.003f;
        scale=1.25f;
        segments=int(i%13)-2;
        for (U k=0;k<3;++k) {
            line[k]=r.Next();
            node[k]=r.Next();
            power[k]=r.Value()*.002f;
            size[k]=r.Value()*.006f;
        }
        for (U j=0;j<2;++j) {
            for (U k=0;k<3;++k) {
                position[j][k]=r.Value()*.25f;
                tangent[j][k]=((i>>j)&1)?0:r.Value()*.001f;
            }
            position[j][3]=float((i+j)%4+1);
        }
        if (i%29==0) std::memcpy(position[0],position[1],sizeof position[0]);
        extent=i%7==0?0.f:r.Value()*.03f;
    }
};
template<class V,class I>
void DrawResult(U n,U m,const V* vertices,const I* indices) {
    std::printf(" %u %u ",n,m);
    for (U i=0;i<n;++i) floats::Print(vertices[i]);
    for (U i=0;i<m;++i) std::printf("%04x",unsigned(indices[i]));
    std::puts("");
}
} // namespace worldselect
