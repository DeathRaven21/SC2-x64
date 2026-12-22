#include "navigation_agent.h"
#include "path_obstacles.h"
#include "vector_length.h"
#include "../navidle_fixture.h"

namespace navidle {
using namespace nav32;
struct Original {
    U waves[types]{},data[4]{},v=P(data);
    explicit Original(U capacity) {
        for (U i=0;i<types;++i) waves[i]=i+1;
        Call(0xb4f9f0,{v});
        if (capacity) Check(Call(0xb515d0,{0,0,0,0,capacity,v})&255);
    }
    ~Original() {
        Call(0xb4fa00,{0,0,0,0,v});
        Check(!data[1] && !data[2] && !data[3]);
    }
    void Add(U at,U token,bool append) {
        U wave=token?P(waves+token-1):0,out=0;
        if (append && data[1]+4*at==data[2]) Call(0xb4fa80,{P(&wave),0,0,0,v});
        else {
            Call(0xb51540,{0,0,0,0,0,v},{P(&out),data[1]+4*at,P(&wave)});
            Check(out==data[1]+4*at);
        }
    }
    void Erase(U first,U last) {
        U out=0;
        Call(0xb51580,{},{v,P(&out),data[1]+4*first,data[1]+4*last});
        Check(out==data[1]+4*first);
    }
    void Pop() { Call(0xb4fac0,{v}); }
    void Clear() { Call(0xb4fae0,{},{v}); }
    void Dump() const {
        U a=0,b=0;
        Call(0xb4fa30,{P(&a),v});Call(0xb4fa40,{P(&b),v});
        Out(Call(0xb4fa50,{0,v}));Out((data[3]-a)/4);Out(Call(0xb4fa60,{0,v})&255);
        if (a!=b) Check(Call(0xb4fa70,{v})==b-4);
        for (;a!=b;a+=4) Out(Read(a)?Read(Read(a)):0);
    }
    static void Limits() {
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
        Call(0xb527f0);
        Check(vector32::captured);
    }
};
} // namespace navidle
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    nav32::Redirect();pathstamp32::Prepare();
    return navidle::Cases<navidle::Original>(argc,argv);
}
