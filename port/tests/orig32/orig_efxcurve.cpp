#include "calendar.h"
#include "bvser.h"
#include "../efxcurve_fixture.h"

namespace efxcurve {
using U=uint32_t;
struct Curve {
    Point lo,hi;
    Key *start,*end,*capacity,*original;
    Key storage;
    U padding;
};
static_assert(sizeof(Curve)==0x30);
static unsigned clockTicks;
static unsigned __stdcall Millis() { return clockTicks; }
void Seed(int64_t sec,unsigned ms) {
    calendar32::fileTime=116444736000000000ULL+uint64_t(sec)*10000000;
    clockTicks=ms;
    Call(0x1063100);
}
int Cursor() { return int(bvser32::Word(0x18cc688)); }
Curve* Start() {
    auto* p=new Curve{};
    Call(0x1068d70);
    Call(0x73f520,{0,P(p)});
    return p;
}
void Finish(Curve* p) {
    Call(0x73f540,{0,P(p)});
    Call(0x1098fc0);
    delete p;
}
void Assign(Curve* p,float range,const std::vector<Key>& keys) {
    struct Input { U table; Key value; };
    std::vector<Input> source;
    for (auto& k:keys) source.push_back({0x1352668,k});
    U values[]{0x135114c,floats::Bits(range),0,P(source.data()),P(source.data()+source.size()),P(source.data()+source.size())};
    Call(0x567d90,{},{P(p),P(values)});
}
void Add(Curve* p,Key key) {
    if (key.x==100) { // largest key of the batch, exercises the push_back specialization
        Call(0x568540,{P(&p->start),0,P(&key)});
        Call(0x567a20,{P(p)});
    } else Call(0x567c90,{0,0,0,0,P(&key),P(p)});
}
void Replace(Curve* p,unsigned i,Key key) {
    Key* at=p->start+i;
    Call(0x567b90,{P(p),P(&key)},{P(&at)});
}
void Erase(Curve* p,unsigned i) {
    Key* at=p->start+i;
    Call(0x567c30,{P(&at),0,0,0,P(p)});
}
void Scale(Curve* p,float lo,float hi) { Call(0x567ab0,{P(p)},{floats::Bits(lo),floats::Bits(hi)}); }
double Eval(Curve* p,float x) { return CallF(0x567870,{0,0,0,0,0,P(p),floats::Bits(x)}); }
void Check(Curve* p,Point q) {
    U nearest=Call(0x567ce0,{P(&q),P(p)});
    std::printf("%u %u %u %d ",unsigned(p->end-p->start),unsigned(p->capacity-p->start),
                unsigned((nearest-P(p->start))/sizeof(Key)),int(Call(0x567820,{0,0,0,0,P(p)})&255));
    Point range{};
    Call(0x567a00,{P(&range),P(p)});
    floats::Print(range);
    floats::Print(p->lo);
    floats::Print(p->hi);
    floats::Print(CallSSE(0x567a70,{0,P(p)}));
    for (auto v=p->start;v!=p->end;++v) floats::Print(*v);
}
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    calendar32::Prepare();
    bvser32::Redirect();
    SetImport(0x10c55a8,reinterpret_cast<void*>(efxcurve::Millis));
    return efxcurve::Run(argc,argv);
}
