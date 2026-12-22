#include "bdf.h"
#include "height_map.h"
#include "../mapdata_fixture.h"

namespace mapdata {
struct Map {
    U raw[0x1578/4]{};
    U Self() const { return P(raw); }
    terrain32::Map& Heights() const { return *reinterpret_cast<terrain32::Map*>(raw[0]); }
    int Width() const { return Heights().Width()-1; }
    int Height() const { return Heights().Height()-1; }
    U Word(const File& f,unsigned offset) const {
        U v;
        std::memcpy(&v,f.Data(0)+offset,4);
        return v;
    }
    Map(File& f,File& info) {
        auto w=Word(f,4),h=Word(f,8);
        Check(Call(0x626fb0,{0,0,0,0,h-1},{Self(),w-1})==Self());
        Check(Width()==int(w-1) && Height()==int(h-1));
        Check(raw[0x1534/4]%256==0 && raw[0x1538/4]==0 && raw[0x153c/4]==Bits(-1));
        Check(!raw[0x1540/4] && !raw[0x1544/4] && !raw[0x1548/4]);
        Check(Get(0,0)==1 && Get(Width()-1,Height()-1)==1);
        // The two transfers in 0xa95c01..0xa95c4f use relocated BDF slots.
        std::memcpy(Heights().Data(),f.Resolve(0,16),w*h*2);
        auto slot=Call(0xa94b20,{Self()});
        Check(slot==Self()+0x1428);
        auto cells=reinterpret_cast<void*>(*reinterpret_cast<U*>(slot));
        auto n=(w-1)*(h-1);
        if (Word(f,0)==1) std::memset(cells,0,n);
        else std::memcpy(cells,f.Resolve(0,24),n);
        Heights().UpdateRanges({0,0,INT32_MAX,INT32_MAX});
        Call(0xa94b30,{Self(),U(Word(info,0x30)!=0)});
        Call(0xa94b40,{Self(),0,0,0,0,0,Word(info,0xd8)});
        for (U i=0;i<4;++i) Call(0xa94b50+i*16,{Self(),0,0,0,0,0,Word(info,0xdc+i*4)});
    }
    Map(const Map& other) {
        Check(Call(0x626e30,{},{Self(),other.Self()})==Self());
        Check(raw[0]!=other.raw[0] && raw[0x1428/4]!=other.raw[0x1428/4]);
    }
    ~Map() { Call(0x627110,{},{Self()}); }
    void Digests() const {
        Print(Digest(Heights().Data(),std::size_t(Width()+1)*(Height()+1)*2));
        Print(Digest(reinterpret_cast<void*>(raw[0x1428/4]),std::size_t(Width())*Height()));
    }
    void Describe() const {
        Print(Area());
        Print(raw[0x1534/4]&255u);
        Print(CallSSE(0x5e4030,{Self()}));
        Print(CallSSE(0x704230,{0,Self()}));
        for (int i=0;i<4;++i) Print(raw[0x153c/4+i]);
        Print(U((raw[7]-raw[6])/20));
        Print(Digest(raw+0x1434/4,256));
    }
    bool Area(const Rect2i& r) { return Call(0x627700,{P(&r)},{Self()})&255u; }
    Rect2i Area() const { return {int(raw[2]),int(raw[3]),int(raw[4]),int(raw[5])}; }
    U Get(int x,int z) const { return Call(0x6277a0,{0,Self(),U(x),0,U(z)})&255u; }
    U Blocked(int x,int z) const { return Call(0x627800,{0,Self(),U(x),0,U(z)})&255u; }
    void Set(int x,int z,U kind) { Call(0x6277d0,{0,Self(),U(x),0,U(z)},{kind}); }
    void Probe(const Vector3& p,float offset) const {
        U settings[14]{};
        settings[13]=Bits(offset);
        Print(CallSSE(0x6275f0,{P(&p),Self()}));
        for (U layer:{1u,4u,8u,16u})
            Print(CallF(0x5e41a0,{0,Self()},{layer,0,0,0,0,Bits(p.x),Bits(p.y),Bits(p.z),P(settings)}));
    }
};
} // namespace mapdata

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    SetImport(0x10c5464,reinterpret_cast<void*>(Counter));
    SetImport(0x10c5468,reinterpret_cast<void*>(Frequency));
    Call(0x10671e0);
    Call(0x106c0c0);
    Call(0x106c0a0);
    return mapdata::Run<mapdata::Map>(argc,argv);
}
