#include "shape_batch.h"
#include "../wireprim_fixture.h"
namespace shapes {
template<class T>
void Inserts(const T* values) {
    T local[8]{};
    struct FastVector { T *first,*end,*limit,*original; } v{local,local,local+8,local};
    auto report=[&]() { Storage(v.first,v.end,v.limit,v.first!=v.original); };
    auto insert=[&](int at,int first,int count) {
        Call(sizeof(T)==2 ? 0x45d990 : 0x45d7e0,{P(&v)},
             {P(v.first+at),P(values+first),P(values+first+count)});
        report();
    };
    insert(0,0,3);
    insert(1,3,1);
    insert(3,4,3);
    insert(2,7,5);
    insert(5,12,11);
    Call(sizeof(T)==2 ? 0x45d780 : 0x45d6b0,{0,0,0,0,P(&v)});
    report();
    Call(sizeof(T)==2 ? 0x45d780 : 0x45d6b0,{0,0,0,0,P(&v)});
    report();
}
static int __cdecl Move(void* dst,U capacity,const void* src,U bytes) {
    if (bytes>capacity) std::abort();
    std::memmove(dst,src,bytes);
    return 0;
}
void Test(Session& s,const Case& t) {
    Vertex initial{};
    Call(0x459ae0,{0,P(&initial)});
    floats::Print(initial.color);
    floats::Print(*reinterpret_cast<const float(*)[4]>(0x15a05c0));
    float rotation[4]{};
    using floats::Bits;
    Call(0x490160,{0,P(rotation)},{Bits(t.q[0]),Bits(t.q[1]),Bits(t.q[2]),Bits(t.q[3])});
    floats::Print(rotation);
    Inserts(t.vertices);
    Inserts(t.indices);
    U batch=P(&s),origin=P(&t.origin),radius=Bits(t.r);
    Call(0x43b570,{batch},{P(t.vertices),P(t.vertices+1),P(t.vertices+2)});
    Call(0x459af0,{},{batch,origin,P(&t.x),P(&t.y)});
    Call(0x459ec0,{0,P(&t.z)},{batch,origin,radius});
    s.Flush();
    Call(0x459fa0,{0,0,0,0,0,origin},{batch,radius});
    s.Flush();
    Call(0x45a190,{0,0,0,0,0,origin},{batch,P(rotation),radius});
    Call(0x45a3d0,{P(&t.matrix),0,0,0,batch},{radius});
    Vec box[]{t.origin,t.x,t.y,t.z,t.extent};
    Call(0x45a620,{P(box),t.color,0,0,batch});
    Call(0x45ac30,{t.color,P(&t.y),0,0,batch},{origin,P(&t.x)});
}
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    shapes::InitShapes();
    HookJump(0xefde0a,reinterpret_cast<void*>(&shapes::Move));
    Call(0x1098220);
    return shapes::Run(argc,argv);
}
