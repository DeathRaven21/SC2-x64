#include "orig32.h"
#include "../draw_fixture.h"

static U dev9[0xe4/4]{}, dev10[0x13c/4]{};
struct Target {
    U words[13];
};
struct Resource {
    U* vt;
    void* ctx;
    U other[4], index, vertex;
};
static void* __thiscall Context(Resource* r) { return r->ctx; }
static void Apply(const Case& c, DrawContext draw, DrawIndexedContext indexed, U topology10) {
    static Target color{}, extra{}, cube{}, depth{};
    color.words[9] = color.words[10] = View(c.first);
    extra.words[9] = extra.words[10] = View(c.second);
    cube.words[5+c.face] = View(c.cube);
    depth.words[10] = depth.words[11] = View(c.depth);
    U output[13]{};
    output[1] = c.cube ? P(&cube) : 0;
    output[3] = c.face;
    output[4] = c.first ? P(&color) : 0;
    output[6] = c.second ? P(&extra) : 0;
    output[8] = c.depth ? P(&depth) : 0;
    Regs a{0,P(dev9)}, b{0,P(dev10)};
    Call(0xb9d3f0,a,{P(output)});
    Call(0xbb2010,b,{P(output)});
    std::initializer_list<U> clear{c.flags&1,c.flags&2,c.flags&4,c.argb,floats::Bits(c.z),c.mask};
    Call(0xb9d560,a,clear);
    Call(0xbb2060,b,clear);

    U table[]{0,P(reinterpret_cast<void*>(Context))};
    Resource layout{table,nullptr,{},0x43,0};
    bool aOk = Call(0xb9d660,a,{P(&layout),0}) & 255;
    bool bOk = Call(0xbb2180,b,{P(&layout),0}) & 255;
    std::printf("%d%d ",aOk,bOk);
    VertexBufferContext v(c.type,500,c.stride,1);
    IndexBufferContext ix(20);
    ix.format = c.format;
    Resource vertex{table,&v,{},0,0x44}, index{table,&ix,{},0x45,0};
    Call(0xb9d740,a,{c.stream,P(&vertex),0,c.frequency,c.start});
    Call(0xbb2210,b,{c.stream,P(&vertex),0,c.frequency,c.start});
    Call(0xb9d850,a,{P(&index),0});
    Call(0xbb22e0,b,{P(&index),0});
    Call(0xb9da30,a,{P(&draw)});
    Call(0xb9da80,a,{P(&indexed)});
    draw.topology = indexed.topology = topology10;
    Call(0xbb2390,b,{P(&draw)});
    Call(0xbb23f0,b,{P(&indexed)});
    Call(0xb9d830,a,{c.stream});
    Call(0xb9d8e0,a);
}
#include "../draw_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    dev9[0] = 0x13a71d4;
    dev9[0x9c/4] = P(&d9);
    dev10[0] = 0x13a79b4;
    dev10[0xd4/4] = P(&d10);
    return Run(argc > 1 ? std::atoi(argv[1]) : 16000);
}
