#include "bdf.h"
#include "../worldinfo_fixture.h"

namespace worldinfo {
struct World {
    U grid[3]{0,65,65};
    U map[0x1578/4]{P(grid),0,0,0,64,64};
    U raw[0x218/4]{0x139e654,P(map)};
    U self=P(raw);
    explicit World(File& file) { Call(0xa954e0,{0,self},{P(file.Data(0))}); }
    template<class T> void Read(U address) {
        T value{};
        Call(address,{0,self},{P(&value)});
        Print(value);
    }
    void PrintState() {
        Read<Vector3>(0xa968d0);
        Read<Vector4>(0xa96a10);
        Read<Vector4>(0xa96a70);
        Print(float(CallF(0xa96ad0,{0,self})));
        for (U fn:{0xa96930,0xa969a0}) {
            Block b;
            std::memcpy(&b,reinterpret_cast<void*>(Call(fn,{0,self})),sizeof b);
            Print(b);
        }
        Print(map[0x1534/4]);
        Print(map[0x1534/4]?map[0x1538/4]:Bits(-10000));
        for (unsigned k=0;k<4;++k) Print(map[0x153c/4+k]);
        for (U fn=0xa96bd0;fn<0xa96cf0;fn+=0x30) Read<Vector3>(fn);
        for (U fn=0xa96cf0;fn<0xa96db0;fn+=0x30) Read<Vector4>(fn);
        Read<Vector3>(0xa96db0);
        Read<Vector4>(0xa96de0);
        for (U fn:{0xa96e10,0xa96e20,0xa96e30}) Print(Call(fn,{0,self})&255);
        Read<Vector3>(0xa96e40);
        Read<Vector3>(0xa96e70);
        Print(float(CallF(0xa96ea0,{0,self})));
        Read<Vector3>(0xa96eb0);
    }
    void Set(const Block& a,const Block& b,Vector4 sun,Vector4 shadow,Vector3 dir,bool enable) {
        Call(0xa96900,{0,self},{P(&dir)});
        Call(0xa96940,{0,self},{P(&a)});
        Call(0xa969b0,{0,self},{P(&b)});
        Call(0xa96a40,{0,self},{P(&sun)});
        Call(0xa96aa0,{0,self},{P(&shadow)});
        Call(0xa96ae0,{0,self},{U(enable)});
        Call(0xa96af0,{0,self},{Bits(b[6])});
        for (U i=0;i<3;++i) Call(0xa96b10+i*0x20,{0,self},{Bits(b[4+i])});
    }
    void Playable(Rect2i r) {
        Call(0xa96b70,{0,self},{P(&r)});
        Read<Rect2i>(0xa94be0);
    }
    void Test(Vector3 p) { Print(Call(0xa96b80,{0,self},{P(&p)})&255); }
};
} // namespace worldinfo

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    SetImport(0x10c5464,reinterpret_cast<void*>(Counter));
    SetImport(0x10c5468,reinterpret_cast<void*>(Frequency));
    return worldinfo::Run<worldinfo::World>(argc,argv);
}
