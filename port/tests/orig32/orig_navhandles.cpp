#include "bvser.h"
#include "vector_length.h"
#include "vector_unwind.h"
#include "../lightstorage_fixture.h"

namespace lightstorage {
using vector32::Read;
struct Original {
    U storage[11]{},tags[160]{};
    const U raw=P(storage),q=raw+0x14,m=raw+0x20;
    // Shared slot constructor and destructors for three-word records.
    Original() { Check(Call(0x9d5370,{},{raw})==raw); }
    U Allocate(U id) {
        U p=P(&tags[id]);
        return Call(0xb59630,{0,0,0,0,raw},{P(&p)});
    }
    void Release(U id) { Call(0xb59660,{0,id,0,0,raw}); }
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
        U v[4]{};
        for (U i=0;i<21;++i) {
            U at=trial%3?(trial+i*7)%(i+1):i,out=0;
            U item[]={P(tags+i),i,i*43};
            Call(0xb59940,{0,0,0,0,0,P(v)},{P(&out),v[1]+12*at,i&&i%3==0?v[1]+12*(i/2):P(item)});
            Show((out-v[1])/12); Show((v[3]-v[1])/12);
        }
        for (U p=v[1];p!=v[2];p+=12) {
            Show((Read(p)-P(tags))/4); Show(Read(p+4)); Show(Read(p+8));
        }
        Call(0x9d59c0,{0,0,0,0,P(v)});
        Check(!v[1] && !v[2] && !v[3]);
    }
    void Finish(U) { Call(0x9d5410,{},{raw}); }
    static void Limits() {
        vector32::Cleanup(0xb59a20,{0xb59ba7,0xb59bb3});
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        Call(0xb59d30);
        Check(vector32::captured);
    }
};
} // namespace lightstorage
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return lightstorage::Cases<lightstorage::Original>(argc,argv);
}
