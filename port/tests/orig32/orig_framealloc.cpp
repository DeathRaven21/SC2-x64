#include "bvser.h"
#include "vector_length.h"
#include "vector_unwind.h"
#include "../framealloc_fixture.h"

namespace framealloc {
using bvser32::Word;
struct Original {
    static void Back(U offset,U n,U shift,U seed) {
        U cells[64]{},blocks[16]{},queue[8]{},cursor=P(queue),out[2]{};
        for (U i=0;i<16;++i) blocks[i]=P(cells+4*i);
        queue[4]=P(blocks);
        queue[5]=16;
        for (U i=0;i<n+shift;++i) cells[(offset+i)%64]=seed*71+i;
        U p=P(&cursor);
        Check(Call(0x8901f0,{P(out)},{p,offset,p,offset+n,p,offset+n+shift})==P(out));
        Check(out[0]==p);
        Print(out[1]);
        for (U i=0;i<n+shift;++i) Print(cells[(offset+i)%64]);
    }
    static void Storage(U method,U stride,U n) {
        U data[4]{};
        Check(Call(method,{n,0,0,0,n,P(data)})&255);
        Check(data[1]==data[2] && data[3]==data[1]+stride*n);
        Print((data[3]-data[1])/stride);
        if (data[1]) Call(0xbbc8a0,{},{data[1]});
    }
    static void Alloc(U n) {
        Storage(0x8917c0,12,n);
        Storage(0x891a10,4,n);
        Storage(0x891ef0,144,n);
        Storage(0x8925f0,16,n);
        Storage(0x892720,12,n);
        Check(Call(0x891280,{n})==n);
    }
    static void Grow(U insert,U stride,U n) {
        U data[4]{},value[36]{};
        if (stride==144) Check(Call(0x8b7260,{0,0,0,0,P(value)})==P(value));
        for (U i=0;i<n;++i) {
            if (stride==4) Call(insert,{0,P(data)},{data[2],P(value)});
            else Call(insert,{},{P(data),data[2],P(value)});
            Check(data[2]==data[1]+stride*(i+1));
            Print((data[3]-data[1])/stride);
        }
        if (stride==144) {
            Call(0x871d90,{0,0,0,0,P(data)});
            Call(0x756ac0,{P(value)});
        } else if (data[1]) Call(0xbbc8a0,{},{data[1]});
    }
    static void Append(U n) {
        Grow(0x8b92f0,12,n);
        Grow(0x8b9790,4,n);
        Grow(0x8b3500,144,n);
    }
    static void Limits() {
        Check(vector32::Read(0x8917c3)==0xffffffffu/12);
        Check(vector32::Read(0x891a12)==0xffffffffu/4);
        Check(vector32::Read(0x891ef2)==0xffffffffu/144);
        Check(vector32::Read(0x8925f5)==0xffffffffu/16);
        Check(vector32::Read(0x892723)==0xffffffffu/12);
        for (U fn:{0x8916e0u,0x891920u,0x891e00u}) {
            vector32::captured=false;
            HookJump(0xf0dc2a,reinterpret_cast<void*>(fn==0x8916e0 ?
                vector32::CaptureThrow:vector32::CaptureAlignedThrow));
            Call(fn);
            Check(vector32::captured);
        }
    }
};
} // namespace framealloc
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return framealloc::Cases<framealloc::Original>(argc,argv);
}
