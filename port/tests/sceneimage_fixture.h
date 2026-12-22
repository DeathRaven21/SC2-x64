#pragma once
#include "uiscene_fixture.h"
#include "prim_batch_fixture.h"
#include <array>

namespace sceneimage {
using U=std::uint32_t;
using Byte=std::uint8_t;
using floats::Bits;
using floats::FromBits;

inline void Check(bool ok) { if (!ok) std::abort(); }
struct Case {
    U i;
    U ScreenWidth() const { return i%43==18?0xfffffffeu:1270+i%23; }
    U ScreenHeight() const { return i%29==17?0x80000000u:700+i%19; }
    float SheetX() const { return 13.5f+float(i%91); }
    float SheetY() const { return 101.25f+float(i%19); }
    U Width() const { return i%13; }
    U Height() const { return i%17; }
    bool Locked() const { return i%5!=3; }
    U Tiled() const { return i%4==3?2:i%2; }
    bool Queued() const { return (i/4)%2; }
    U Color() const { return (i+37)*2654435761u; }
    float Opacity() const {
        constexpr U values[]={0,0x3f000000,0x3f800000,0x3f802000,0xbf355555,
                              0x7fc00001,0x7f800000,0x7f812345,0x3f010101,0x3eaaaaab};
        return FromBits(values[i%10]);
    }
    float Rotation() const { return i&8?0.f:(float(i%113)-37.f)*.016f; }
    float UVRotation() const { return i%7<4?0.f:(float(i%21)-5.f)*.036f; }
    const char* Name() const {
        constexpr const char* names[]={"","missing","foo","fixture/first_texture_with_spaces.dds"};
        return names[(i/9)%4];
    }
    std::array<U,7> Bounds() const {
        return {i%81-32,96+i%107,i%17+9,i%33+123,0x11223344,0xaabbccdd,Bits(Rotation())};
    }
    std::array<U,4> UV() const { return {Bits(.25f),Bits(.875f),Bits(1.25f),Bits(-.25f)}; }
    float SpeedX() const { return i&16?float(int(i%23)-15)*.02f:0.f; }
    float SpeedY() const { return i&32?float(int(i%29)-5)*.05f:0.f; }
    float Elapsed() const { return float(int(i%115)-12)*.03125f; }
    bool Pivot() const { return i&64; }
    bool UVPivot() const { return i&128; }
    bool Custom() const { return i%3==1; }

    Bytes Make() const {
        uiscene::Packed p;
        p.Space(152);Put(p.raw,0,1280);Put(p.raw,4,720);
        U pos=p.Space(128),rect=p.Space(28),uv=p.Space(16);
        Put(p.raw,8,1);p.Link(12,pos);
        p.Link(pos+16,rect);p.String(pos+20,"fixture");p.String(pos+24,"");
        Put(p.raw,pos+28,9);Put(p.raw,pos+32,1);
        Put(p.raw,pos+108,Bits(Opacity()));p.String(pos+112,Name());p.Link(pos+116,uv);
        Put(p.raw,pos+120,Color());Put(p.raw,pos+124,Tiled());
        for (unsigned n=0;n<7;++n) Put(p.raw,rect+n*4,Bounds()[n]);
        for (unsigned n=0;n<4;++n) Put(p.raw,uv+n*4,UV()[n]);
        return p.Finish();
    }
};

inline Case config{};
inline std::array<Byte,13*17*4+255> src,out;
inline U serial;
inline bool Load(const char* name) {
    std::printf(" L[%s]",name);
    if (!std::strcmp(name,"missing")) return false;
    ++serial;
    return true;
}
inline void Create(U w,U h,U format) {
    Check(w==config.Width() && h==config.Height() && format==2);
    std::printf(" C%u/%u",w,h);
    ++serial;
}
inline bool Lock(U& pitch,void*& dst) {
    std::printf(" lock");
    pitch=config.Width()*4+12;
    dst=out.data();
    return config.Locked();
}
inline bool Unlock() { std::printf(" unlock");return true; }
inline void Size() { std::printf(" size"); }
inline void Get() { std::printf(" get"); }
inline void Draw(U key) { std::printf(" draw%u",key); }
inline void Shader(const char* name) { std::printf(" %s",name); }
inline void Custom() { std::printf(" custom"); }
inline void State(const char* path,U key,U alpha,U tint,const void* uv,U names,U widgets) {
    U bits[4];
    std::memcpy(bits,uv,16);
    std::printf(" [%s:%u/%08x.%08x:%08x,%08x,%08x,%08x:%u.%u]",
                path,key,alpha,tint,bits[0],bits[1],bits[2],bits[3],names,widgets);
}

template<class Probe> int Run(int argc,char** argv) {
    auto n=argc>1?U(std::atoi(argv[1])):256;
    (void)&uiscene::Generate;
    for (U i=0;i<n;++i) {
        config={i};
        for (U j=0;j<src.size();++j) src[j]=Byte(i*19+j*151);
        out.fill(0x6d);
        serial=0;
        std::printf("%u",i);
        Probe p;
        p.Report();
        p.Refresh();
        p.Set(config.Name());
        p.Report();
        p.Collect(true);
        p.Set("queued");
        p.Set("another queue entry.dds");
        p.Report();
        p.Finish();
        p.Report();
        p.Set("missing");
        p.Refresh();
        p.Report();
        p.Set("abc.dds");
        p.Refresh();
        p.Set("ABC.dds");
        p.Update();
        p.Report();
        p.Render();
        p.Set(nullptr);
        p.Report();
        p.Render();
        p.SetPixels();
        p.Report();
        std::printf(" pixels%08x",geometry::Digest(out.data(),out.size()));
        p.Render();
        p.Set("");
        p.Report();
        std::puts("");
    }
    return 0;
}
} // namespace sceneimage