#include "frustum.h"
#include "vector_length.h"
#include "vector_unwind.h"
#include "../shadowplanes_fixture.h"

namespace volumes {
struct Original {
    U planes[4]{},objects[5]{};
    explicit Original(U reserve) {
        Call(0xa0f500,{P(planes)});
        if (reserve) Check(Call(0xa0fa20,{reserve,0,0,0,0,P(planes)})&255);
        Call(0xa0f610,{P(objects)});
    }
    ~Original() {
        Reset();
        Call(0xa0f510,{0,0,0,0,P(planes)});
        Check(!planes[1] && !planes[2] && !planes[3]);
    }
    U Capacity() const { return Call(0xa0f9b0,{P(planes)}); }
    void Add(U i,const gpg::Plane& plane,bool push,bool alias) {
        U input=alias ? planes[2]-16 : P(&plane);
        if (push) Call(0xa0f560,{0,0,input,0,0,P(planes)});
        else {
            U at=0,out=0;
            Call(0xa10470,{P(&at),i},{P(planes+1)});
            Call(0xa0f9e0,{0,0,input,0,0,P(planes)},{P(&out),at});
            Check(out==planes[1]+16*i);
        }
    }
    void DumpVolume() {
        U first=0,last=0;
        Call(0xa0f540,{P(&first),P(planes)});
        Call(0xa0f9d0,{P(&last),P(planes)});
        U n=Call(0xa0f550,{0,P(planes)});
        Check(n==Call(0xa10490,{P(&last),P(&first)}));
        planes32::Frustum volume;
        Check(Call(0xa11e30,{0,n},{P(&volume),first})==P(&volume));
        Volume(volume);
    }
    void Range(U i,const U* a,const U* b) {
        Call(0xa0fb40,{P(objects)},{objects[0]+4*i,P(a),P(b)});
    }
    void Reserve(U size) { Call(0xa0f680,{size,0,P(objects)}); }
    void Append(U value) { Call(0xa0f6a0,{P(objects),0,P(&value)}); }
    void Dump() const {
        Print(Call(0xa0f660,{P(objects)})&255);
        Print(Call(0xa0f670,{0,P(objects)}));
        Print(Call(0xa0fb30,{0,P(objects)}));
        for (U p=objects[0];p<objects[1];p+=4) Print(vector32::Read(p));
    }
    void Reset() { Call(0xa0f630,{0,0,0,0,P(objects)}); }
    static void Limits() {
        U plane=Call(0xa10450,{0,16});
        Check(plane!=0);
        Call(0xa10440,{plane});
        U reserved[4]{};
        Check(Call(0xa0fa20,{6,0,0,0,0,P(reserved)})&255);
        Call(0xa0fa70,{0,0,0,0,P(reserved)});
        Check(!reserved[1] && !reserved[2] && !reserved[3]);
        vector32::Cleanup(0xa10190,{0xa102da,0xa102e6});
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        Call(0xa103b0);
        Check(vector32::captured);
    }
};
} // namespace volumes

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return volumes::Run<volumes::Original>(argc,argv);
}
