#include "navwave_driver.h"
#include <cstdarg>
#include "../navschedule_fixture.h"
namespace navschedule {
using namespace nav32;
static int __cdecl Format(char* dst,std::size_t n,const char* fmt,va_list args) {
    return _vsnprintf(dst,n,fmt,args);
}
struct OriginalManager {
    U manager=0,hold[slots]{};
    explicit OriginalManager(const Scene& d) {
        Call(0xb4dae0,{0,0,0,0,P(&manager)});
        auto cost=Call(0xb4dbb0,{d.h,d.w},{P(&manager),0});
        std::memcpy(reinterpret_cast<void*>(Read(Read(Read(cost))+12)),d.costs.data(),d.costs.size());
        Call(0xb4db90,{P(&manager)});
        Call(0xb4dde0,{P(&manager)},{d.reuse});
        Priority(d.priority);
    }
    ~OriginalManager() { Call(0xb4db50,{0,0,0,0,0,P(&manager)}); }
    void Priority(bool enabled) { Call(0xb4dd80,{0,0,0,0,0,P(&manager)},{enabled}); }
    void Tick(U tick) { Call(0xb4d9c0,{},{manager,tick}); }
    void Drop(U j) {
        if (hold[j]) Call(0x6646a0,{0,0,0,0,0,hold[j]});
        hold[j]=0;
    }
    void Add(U j,const Order& o) {
        float goal[]{float(o.goal.x),float(o.goal.z)};
        auto h=Call(0xb4dcd0,{P(&manager),0},{P(goal),Pack(o.start),Bits(float(o.radius))});
        U owner=Read(h);
        if (!owner) std::abort();
        hold[j]=owner;
        Write(owner+4,Read(owner+4)+1);
        U r=Read(Read(Read(owner)));
        Byte(r+0x18)|=o.flags;
        if (!(Call(0xb4ad90,{r},{j+1,Pack(o.start),0})&255)) std::abort();
    }
    void Dump(bool grid) {
        Out(Byte(manager)&3);Out(Read(manager+0x98));
        Out((Read(manager+0x68)-Read(manager+0x64))/12-1-Read(manager+0x78));
        U table=Read(manager+0x30);
        for (U i=Read(table+4);i;i=Read(table+12*i+4)) {
            U h=Read(Read(table+12*i)),r=Read(Read(h));
            Out(i);Out(Byte(h+8)&1);Out(Read(r+0x14));
            Out(Read(r+1));Out(Read(r+5));Out(Byte(r+0x18));
            Out(Byte(r+0x1c));Out(Byte(r+0x1d));
            Out(Read(r+0x20));Out(Read(r+0x24));Out(Read(r+0x2c));
            Out(Read(r+0x34));Out(Read(r+0x38));Out(Read(r+0x44));
            for (U key=1;key<=slots;++key) {
                U head=Read(r+0x4c),p=Read(head+16);
                while (p!=head && Read(p)!=key) p=Read(p+(key<Read(p)?12:20));
                if (p!=head) {Out(key);Out(Read(p+8)&65535);}
            }
            U dir=Read(r+0x68);
            Out(bool(dir));
            if (!dir) continue;
            auto p=Read(dir);
            Out(Read(p));Out(Read(p+8));Out(Read(p+12));Out(Byte(p+20)&3);
            Out(Read(r+0x6c)==dir);
            if (grid) DumpGrid(reinterpret_cast<B*>(Read(p+24)),Read(p+4));
        }
        Out(0);
    }
};
} // namespace navschedule
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    navwave::Setup();
    HookJump(0xf21edc,reinterpret_cast<void*>(navschedule::Format));
    return navschedule::Run<navschedule::OriginalManager>(argc,argv);
}
