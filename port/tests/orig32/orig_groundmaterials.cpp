#include "bvser.h"
#include "vector_length.h"
#include "vector_unwind.h"
#include "../groundmaterials_fixture.h"

namespace groundmesh {
using vector32::Read;
struct Original : Trace {
    U tags[33]{},control[3]{0,1,1},nil;
    Original() {
        if (trial%3==0) Call(0x1088420);
        if (trial%3==1) Check(Call(0x9cf0d0)==0x18ed3fc);
        if (trial%3==2) Call(0x9d27c0);
        nil=Read(0x18ed400);
        Check(nil && Read(nil)==nil && Read(nil+4)==nil && Read(nil+8)==nil && !Size());
    }
    U Size() const { return Read(0x18ed404); }
    void Compare(Key a,Key b) {
        U copy[2]{};
        Call(0x9d3320,{P(copy),P(&a.diffuse)});
        Show(Call(0x9d3240,{0,0,P(&b.diffuse),0,P(copy)}));
    }
    void Values(U v) {
        U first=Read(v+4),last=Read(v+8);
        Show((last-first)/4);
        Show((Read(v+12)-first)/4);
        for (U p=first;p!=last;p+=4) Show(Read(p)?(Read(p)-P(tags))/4:0);
    }
    void Add(Key key,U serial) {
        U m[16]{},pair[19]{};
        Check(Call(0x9cfc60,{},{P(m)})==P(m));
        for (U i=0;i<4;++i) {
            m[2*i+1]=P(control);
            ++control[1];
        }
        m[8]=serial;
        m[9]=serial*47;
        m[15]=(serial&1)+((serial&2)<<7);
        U* v=m+11;
        for (U i=0;i<10;++i) {
            U j=(serial+7*i)%33,ptr=j?P(tags+j):0;
            Call(0x9d2460,{P(&ptr)},{P(v),v[1]+4*((serial+i)%(i+1))});
        }
        Call(0x9d2460,{v[1]},{P(v),v[2]});
        Call(0x9d2460,{v[1]+32},{P(v),v[1]+12});
        Values(P(v));
        U copy[4]{};
        Check(Call(0x9d14b0,{},{P(copy),P(v)})==P(copy));
        Values(P(copy));
        Call(0x9d1d40,{0,0,0,0,P(copy)});
        Check(!copy[1] && !copy[2] && !copy[3]);
        // Pass the four shared handles and pointer list by value. The
        // original constructor consumes that argument before returning.
        Check(Call(0x9d3260,{},{P(pair),key.order,key.diffuse,key.normal,
            m[0],m[1],m[2],m[3],m[4],m[5],m[6],m[7],m[8],m[9],m[10],m[11],m[12],m[13],m[14],m[15]})==P(pair));
        U result[2]{};
        Check(Call(0x9d1730,{0,0,0,0,P(pair)},{P(result)})==P(result));
        Show(result[1]&255);
        Show(Read(result[0]+0x38));
        Show(control[1]);
        Call(serial&1?0x9cfef0:0x9cff00,{P(pair)});
    }
    void Lookup(Key key) {
        U it=Call(0x9d27f0,{},{P(&key)});
        Show(it==nil?~0u:Read(it+0x38));
        Check(Call(0x9d1870,{0,0,0,0,P(&key)},{P(&it)})==P(&it));
        Show(it==nil?~0u:Read(it+0x38));
    }
    U At(U i) const {
        U p=Read(nil);
        while (i--) Call(0x9d2a00,{0,0,P(&p)});
        return p;
    }
    void Erase(U from,U to) {
        U p=0;
        Check(Call(0x9d2710,{0,0,0,0,P(&p)},{At(from),At(to)})==P(&p));
        Show(p==nil?~0u:Read(p+0x38));
    }
    void Snapshot() {
        Show(Size());
        Show(control[1]);
        U p=Read(nil);
        for (U i=0;i<Size();++i) {
            Check(p!=nil);
            ShowKey({Read(p+12),Read(p+16),Read(p+20)});
            Show(Read(p+0x38));Show(Read(p+0x3c));
            Show(Read(p+0x54)&255);Show((Read(p+0x54)>>8)&255);
            Values(p+0x44);
            Call(0x9d2a00,{0,0,P(&p)});
        }
        Check(p==nil);
        for (U i=0;i<Size();++i) {
            Call(0x9d30d0,{0,0,P(&p)});
            Show(Read(p+0x38));
        }
        Check(p==Read(nil));
    }
    void Finish() {
        // Only the map owns these borrowed pointer arrays. No synthetic
        // entry is a terrain item, so release them before pass teardown.
        if (trial&1) Call(0x9cf110);
        else {
            Call(0x9d1830);
            Call(0x10ba780);
        }
        Check(!Read(0x18ed400) && !Size() && control[1]==1);
    }
    static void Limits() {
        vector32::Cleanup(0x9d14b0,{0x9d1559});
        vector32::Cleanup(0x9d28e0,{0x9d296e});
        Check(Call(0x9d30a0)==0x35e50d7 && Read(0x9d1ece)==0x35e50d6);
        Check(!std::strcmp(reinterpret_cast<const char*>(Read(0x9d1ee3)),"map/set<T> too long"));
        U p=Call(0x9d30b0);
        Check(p!=0);
        Call(0xbbc8a0,{},{p});
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        Call(0x9d2620);
        Check(vector32::captured);
    }
};
} // namespace groundmesh
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return groundmesh::Cases<groundmesh::Original>(argc,argv);
}
