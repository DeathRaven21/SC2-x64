#include "vector_length.h"
#include "vector_unwind.h"
#include "../gridvector_fixture.h"

namespace gridvector {
using vector32::Read;
struct Original {
    U storage[0x64/4]{};
    U* const v=storage+0x54/4;
    U Size() const { return (v[2]-v[1])/36; }
    U At(U i) const { return v[1]+36*i; }
    Original(U n,U seed) {
        Reserve(n);
        for (U i=0;i<n;++i) {
            auto* grid=reinterpret_cast<U*>(At(i));
            U s=seed+i,count=s%6;
            Point(grid,s,0);
            grid[3]=0;
            grid[4]=Call(0xefe00e,{},{12*(count+2)});
            grid[5]=grid[4]+12*count;
            grid[6]=grid[5]+24;
            for (U j=0;j<count;++j) Point(reinterpret_cast<void*>(grid[4]+j*12),s,j+1);
            grid[7]=s;grid[8]=0u-s;
        }
        v[2]=At(n);
    }
    Original(const Original& other) {
        Check(Call(0x944c10,{},{P(v),P(other.v)})==P(v));
    }
    void Assign(const Original& other) {
        Check(Call(0x944cc0,{P(v)},{P(other.v)})==P(v));
    }
    void Reserve(U n) { Call(0x941cb0,{0,P(v)},{n}); }
    void Insert(U at,U count,U src) {
        if (count==1) {
            U next=0;
            Check(Call(0x9408f0,{0,0,0,0,0,P(v)},{P(&next),At(at),At(src)})==P(&next));
            Check(next==At(at));
        } else Call(0x941eb0,{},{P(v),At(at),count,At(src)});
    }
    void Erase(U first,U last) {
        U next=0;
        Check(Call(0x943080,{0,0,0,0,0,P(v)},{P(&next),At(first),At(last)})==P(&next));
        Check(next==At(first));
    }
    void Clear() { Call(0x945230,{P(v)}); }
    static void Points(const U* items) {
        Show((items[2]-items[1])/12);Show((items[3]-items[1])/12);
        for (U p=items[1];p!=items[2];p+=12) sticmd::Raw(reinterpret_cast<void*>(p),12);
    }
    void Query(U index) {
        U copies[3][9]{};
        for (auto& copy:copies) {
            Check(Call(0x942f80,{0,0,0,0,P(copy),At(index)})==P(copy));
            Check(!copy[4] || copy[4]!=Read(At(index)+16));
        }
        Call(0x946270,{0,0,0,0,P(copies)});
        Call(0x941e90,{0,P(copies+3)},{P(copies+1)});
        for (auto& copy:copies) Check(!copy[4] && !copy[5] && !copy[6]);
        U query[4]{},out[4]{};
        Check(Call(0x857c90,{P(query)},{At(index)+12})==P(query));
        Check(Call(0x857c90,{P(query)},{P(query)})==P(query));
        Points(query);
        Check(Call(0x93ec30,{P(out),0,0,0,P(storage)},{index})&255);
        Points(out);
        Check(!(Call(0x93ec30,{P(out),0,0,0,P(storage)},{10})&255));
        Points(out);
        for (auto p:{P(query),P(out)}) Call(0x713cf0,{0,0,0,0,p});
    }
    void Trace() const {
        Show(Size());Show((v[3]-v[1])/36);
        for (U p=v[1];p!=v[2];p+=36) {
            sticmd::Raw(reinterpret_cast<const void*>(p),12);
            Points(reinterpret_cast<const U*>(p+12));
            Show(Read(p+28));Show(Read(p+32));
        }
    }
    ~Original() {
        Call(Size()?0x93f810:0x9409b0,{0,0,0,0,P(v)});
        Check(!v[1] && !v[2] && !v[3]);
    }
    static void Limits() {
        vector32::Cleanup(0x941cb0,{0x941dad});
        vector32::Cleanup(0x941eb0,{0x94206c,0x94213f});
        vector32::Cleanup(0x944c10,{0x944ca6});
        vector32::Cleanup(0x945ac0,{0x945b05});
        vector32::Cleanup(0x946fe0,{0x94702c});
        vector32::Cleanup(0x947060,{0x9470a7});
        vector32::Cleanup(0x9474f0,{0x94753c});
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
        Call(0x9421d0);
        Check(vector32::captured);
    }
};
} // namespace gridvector

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return gridvector::Cases<gridvector::Original>(argc,argv);
}
