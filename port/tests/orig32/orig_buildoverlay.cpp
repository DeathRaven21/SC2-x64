#include "shape_batch.h"
#include "unit_types.h"
#include "user_command.h"
#include "../buildoverlay_fixture.h"

namespace buildoverlay {
using bvser32::Word;
static void __stdcall Select(U,const char* name) { std::printf("%s ",name); }
static U* Solid(U* out,U color) {
    if (color!=~0u) std::abort();
    out[0]=out[1]=0;
    return out;
}
static void __stdcall Bind(U) { std::putchar('w'); }
struct Test {
    Terrain terrain;
    shapes::Session batch;
    U bp[2][0x900/4]{},camera[0x580/4]{},map[0x1550/4]{};
    U view[0x420/4]{},bridge[0x40/4]{},data[2]{};
    Test() {
        view[0x34/4]=P(bridge);
        bridge[0x34/4]=P(data);
        data[1]=P(map);
    }
    void Check(const Sample& s) {
        Word(0x1526730)=Bits(s.minimum);
        std::memcpy(camera+0x544/4,s.pixel,sizeof s.pixel);
        std::memcpy(camera+0x1c/4,s.projection,sizeof s.projection);
        std::memcpy(camera+0x5c/4,s.view,sizeof s.view);
        map[0x1534/4]=s.water;
        map[0x1538/4]=Bits(s.level);
        for (unsigned i=0;i<2;++i) {
            U p=P(bp[i]);
            const auto& v=s.bp[i];
            Word(p)=0x135aef0;
            Word(p+0xdc)=v.width|(v.depth<<8);
            Word(p+0x784)=Bits(v.x);Word(p+0x788)=Bits(v.z);
            Word(p+0x78c)=Bits(v.skirtWidth);Word(p+0x790)=Bits(v.skirtDepth);
            Word(p+0x75c)=Bits(v.limit);
        }
        struct Field { const std::uint16_t* data; int width,height; } field{terrain.data.data(),257,257};
        Call(0xa5de70,{0,0,0,0,P(&s.point[0]),P(bp[0])},
             {P(view),P(&batch),s.color,P(&field),P(camera)});
        batch.Flush();
        usercmd32::Database db{0};
        Word(0x18ca63c)=P(view);
        view[0x414/4]=db.Address();
        for (U i=0;i<s.count;++i) {
            U constant[15]{ids[i],~0u,0x3f800000};
            constant[7]=P(bp[i&1]);
            constant[14]=15;
            U c=db.Create(P(constant),false,1);
            Word(c+0x50)=(i&1)?2:10;
            Word(c+0x54)=2;
            Word(c+0x58)=0xf0000000;
            std::memcpy(reinterpret_cast<void*>(c+0x5c),s.point+i,12);
            if ((s.changeType>>i)&1) Call(0xaa7360,{},{c,2,(i&1)?10u:2u});
            if ((s.move>>i)&1) {
                U target[6]{2,0,0};
                std::memcpy(target+3,s.point+i+1,12);
                Call(0xaa72e0,{},{c,3,P(target)});
            }
        }
        Call(0xa5e030,{},{P(view),P(camera),P(&batch)});
        Word(0x18ca63c)=0;
    }
};
} // namespace buildoverlay

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    unit32::Register();
    Call(0x1069950);
    Call(0x1069ef0);
    Call(0xb661b0);
    shapes::InitShapes();
    HookJump(0x43a590,reinterpret_cast<void*>(buildoverlay::Select));
    HookJump(0x44d3d0,reinterpret_cast<void*>(buildoverlay::Solid));
    HookJump(0x43a9d0,reinterpret_cast<void*>(buildoverlay::Bind));
    buildoverlay::Test test;
    return buildoverlay::Run(argc,argv,[&](const auto& s){ test.Check(s); });
}
