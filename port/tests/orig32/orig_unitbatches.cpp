#include "orig32.h"
#include "../unitbatches_fixture.h"

namespace unitbatches {
static U service[16],shaders[32],device[57],renderer[40],native[96],*api=native;
static U entry[16],entries[]{P(entry)};
static U __thiscall Library(U) { return P(shaders); }
static U __thiscall Renderer(U) { return P(renderer); }
static U __thiscall Context(U) {
    static U ctx[6]{0,1,0,0,256,0};
    return P(ctx);
}
static long __stdcall Constants(U,U index,const Matrix* p,U registers) {
    Check(index==23);
    Matrices(p,registers);
    return 0;
}
static void __thiscall Buffer(U,U slot,U id,U control,U n,U first) {
    Check(!control);
    Stream(slot,id,n,first);
}
static void __thiscall Draw(U,U* d) { Indexed(d[1],d[2],d[3],d[4],d[5],d[6]); }
template<class F> U Addr(F fn) { return P(reinterpret_cast<void*>(fn)); }
static void Install() {
    *reinterpret_cast<uint8_t*>(0x1937314)=1;
    *reinterpret_cast<U*>(0x18f9760)=P(service);
    *reinterpret_cast<U*>(0x18f3238)=P(renderer);
    *reinterpret_cast<U*>(0x1527ba8)=0;
    *reinterpret_cast<U*>(0x1527bac)=~0u;
    service[1]=Addr(Renderer);
    service[15]=Addr(Library);
    shaders[0x74/4]=P(entries);
    entry[3]=23;
    renderer[0]=P(device);
    renderer[39]=P(&api);
    native[0x178/4]=Addr(Constants);
    device[2]=Addr(Context);
    device[0xbc/4]=Addr(Buffer);
    device[0xe0/4]=Addr(Draw);
    *reinterpret_cast<std::uint8_t*>(0x151ffa5)=1;
    Call(0xba90c0);
    Call(0xba92a0);
    Call(0xbb7510);
}
void Test(const Case& t) {
    U batch[48]{},model[40]{},uv[14]{};
    batch[1]=t.total;
    batch[3]=t.bones;
    batch[0x1c/4]=t.limit;
    batch[0x28/4]=t.slot;
    batch[0x44/4]=P(model);
    model[0x68/4]=t.bones%4+1;
    model[0x78/4]=10;
    for (U i=0;i<6;++i) {
        batch[0x4c/4+2*i]=20+i;
        batch[0x7c/4+i]=P(uv);
    }
    for (U i=0;i<7;++i) if (i!=t.section || t.uv) uv[2*i]=30+i;
    batch[0x9c/4]=P(palette.data());
    Call(0x9edf10,{0,0,0,0,P(batch)},{t.count,t.skin,t.first,t.indices,t.low,t.vertices,t.section});
}
} // namespace unitbatches

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    unitbatches::Install();
    return unitbatches::Run(argc,argv,unitbatches::Test);
}