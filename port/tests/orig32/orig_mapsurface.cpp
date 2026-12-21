#include "height_map.h"
#include "geometree.h"
#include "../mapsurface_fixture.h"

namespace surfacetest {
void Test(terrain32::Map& m,const planes32::Ray& ray,Vector3 a,Vector3 b) {
    static unsigned count;
    Scene c(count++,a,b);
    U map[0x1578/4]{P(&m)},wrapper[2]{},model[6]{};
    map[0x1534/4]=c.wet;
    map[0x1538/4]=Bits(c.water);
    geo32::Tree tree(40,12,10);
    if (c.WithTree()) {
        auto cursor=c.mesh.bytes.data();
        const std::uint8_t* p=cursor;
        tree.Read(p);
        tree.baseVertex=tree.baseIndex=1;
        tree.vertices=c.mesh.vertices;
        tree.stride=sizeof(lines::Vertex);
        tree.indices=c.mesh.indices;
        model[5]=P(&tree);
        wrapper[1]=P(model);
        map[0x1570/4]=P(wrapper);
    }
    const auto& pos=ray.origin;
    Vector3 result{};
    U contact[3]{Bits(-777.f),Bits(-999.f),123};
    gpg::AxisAlignedBox bounds{};
    Call(0x627200,{0,0,0,0,0,P(map)},{P(&bounds)});
    Print(bounds);
    Print(CallSSE(0x5e4030,{P(map)}));
    Print(CallSSE(0x5e4050,{P(map)}));
    Print(Call(0x629160,{0,0,0,0,P(&c.unusual)})&255u);
    Call(0x629040,{0,P(&ray),P(&c.plane),0,P(&result),P(contact)});
    Print(result);
    Print(contact);
    Call(0x627260,{P(contact)},{P(map),P(&result),P(&ray)});
    Print(result);
    Print(contact);
    Call(0x627260,{},{P(map),P(&result),P(&ray)});
    Print(result);
    Call(0x627460,{0,0,0,0,0,P(&ray)},{P(map),P(&result)});
    Print(result);
    float distance=0;
    bool hit=c.WithTree() && (Call(0x4910b0,{},{P(&tree),P(&pos),P(&ray.direction),P(&distance)})&255u);
    Print(U(hit));
    if (hit) {
        Call(0x627500,{0,0,0,0,0,P(&ray)},{P(map),P(&result)});
        Print(result);
    }
    Print(CallSSE(0x6275f0,{P(&pos),P(map)}));
    float terrain=0,surface=0;
    Call(0x627670,{0,0,0,0,P(&pos),P(&terrain)},{P(map),P(&surface)});
    Print(terrain);
    Print(surface);
    Print(CallSSE(0x6276c0,{0,0,0,0,P(&pos),P(map)}));
    U settings[14]{};
    settings[0x34/4]=Bits(c.offset);
    for (auto layer:layers)
        Print(CallF(0x5e41a0,{0,P(map)},{U(layer),0,0,0,0,Bits(pos.x),Bits(pos.y),Bits(pos.z),P(settings)}));
}
} // namespace surfacetest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    Call(0x10671e0);
    Call(0x106c0c0);
    Call(0x106c0a0);
    return heighttrace::Run<terrain32::Map,planes32::Ray>(argc,argv,surfacetest::Test);
}
