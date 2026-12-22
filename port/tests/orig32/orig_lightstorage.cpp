#include "bvser.h"
#include "vector_length.h"
#include "vector_unwind.h"
#include "../lightstorage_fixture.h"

namespace lightstorage {
using vector32::Read;
struct Original {
    U storage[11]{},tags[160]{};
    const U raw=P(storage),q=raw+0x14,m=raw+0x20;
    Original() { Check(Call(0x9d5370,{},{raw})==raw); }
    U Allocate(U id) {
        U p=P(&tags[id]);
        return Call(0x9d54a0,{0,0,0,0,raw},{P(&p)});
    }
    void Release(U id) { Call(0x9d54d0,{0,id,0,0,raw}); }
    U Index(U node) {
        U p=Read(storage[6]);
        for (U i=0;i<storage[7];++i,p=Read(p)) if (p==node) return i;
        std::abort();
    }
    void Snapshot() {
        U length=(storage[3]-storage[2])/12;
        Show(length); Show((storage[4]-storage[2])/12);
        U nil=storage[9];
        for (U i=0;i<length;++i) {
            U slot=storage[2]+12*i;
            Show(Read(slot+4)); Show(Read(slot+8));
            U pos=0;
            Call(0x9d58a0,{P(&pos),m},{P(&i)});
            Show(i&&pos==nil?(Read(slot)-P(tags))/4:0);
        }
        Show(storage[7]);
        for (U p=Read(storage[6]);p!=storage[6];p=Read(p)) Show(Read(p+8));
        Show(storage[10]);
        U p=Read(nil);
        if (storage[10]) {
            Check(Call(0x9d7950,{Read(nil+4)})==p);
            Check(Call(0x9d7930,{Read(nil+4)})==Read(nil+8));
        }
        for (U i=0;i<storage[10];++i) {
            Check(p!=nil && Read(Read(p+16)+8)==Read(p+12));
            Show(Read(p+12));
            Call(0x9d7cb0,{0,0,P(&p)});
        }
        Check(p==nil);
        for (U i=0;i<storage[10];++i) {
            Call(0x9d7c50,{0,0,P(&p)});
            Show(Read(p+12));
        }
    }
    void Containers(U trial) {
        U head=storage[6],nil=storage[9];
        for (U i=0;i<18;++i) {
            U id=201+(trial+13*i)%11,where=i&1?head:Read(head);
            Call(0x9d6850,{0,P(&id)},{q,where});
            U item[]={id,Read(where+4)},it=0;
            Call(0x9d6970,{m,0,0,0,P(&it)},{Read(nil),P(item)});
            Show(Read(it+12));
            Show(Index(Read(it+16)));
        }
        U it=Read(nil);
        Call(0x9d7cb0,{0,0,P(&it)});
        Call(0x9d6d50,{0,0,0,0,m,P(&it)},{it,Read(nil+8)});
        Show(Read(it+12)); Show(storage[10]);
        Call(0x9d74b0,{0,0,0,0,q,P(&it)},{Read(Read(head))});
        Show(Read(it+8)); Show(storage[7]);
        U copy=0;
        Call(0x9d6800,{P(&copy)},{it});
        Call(0x9d5e40,{0,P(&copy)},{0});
        Check(copy==it);
        U v[4]{};
        for (U i=0;i<21;++i) {
            U at=(trial+i*7)%(i+1),out=0;
            U item[]={P(tags+i),i,i*43};
            Call(0x9d6080,{0,0,0,0,0,P(v)},{P(&out),v[1]+12*at,i&&i%3==0?v[1]+12*(i/2):P(item)});
            Show((out-v[1])/12); Show((v[3]-v[1])/12);
        }
        for (U p=v[1];p!=v[2];p+=12) {
            Show((Read(p)-P(tags))/4); Show(Read(p+4)); Show(Read(p+8));
        }
        Call(0x9d59c0,{0,0,0,0,P(v)});
        Check(!v[1] && !v[2] && !v[3]);
    }
    void Finish(U trial) {
        // The empty-slot constructor initializes links. Its payload is
        // undefined until the enclosing allocation writes the pointer.
        U old=storage[3]-storage[2];
        Call(0x9d5930,{raw});
        Check(storage[3]-storage[2]==old+12 && !Read(storage[3]-4) && !Read(storage[3]-8));
        if (trial&1) Call(0x9d5410,{},{raw});
        else {
            Call(0x9d57b0,{m});
            Call(0x9d5810,{q});
            Call(0x9d59c0,{0,0,0,0,raw+4});
        }
        Check(!storage[2] && !storage[6] && !storage[9]);
    }
    static void Limits() {
        vector32::Cleanup(0x9d6fb0,{0x9d7137,0x9d7143});
        Check(Read(0x9d773b)==0x1ffffffe);
        Check(!std::strcmp(reinterpret_cast<const char*>(Read(0x9d774d)),"map/set<T> too long"));
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
        Call(0x9d7240);
        Check(vector32::captured);
        U list[]={0,0,0x3fffffff};
        vector32::captured=false;
        vector32::expectedMessage="list<T> too long";
        Call(0x9d7530,{0,P(list)});
        Check(vector32::captured);
    }
};
} // namespace lightstorage

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return lightstorage::Cases<lightstorage::Original>(argc,argv);
}