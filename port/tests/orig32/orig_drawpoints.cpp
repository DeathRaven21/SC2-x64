#include "orig32.h"
#include "../drawpoints_fixture.h"

namespace drawpoints {
struct Original {
    struct Point { float x,y; };
    Point *start,*end,*cap,*storage;
    Point data[4]{};
    Original() {
        Call(0x9ad060,{P(this)});
        Check(start==data && end==data && storage==data && cap==data+4);
        Call(0x9ad1f0,{P(this),P(data)},{4});
    }
    ~Original() { Reset(0); }
    U Size() { return Call(0x9ad240,{0,P(this)}); }
    Point& At(U index) { return *reinterpret_cast<Point*>(Call(0x9ad0e0,{P(this),0,index})); }
    void Append(const Point& p) { Call(0x9ad0b0,{P(&p),0,P(this)}); }
    void Insert(U pos,const Point* first,const Point* last) {
        Call(0x9ad120,{P(first)},{P(this),P(start+pos),P(last)});
    }
    void Reset(U index) {
        const U reset[3]{0x9ad080,0x9ad210,0x9ad260};
        Call(reset[index],{0,0,0,0,P(this)});
        Check(start==data && end==data && storage==data && cap==data+4);
    }
    void Trace() {
        std::printf(" %u/%u/%d ",Size(),Call(0x9ad250,{0,P(this)}),start==storage);
        for (auto* p=start;p!=end;++p) Print(*p);
    }
    void Backward(Point* p,U n) { Check(Call(0x9ad5d0,{P(p+n+2),P(p+n)},{P(p)})==P(p+2)); }
};
} // namespace drawpoints
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return drawpoints::Cases<drawpoints::Original>(argc,argv);
}
