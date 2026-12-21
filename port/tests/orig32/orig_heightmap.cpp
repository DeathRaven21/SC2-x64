#include "height_map.h"
#include "../heightmap_fixture.h"

using namespace terrain32;
static void Lifecycle() {
    Map m(8,8);
    m.Fill({0,0,9,9},4.5f);
    const auto& source=m.GetLevel(1);
    for (int i=0;i<16;++i) source.errors[i]=0;
    struct { U proxy; Level *first,*last,*limit; } v{};
    Call(0x4a0350,{0,0,0,0,P(&v)},{7});
    Call(0x4a0350,{0,0,0,0,P(&v)},{2});
    Call(0x4a0750,{},{P(&v),P(v.first+1),3,P(&source)});
    Call(0x4a0750,{},{P(&v),P(v.first),1,P(&source)});
    U next=0;
    Call(0x4a06c0,{},{P(&v),P(&next),P(v.first+1),P(v.first+3)});
    Call(0x4a0750,{},{P(&v),P(v.first),6,P(&source)});
    for (auto* p=v.first;p!=v.last;++p) {
        heightmap::Print(p->width);
        if (p->width) {
            if (p->ranges==source.ranges) std::abort();
            heightmap::Print(p->ranges[0]);
        }
    }
    std::putchar('\n');
    Call(0x4a0310,{0,0,0,0,P(&v)});
    for (U ctor:{0x4a13e0u,0x4a14f0u,0x4a0ba0u}) {
        Level dst{};
        Call(ctor,{0,P(&source)},{P(&dst)});
        HeightRange r{};
        Call(0x4a03c0,{P(&r),576},{576});
        if (dst.width!=4 || dst.height!=4 || dst.ranges[0].low!=r.low ||
            dst.ranges[0].high!=r.high || dst.errors==source.errors) std::abort();
        if (ctor==0x4a13e0) Call(0x4a0420,{0,0,0,0,P(&dst)});
        else if (ctor==0x4a14f0) Call(0x4a1430,{0,0,0,0,P(&dst)});
        else {
            Call(0x4a0450,{P(&dst)});
            Call(0x4a0240,{P(&dst.errors)});
        }
    }
}

static void Edges() {
    Map m(4,4);
    uint16_t source[12];
    for (int i=0;i<12;++i) source[i]=uint16_t(i+1);
    // The original copies an inclusive endpoint clipped to the sample
    // count. Redirect into padded storage and check that extra row.
    uint16_t* saved=m.samples;
    uint16_t padded[30]{};
    m.samples=padded;
    m.Copy({0,3,3,5},source,4);
    if (padded[25]!=9 || padded[28]!=12 || padded[29]) std::abort();
    heightmap::Dump(m);
    std::putchar('\n');
    m.Copy({0,4,3,5},source,4);
    if (padded[25]!=5) std::abort();
    heightmap::Dump(m);
    std::putchar('\n');
    m.samples=saved;
}

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    Lifecycle();
    Edges();
    return heightmap::Run<Map>(argc,argv);
}
