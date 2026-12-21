#include "../textureowner_fixture.h"
#include "queues9.h"

struct RawBytes {
    const char* ptr;
    U* control;
    const char *begin,*end;
};
struct RawTexture {
    U vf,source,proxy;
    union { char buf[16]; char* ptr; };
    U length,capacity;
    RawBytes bytes;
    U options[8];
    void Dump() const {
        Fields(source,capacity<16 ? buf : ptr,bytes.control ? bytes.control[1] : 0,
               U(bytes.end)-U(bytes.begin),options);
    }
};
static_assert(sizeof(RawTexture)==0x54);
static void Formats(U x) {
    Regs r{0,0,x};
    U f[]{Call(0xbaba50,r),Call(0xbaba70,r),Call(0xbb8710,r),Call(0xbb8730,r)};
    floats::Print(f);
}
static void Apply(const char* name,U type,U format,U level,bool worker,bool lock) {
    using namespace queues9;
    RawBytes bytes{};
    RawTexture c{};
    Call(0xb5abb0,{0,sizeof data},{P(&bytes),P(data)});
    Call(0xb99db0,{0,0,0,0,P(&c),P(&bytes)},{P(name),format,32,64});
    c.options[0]=type;
    c.options[3]=level;
    U a[0x64/4]{},b[0x74/4]{};
    Call(0xbab350,{0,0,0,0,0,P(&c)},{P(a),P(&t9)});
    reinterpret_cast<RawTexture*>(a+1)->Dump();
    Regs get{0,0,0,0,P(a)};
    Check(Call(0xbab9d0,get)==P(&t9) && bool(Call(0xbab9f0,get))==(type==1) &&
          bool(Call(0xbaba10,get))==(type==2) && bool(Call(0xbaba30,get))==(type==3));
    if (type==1 && lock) {
        U mapping[4]{},rect[4]{};
        Call(0xbab480,{0,P(a)},{P(mapping),level,P(rect),2});
    }
    if (worker) Thread(2);
    Call(0xbab330,{0,P(a)},{0});
    Thread(1);
    std::putchar('|');
    Call(0xbaba90);
    c.Dump();
    Call(0xbb81c0,{0,P(&t10),P(&c)},{P(b),P(&view)});
    reinterpret_cast<RawTexture*>(b+1)->Dump();
    std::printf("[%d%d]",Call(0xbb8600,{P(b)})!=0,Call(0xbb8610,{P(b)})!=0);
    floats::Print(Call(0xbb8750,{P(b)}));
    Call(0xbb81a0,{0,P(b)},{0});
    c.Dump();
    Call(0xb99e50,{0,P(&c)});
    Call(0xb5b170,{P(&bytes)});
}
#include "../textureowner_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    queues9::Init(nullptr);
    int ret=Run(argc>1 ? std::atoi(argv[1]) : 10);
    queues9::Finish();
    return ret;
}
