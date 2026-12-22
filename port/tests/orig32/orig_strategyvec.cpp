#include "vector_length.h"
#include "vector_unwind.h"
#include "../strategyvec_fixture.h"

namespace strategyvec {
static U points[7]{};
template<Kind kind> struct Original {
    static constexpr U width=kind==Defense ? 4:kind==Intel ? 28:24;
    U v[4]{};
    U Size() const { return (v[2]-v[1])/width; }
    U At(U i) const { return v[1]+i*width; }
    Original(U n,U seed) {
        Resize(n);
        for (U i=0;i<n;++i) {
            U s=seed+3*i;
            auto* item=reinterpret_cast<U*>(At(i));
            if constexpr (kind==Defense) *item=s%8 ? P(points+s%8-1):0;
            else if constexpr (kind==Intel) {
                for (U j=1;j<4;++j) item[j]=Value(s,j);
                for (U j=4;j<7;++j) item[j]=Float(s,j);
            } else for (U j=0;j<6;++j) item[j]=Float(s,j);
        }
    }
    Original(const Original& src) {
        Check(Call(kind==Defense?0x96d370:kind==Intel?0x96d520:0x96d770,{},{P(v),P(src.v)})==P(v));
    }
    void Reserve(U n) { Call(kind==Defense?0x96a030:kind==Intel?0x96a5d0:0x96ab00,{0,P(v)},{n}); }
    void Assign(const Original& src) {
        if constexpr (kind==Target) Check(Call(0x968150,{P(v)},{P(src.v)})==P(v));
        else Check(Call(kind==Defense?0x96d430:0x96d600,{},{P(v),P(src.v)})==P(v));
    }
    void Insert(U at,U count,U from) {
        if constexpr (kind==Defense) Call(0x96a1b0,{count},{P(v),At(at),At(from)});
        else Call(kind==Intel?0x96a780:0x96aca0,{0,count},{P(v),At(at),At(from)});
    }
    void Append(U from) {
        if constexpr (kind==Defense) Call(0x967e60,{0,0,P(v),0,0,At(from)});
        else Call(kind==Intel?0x968070:0x968310,{P(v)},{At(from)});
    }
    void Resize(U n) {
        // New fields in the original can contain stack data. Fill every
        // field or shrink back to the old size before tracing.
        Call(kind==Defense?0x968640:kind==Intel?0x9688d0:0x968d90,{},{P(v),n});
        Check(Size()==n);
    }
    void Trace() const {
        Show(Size());Show((v[3]-v[1])/width);
        for (U i=0;i<Size();++i) {
            auto* item=reinterpret_cast<const U*>(At(i));
            if constexpr (kind==Defense) Show(*item ? (*item-P(points))/4+1:0);
            else if constexpr (kind==Intel) {
                Check(item[0]==0x138c100);
                sticmd::Raw(item+1,24);
            } else sticmd::Raw(item,24);
        }
    }
    ~Original() {
        U release=kind==Defense?0x967df0:kind==Intel?0x967ff0:0x968120;
        U tidy=kind==Defense?0x969190:kind==Intel?0x9693b0:0x969580;
        Call(Size()%2?release:tidy,{0,0,0,0,P(v)});
        Check(!v[1] && !v[2] && !v[3]);
    }
    static void Limits() {
        if constexpr (kind==Defense) {
            vector32::Cleanup(0x96d370,{0x96d419});
            vector32::Cleanup(0x96a030,{0x96a0fb});
        } else if constexpr (kind==Intel) {
            vector32::Cleanup(0x96d520,{0x96d5e3});
            vector32::Cleanup(0x96a5d0,{0x96a6cc});
            vector32::Cleanup(0x96a780,{0x96a938,0x96a944});
        } else {
            vector32::Cleanup(0x96d770,{0x96d805});
            vector32::Cleanup(0x96ab00,{0x96abec});
            vector32::Cleanup(0x96aca0,{0x96ae44,0x96ae50});
        }
        constexpr U limit=0xffffffffu/width;
        Check(Call(kind==Defense?0x96a180:kind==Intel?0x96a750:0x96ac80)==limit);
        U data[4]{};
        vector32::captured=false;
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
        // Each storage initializer tail-calls its length error handler.
        Call(kind==Defense?0x969150:kind==Intel?0x969370:0x969520,{0,0,0,0,limit+1,P(data)});
        Check(vector32::captured && !data[1] && !data[2] && !data[3]);
    }
};
} // namespace strategyvec
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    // This compiler helper returns the top byte of ECX in AL.
    strategyvec::Check((Call(0x96e910,{0,0x41a27903})&255)==0x41);
    return strategyvec::Cases<strategyvec::Original>(argc,argv);
}
