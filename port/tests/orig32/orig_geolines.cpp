#include "geometree.h"
#include "../geolines_fixture.h"

namespace lines {
void Test(const Case& c) {
    using floats::Bits;
    floats::Print(CallF(0x4956c0,{},{Bits(c.sides.x),Bits(c.sides.y),Bits(c.sides.z)}));
    unsigned a=P(&c.tri.a),b=P(&c.tri.b),z=P(&c.tri.c);
    auto low=P(&c.box.low),high=P(&c.box.high);
    auto origin=P(&c.origin),direction=P(&c.direction);
    std::printf("%d ",Call(0x493250,{z,b,0,0,high,low},{a,P(&c.normal)})&255);
    Matrix4 axes{};
    for (int i=0;i<3;++i) for (int j=0;j<3;++j) axes.row[i][j]=c.axis[i][j];
    auto center=P(&c.center),extent=P(&c.extent),matrix=P(&axes);
    auto overlap=Call(0x494580,{0,center,high,0,matrix,extent},{low})&255;
    auto inside=Call(0x493a30,{z,b,0,0,matrix,extent},{center,a,P(&c.normal)})&255;
    std::printf("%d%d ",overlap,inside);
    float d=123;
    bool hit=Call(0x494c60,{0,0,0,0,low,origin},{P(&c.inverse),high,P(&d)})&255;
    Result(hit,d);
    hit=Call(0x494e60,{z,b,0,0,direction,a},{origin,P(&d)})&255;
    Result(hit,d);

    geo32::Tree tree(40,12,10);
    const auto* p=c.bytes.data();
    tree.Read(p);
    tree.baseVertex=tree.baseIndex=1;
    tree.indices=c.indices;
    tree.stride=sizeof(Vertex);
    hit=Call(0x4910b0,{},{P(&tree),origin,direction,P(&d)})&255;
    Result(hit,d);
    unsigned words[512]{44,99};
    geo32::Buffer<unsigned> output{0,words,words+2,words+512};
    unsigned first=~0u,last=0;
    auto collect=[&]() {
        Call(0x490a90,{},{P(&tree),center,matrix,extent,P(&output),P(&first),P(&last)});
        if (tree.traversal.size()) std::abort();
        std::printf("%u,%u ",first,last);
        for (auto p=output.first;p!=output.last;++p) std::printf("%u,",*p);
    };
    collect();
    tree.vertices=c.vertices;
    collect();
    hit=Call(0x4910b0,{},{P(&tree),origin,direction,P(&d)})&255;
    Result(hit,d);
    std::puts("");
}
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return lines::Run(argc,argv);
}
