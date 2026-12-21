#include "orig32.h"
#include "../simcoords_fixture.h"

namespace simcoords {
void Test(const Input& s) {
    U map[0x1578/4]{};
    U heightmap[]{P(s.heights.data()),U(s.w),U(s.h)};
    map[0]=P(heightmap);
    map[0x1534/4]=s.wet;
    map[0x1538/4]=Bits(s.water);
    U terrain=P(map),layer=U(s.layers),w=U(s.sx),h=U(s.sz);
    std::array<uint8_t,16> fp{s.width,s.height,s.caps,s.flags};
    auto other=fp;
    if (s.change<16) other[s.change]^=0x80;
    Print(Call(0x541a60,{0,P(&fp),P(&other)})&255u);
    U invalid=Call(0x541a30);
    Check(invalid==Call(0x541a30) && *reinterpret_cast<U*>(invalid)==0x80008000);
    int16_t cell[2]{};
    U f=P(&fp),c=P(cell);
    Call(0x543fe0,{c});
    Print(cell);
    Call(0x543f40,{c},{U(s.cx),U(s.cz)});
    Check(int16_t(Call(0x543f30,{c}))==s.cx && int16_t(Call(0x543f20,{c}))==s.cz);
    Print(cell);
    U packed=U(std::uint16_t(s.cx))|(U(std::uint16_t(s.cz))<<16);
    U opposite=packed^0xffffffffu;
    for (U dest:{packed,opposite,0x80008000u,0x7fff7fffu})
        Print(Call(0x83a950,{},{packed,dest}));
    Check(Call(0x83a950,{},{0x80008000,0x7fff7fff})==131070);
    float coords[]{s.x,s.z};
    U p=P(coords);
    Check(CallSSE(0x543f70,{p})==Bits(s.x) && CallSSE(0x543f60,{p})==Bits(s.z));
    Rect2i rect{};
    U r=P(&rect);
    Check(Call(0x541ad0,{r,0,c,0,f})==r);
    Print(rect);
    Check(Call(0x541af0,{r,p,0,0,h,w})==r);
    Print(rect);
    Check(Call(0x541b60,{0,f,p},{r})==r);
    Print(rect);
    Print(CallF(0x5418b0,{terrain},{Bits(s.x),Bits(s.z)}));
    Print(CallSSE(0x5418d0,{0,0,0,0,terrain},{Bits(s.x),Bits(s.z)}));
    Print(CallF(0x541be0,{0,0,0,0,terrain},{Bits(s.x),Bits(s.z),layer}));
    Vector3 v{};
    U out=P(&v);
    Check(Call(0x541c40,{c,0,0,0,out,terrain},{layer,w,h})==out);
    Print(v);
    Check(Call(0x541cf0,{f,out,0,0,0,terrain},{c})==out);
    Print(v);
    Check(Call(0x541d20,{p,0,0,0,out,terrain},{f})==out);
    Print(v);
    Check(Call(0x541db0,{f,layer},{out,terrain,p})==out);
    Print(v);
    Check(Call(0x543f80,{c,p},{w,h})==c);
    Print(cell);
}
} // namespace simcoords
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return simcoords::Run(argc,argv,simcoords::Test);
}
