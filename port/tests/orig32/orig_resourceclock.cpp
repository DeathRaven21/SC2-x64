#include "calendar.h"
#include <cstdio>
#include <cstdlib>

using T=int64_t;
using U=uint32_t;
struct Clock { T seconds; int nanos; int pad=0; };
static void Print(T t) { std::printf("%llx ",static_cast<unsigned long long>(t)); }
static T Add(T a,T b) {
    T result{},other{};
    Call(0x4dcc20,{0,0,0,0,P(&result)},{P(&a),P(&b)});
    Call(0x4dcda0,{P(&a),0,0,0,0,P(&other)},{U(b),U(b>>32)});
    if (result!=other) std::abort();
    return result;
}
static T Epoch() {
    T t{};
    Call(0x4dcec0,{0,0,0,0,P(&t)});
    return t;
}
static T Midnight(U day) {
    T t{};
    Call(0x4dcbc0,{0,0,0,0,P(&t)},{day});
    return t;
}
static T Duration(int s,T d) {
    T a{},b{};
    Call(0x4dce80,{U(s),0,0,0,P(&a)});
    Call(0x4dc9c0,{0,0,0,0,P(&b)},{U(d),U(d>>32)});
    return Add(a,b);
}
static T Whole(T t) { return T(Call64(0x4dcf50,{P(&t)})); }
static T Part(T t) { return T(Call64(0x4dcf70,{0,P(&t)})); }
static T To(T s,int ns) {
    T out{};
    Clock clock{s,ns};
    Call(0x4dca10,{},{P(&clock),P(&out)});
    return out;
}
static Clock From(T t) {
    Clock clock{};
    Call(0x4dcf90,{0,0,0,0,0,P(&clock)},{P(&t)});
    return clock;
}
static Clock Current(uint64_t ft) {
    calendar32::fileTime=ft;
    Clock clock{};
    if (Call(0x4dcff0,{0,0,0,0,P(&clock)})!=1) std::abort();
    return clock;
}
#include "../resourceclock_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    calendar32::Prepare();
    return Run(argc>1 ? std::atoi(argv[1]) : 2048);
}
