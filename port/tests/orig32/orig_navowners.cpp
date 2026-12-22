#include "navwave_driver.h"
#include "../navowners_fixture.h"

namespace navowners {
using namespace nav32;
struct Original {
    U manager=0,owner=0,handle=0,state=0,weak[3]{},direction=0,refs[2]{};
    bool clearWeak;
    explicit Original(const Input& d):clearWeak(d.limit&1) {
        Call(0xb4dae0,{0,0,0,0,P(&manager)});
        Call(0xb4dbb0,{height,width},{P(&manager),0});
        Call(0xb4dc70,{height,width},{P(&manager),0});
        Call(0xb51c40,{P(&owner)});
        float goal[]{float(d.p.x),float(d.p.z)};
        U slot=Call(0xb4d880,{},{manager,P(&manager),0,P(goal),Bits(1.f),0});
        owner=Read(slot);handle=Read(owner);state=Read(Read(handle));
        Write(owner+4,Read(owner+4)+1);
        weak[0]=weak[2]=owner;
        Write(owner+8,Read(owner+8)+4);
        Call(0xb4f6b0,{P(refs)});
        U base=Call(0xefe00e,{},{16});
        Write(base,base+16);
        refs[0]=base+4;refs[1]=base+16;
        std::memcpy(reinterpret_cast<void*>(refs[0]),weak,sizeof weak);
    }
    ~Original() { Call(0xb4db50,{0,0,0,0,0,P(&manager)}); }
    void Add(U id,Cell p) {
        U entry[]{id,Pack(p),65535},result[2]{};
        Call(0xb4ec50,{state+0x44},{P(result),P(entry),P(entry+1)});
    }
    void Points(Input& d,U n) {
        U v=state+0x70;
        Call(0xb4ee10,{v});
        Out(Call(0xb4ee50,{v})&255);
        for (U i=0;i<n;++i) {
            Cell cell{std::int16_t(d.Next()),std::int16_t(d.Next())};
            Call(0xb4ee80,{v},{P(&cell)});
        }
        U a=Call(0xb4ee60,{v}),b=Call(0xb4ee70,{v});
        Out((b-a)/4);
        for (;a!=b;a+=4) Out(Read(a));
        Call(0xb4ee40,{v});
        Out(Call(0xb4ee50,{v})&255);
        Call(0xb4ee20,{v});
        Call(0xb4ee10,{v});
    }
    void Assign(U id,bool publish,bool empty) {
        U raw=0,ref=0;
        Call(0xb4ed20,{P(&ref)});
        if (!empty) {
            raw=Call(0xefe00e,{},{28});
            std::memset(reinterpret_cast<void*>(raw),0,28);
            Write(raw+12,id);
            Write(raw+24,Call(0xefe00e,{},{49}));
        }
        if (publish && raw) {
            ref=Call(0xefe00e,{},{12});
            Call(0xb51b90,{ref,raw});Call(0xb51ba0,{ref});
        } else Call(0xb4ed30,{0,0,0,0,raw},{P(&ref)});
        if (Call(0xb4eda0,{P(&ref)})!=raw || (ref && Call(0xb4edb0,{P(&ref)})!=raw))
            std::abort();
        direction=ref;
        if (direction) Write(direction+8,1);
        Call(0xb4ede0,{P(&ref)},{state+0x68});
        if (publish) Call(0xb4ede0,{state+0x68},{state+0x6c});
        Call(0xb4ede0,{state+0x68},{state+0x68});
        Call(publish?0xb4ed80:0xb4edc0,{0,0,0,0,0,P(&ref)});
        if (ref) std::abort();
    }
    void Snapshot() {
        U goal=Call(0xb4e700,{handle});
        Out(Read(goal));Out(Read(goal+4));
        for (U fn:{0xb4e710,0xb4e720,0xb4e730}) {
            U p=0;
            Call(fn,{P(&p),handle});Out(p);
        }
        Out(Call(0xb4e760,{handle})&255);
        Out(Call(0xb4e770,{handle}));Out(Call(0xb4e780,{handle}));Out(bool(Call(0xb4e7a0,{handle})));
        for (U fn=0xb4e7b0;fn<=0xb4e7f0;fn+=16) Out(bool(Read(Call(fn,{handle}))));
        Out(bool(Read(weak[0])));Out(direction && Read(direction));
    }
    void Clear() {
        for (U off:{0x5c,0x60}) {
            U copy=Read(state+off);
            if (!copy) std::abort();
            Write(copy+4,Read(copy+4)+1);
            Call(off==0x5c?0xb51c00:0xb51c20,{0,0,0,0,P(&copy)});
            Out(copy==0);
        }
        Call(0xb4dba0,{P(&manager)});
    }
    void Release() {
        Call(0xb51c50,{0,0,0,0,P(&owner)});
        if (owner) std::abort();
        Out(!Read(weak[0]));Out(!direction || !Read(direction));
        Call(0xb51c80,{0,0,0,0,P(&direction)});
        Out(!direction);
        Call(0xb510e0,{P(weak),0,0,0,0,P(weak+3)});
        Out(Read(Read(refs[0]))==0);
        if (refs[1]-refs[0]!=12 || Read(Read(refs[0])+8)!=2) std::abort();
        if (clearWeak) {
            Call(0xb4f700,{0,0,0,0,P(refs)});
            if (refs[0]!=refs[1]) std::abort();
        }
        Call(0xb4f6c0,{P(refs)});
    }
};
} // namespace navowners
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    navwave::Setup();
    return navowners::Run<navowners::Original>(argc,argv);
}
