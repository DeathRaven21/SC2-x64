#include "bvser.h"
#include "vector_unwind.h"
#include "../lightfxsteps_fixture.h"

namespace lightfxsteps {
using bvser32::Word;
struct Original {
    U v[4]{0,1,2,3};
    Original() { Call(0xc98480,{P(v)});Check(!v[1] && !v[2] && !v[3]); }
    ~Original() {
        Call(0xc98490,{0,0,0,0,P(v)});
        Check(!v[1] && !v[2] && !v[3]);
    }
    U First() const {
        U first=0;
        Call(0xc987b0,{P(&first),P(v)});
        Check(first==v[1]);
        return first;
    }
    U Size() const {
        U last=0;
        Call(0xc98660,{P(&last),P(v)});
        Check(last==v[2]);
        U n=Call(0xc985b0,{0,P(v)});
        Check(n==Call(0xc98b10,{P(v+2),P(v+1)}));
        return n;
    }
    U Capacity() const { return Call(0xc98640,{P(v)}); }
    Step At(U j) const {
        U p=Call(0xc985c0,{P(v),0,j});
        Check(p==First()+8*j);
        Step step;
        std::memcpy(&step,reinterpret_cast<void*>(p),8);
        return step;
    }
    void Append(Step item) { Call(0xc985d0,{0,P(&item),0,0,0,P(v)}); }
    void Insert(U j,Step item) {
        U out=0;
        Call(0xc98670,{0,0,0,0,0,P(v)},{P(&out),v[1]+j*8,P(&item)});
        Check(out==v[1]+8*j);
    }
    void Clear() { Call(0xc986b0,{0,0,0,0,P(v)}); }
    void Erase(U a,U b) {
        U out=0;
        Call(0xc987d0,{P(&out),0,0,0,0,P(v)},{v[1]+a*8,v[1]+b*8});
        Check(out==v[1]+8*a);
    }
    void Assign(const Original& source) {
        Check(Call(0xc984c0,{P(v)},{P(source.v)})==P(v));
    }
};

// The step vector uses untyped catch-all handlers. The insert paths
// share the rethrow, with the reallocating path first releasing its block.
static void Handlers(U operation,std::initializer_list<U> handlers) {
    using vector32::Read;
    U info=Read(Read(operation+6)+1);
    Check(Read(info)==0x19930522 && Read(info+12)==handlers.size());
    U block=Read(info+16);
    for (U pc:handlers) {
        U entry=Read(block+16);
        Check(Read(block+12)==1 && !Read(entry) && !Read(entry+4) && !Read(entry+8) &&
              Read(entry+12)==pc);
        if (pc==0xc98937) {
            Check(pc+9+Read(pc+5)==0xbbc8a0);
            pc+=12;
        }
        Check(pc+9+Read(pc+5)==0xf0dc2a);
        block+=20;
    }
}
static void Helpers() {
    using vector32::Read;
    Handlers(0xc98810,{0xc98937,0xc98943});
    Handlers(0xc98d70,{0xc98dd6});
    Handlers(0xc98ea0,{0xc98f08});
    Check(Call(0xc987c0)==0x1fffffffu && Call(0xc98b30)==0x1fffffffu);
    Check(!std::strcmp(reinterpret_cast<const char*>(Read(0xc98a31)),"vector<T> too long"));
    U types=Read(Read(0xc98a6a)+12),type=Read(Read(types+4)+4);
    Check(!std::strcmp(reinterpret_cast<const char*>(type+8),".?AVlength_error@std@@"));
    Check(0xc98a78+Read(0xc98a74)==0xf0dc2a);
    Step a=Value(1234),b=Value(5678),items[6]{};
    U start=P(items),stop=start+sizeof(items);
    Check(Call(0xc98750,{0,0,P(&a),0,6,start})==stop);
    Check(Call(0xc98c50,{0,P(&b),stop},{start+16})==stop);
    Check(Call(0xc98c80,{0,start+32,start},{stop})==start+16);
    for (U i=0;i<6;++i) Check(items[i].color==(i<4?a:b).color);
}
} // namespace lightfxsteps

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    lightfxsteps::Helpers();
    return lightfxsteps::Run<lightfxsteps::Original>(argc,argv);
}
