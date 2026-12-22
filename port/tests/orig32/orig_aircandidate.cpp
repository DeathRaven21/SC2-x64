#include "vector_length.h"
#include "vector_unwind.h"
#include "../aircandidate_fixture.h"

namespace candidate {
struct Original {
    static U& Word(U p) { return *reinterpret_cast<U*>(p); }
    U v[4]{};
    U entities[13]{};
    explicit Original(U capacity) {
        if (capacity) Check(Call(0x8e9810,{capacity,0,0,0,0,P(v)})&255);
    }
    ~Original() {
        Call(0x8e9690,{P(v)});
        Check(!v[1] && !v[2] && !v[3]);
    }
    U At(U i) const { return v[1]+i*0x68; }
    void Fill(U item,U seed) {
        Check(Call(0x8e9430,{},{item})==item);
        for (U i=0;i<3;++i) {
            Word(item+4*i)=Bits(Value(seed,i));
            U n=Count(seed,i),a=item+0x10+i*16;
            if (!n) continue;
            U p=Call(0xefe00e,{},{4*n});
            Word(a)=p;
            Word(a+4)=Word(a+8)=p+4*n;
            for (U k=0;k<n;++k) Word(p+4*k)=Bits(Value(seed+7*i,k+1));
        }
        U n=Count(seed,3),p=item+0x58;
        if (n>4) {
            Word(p)=p+16;
            p=Call(0xefe00e,{},{4*n});
            Word(item+0x48)=p;Word(item+0x50)=p+4*n;
        }
        Word(item+0x4c)=p+4*n;
        for (U i=0;i<n;++i) Word(p+4*i)=P(&entities[Id(seed,i)]);
    }
    void Insert(U at,U seed,bool alias) {
        U storage[0x68/4]{},copy[0x68/4]{};
        U source=P(storage);
        Fill(source,seed);
        Call(seed&1?0x8ea6b0:0x8eb790,{0,0,0,0,0,source},{P(copy)});
        Call(0x8e9630,{0,0,0,0,source+0x48});
        Check(Word(source+0x48)==source+0x58 && Word(source+0x4c)==source+0x58 &&
              Word(source+0x50)==source+0x68);
        Call(0x8e94a0,{0,0,0,0,0,source});
        U src=alias?v[2]-0x68:P(copy);
        if (At(at)==v[2] && !alias) Call(0x8e96d0,{P(v),src});
        else {
            U out=0;
            Check(Call(0x8e97b0,{0,0,0,0,0,P(v)},{P(&out),At(at),src})==P(&out));
            Check(out==At(at));
        }
        Call(0x8e94a0,{0,0,0,0,0,P(copy)});
    }
    void Report(U n) const {
        Check(v[2]==At(n));
        Show((v[3]-v[1])/0x68);
        for (U i=0;i<n;++i) {
            U p=At(i);
            Check(Word(p+0x40)==p+0x40 && Word(p+0x44)==p+0x40);
            for (U k=0;k<3;++k) {
                Show(Word(p+4*k));
                U start=Word(p+0x10+16*k),end=Word(p+0x14+16*k);
                Show((end-start)/4);
                for (U a=start;a!=end;a+=4) Show(Word(a));
            }
            U begin=Word(p+0x48),end=Word(p+0x4c);
            Show((end-begin)/4);
            for (U a=begin;a!=end;a+=4) Show((Word(a)-P(entities))/4);
        }
    }
    static void Limits() {
        vector32::Cleanup(0x8e9a80,{0x8e9c25,0x8e9d00});
        vector32::Cleanup(0x8ea320,{0x8ea378});
        vector32::Cleanup(0x8ebfd0,{0x8ec027});
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        Call(0x8e9d80);
        Check(vector32::captured);
    }
};
} // namespace candidate
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return candidate::Run<candidate::Original>(argc,argv);
}
