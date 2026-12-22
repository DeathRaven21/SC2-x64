#include "vector_length.h"
#include "vector_unwind.h"
#include "../shadowhull_fixture.h"

namespace hulltest {
struct Original {
    U words[4]{};
    Original() { Check(Call(0xa0f460,{0,0,0,0,P(words)})==P(words)); }
    ~Original() { Call(0xa0f480,{0,0,0,0,P(words)});Check(!words[1] && !words[2] && !words[3]); }
    U Size() const { return Call(0xa0fd40,{P(words)}); }
    U Capacity() const { return (words[3]-words[1])/20; }
    U At(U i) const { return Call(0xa0f4f0,{i,P(words)}); }
    bool Default(U i) const { return (*reinterpret_cast<U*>(At(i)+12)&255)==1; }
    void Set(U i,const Record& r) {
        Call(0xa0a570,{At(i),P(&r)});
    }
    Record Get(U i) const {
        Record r{};
        std::memcpy(&r,reinterpret_cast<void*>(At(i)),20);
        r.removed&=255;
        return r;
    }
    void Resize(U count,Record r) {
        Call(0xa0f8a0,{0,count,0,0,P(words)},
             {floats::Bits(r.x),floats::Bits(r.y),r.index,r.removed,r.source});
    }
    void Insert(U pos,U n,U alias) { Call(0xa0fdb0,{0,n},{P(words),At(pos),At(alias)}); }
    void Erase(U first,U last) {
        U out=0;
        Call(0xa0fd70,{0,0,0,0,P(&out)},{P(words),At(first),At(last)});
        Check(out==At(first));
    }
    void HeapAndPop() {
        Call(0xa11530,{},{words[1],words[2],0});
        Call(0xa11cd0,{},{words[1],words[2],0});
    }
    void Sort(U budget) {
        U start=0,end=0;
        Call(0xa0f4b0,{P(&start),P(words)});
        Call(0xa0f4c0,{P(&end),P(words)});
        Check(start==words[1] && end==words[2]);
        Call(0xa109a0,{},{start,end,budget,0});
    }
    static void Limits() {
        U marker[5]{};
        Call(0xa09f10,{P(marker)});
        Check(marker[3]==1);
        Check(Call(0xa0fd60)==0x0ccccccc);
        U buffer[4]{};
        Call(0xa0f450,{P(buffer)});
        Check((Call(0xa0f8f0,{0,0,0,0,12,P(buffer)})&255)==1);
        Check(buffer[2]==buffer[1] && buffer[3]==buffer[1]+12*20);
        Call(0xa0f4d0,{0,5,0,0,P(buffer)});
        Check(buffer[2]==buffer[1]+5*20);
        Call(0xa0f940,{0,0,0,0,P(buffer)});
        Check(!buffer[1] && !buffer[2] && !buffer[3]);
        vector32::Cleanup(0xa0f810,{0xa0f88b});
        vector32::Cleanup(0xa0fdb0,{0xa0ff48,0xa0ff54});
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        Call(0xa10080);
        Check(vector32::captured);
    }
};
} // namespace hulltest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return hulltest::Run<hulltest::Original>(argc,argv);
}
