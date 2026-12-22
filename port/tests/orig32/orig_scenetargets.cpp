#include "orig32.h"
#include "../scenetargets_fixture.h"

namespace targettest {
static U& Word(U addr) { return *reinterpret_cast<U*>(addr); }
template<class Fn> static U Address(Fn f) { return P(reinterpret_cast<void*>(f)); }
struct Owner {
    U table,strong,weak,tag;
    Trace* trace;
};
static void __thiscall Dispose(Owner* p) {
    Check(!p->strong && p->weak==1);
    p->trace->Release(p->tag);
}
static void __thiscall Destroy(Owner* p) {
    Check(!p->strong && !p->weak);
    p->table=0;
}
static U methods[14],services[2],control[]{0,Address(Dispose),Address(Destroy)};
struct Original {
    U table=P(methods);
    Trace trace;
    U view[0xce8/4]{},session[0x40/4]{},world[2]{},map[1]{},height[3]{};
    Owner owners[16]{};
    explicit Original(bool dual) {
        Word(0x18f9764)=P(this);
        view[0x198/4]=dual?2:1;
        world[1]=P(map);
        map[0]=P(height);
    }
    ~Original() {
        for (auto& o:owners) Check(!o.table);
        Word(0x18ca588)=Word(0x18ca5c0)=Word(0x18f9764)=0;
    }
    void Set(bool active,U mode,U w,U h) {
        Word(0x18ca588)=active?P(view):0;
        session[0x34/4]=mode==2 ? P(world):0;
        height[1]=w+1;height[2]=h+1;
        U p=mode?P(session):0;
        Call(0xa04d80,{0,p});
        Check(Word(0x18ca5c0)==p && Call(0xa04dd0)==p && Call(0xa04de0)==session[0x34/4]);
    }
    void Allocate(int w,int h) {
        int size[]{w,h};
        Call(0xa002b0,{0,P(size)},{P(view)});
    }
    void Release() { Call(0xa004d0,{P(view)}); }
    void State() {
        for (U k=0;k<4;++k) {
            U slot=P(view)+0xcc0+k*8;
            auto* owner=reinterpret_cast<Owner*>(Word(slot+4));
            if (owner) Check(owner->strong==1 && owner->weak==1 && owner->tag==Word(slot));
            else Check(!Word(slot));
            std::printf(" %u",Word(slot));
        }
    }
};
static U __thiscall Device(U self) { return Word(self+4); }
static U* __thiscall Create(Original* self,U* result,const U* spec) {
    Check(spec[0]==0x1340200);
    U tag=self->trace.Create(spec[1],spec[2],spec[3],spec[4]&255,spec[5],spec[6],spec[7]);
    result[0]=tag;result[1]=0;
    if (tag) {
        Check(tag<16);
        Owner& o=self->owners[tag];
        o={P(control),1,1,tag,&self->trace};
        result[1]=P(&o);
    }
    return result;
}
} // namespace targettest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    using namespace targettest;
    *reinterpret_cast<unsigned char*>(0x1937314)=1;
    Word(0x18f9760)=P(services);
    services[1]=Address(Device);
    methods[11]=Address(Create);
    return Cases<Original>(argc,argv);
}
