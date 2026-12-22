#include "maui_control.h"
#include "../mauicapture_fixture.h"

namespace mauitest {
using namespace maui32;
struct Original {
    U controls[3][2]{};
    U Control(U id) { return id?P(controls[id-1]):0; }
    U Id(U addr) {
        for (U id=0;id<=3;++id) if (addr==Control(id)) return id;
        std::abort();
    }
    Original() {
        Call(0x1087430);
        Check(Call(0x9b87a0)==0x18ecc2c);
        Check(Call(0x9b8bc0)==0x1fffffff && Call(0x9b8fa0)==0x1fffffff);
    }
    ~Original() {
        Add(1);Add(3);
        Call(0x10b9d70);
        Check(!Size() && !Capacity() && !controls[0][1] && !controls[2][1]);
    }
    void Weak() {
        U a[2]{},b[2]{},c[2]{};
        Call(0x9a4d80,{P(a),Control(1)});
        Call(0x9b9240,{P(a),P(b)});
        Call(0x9b92f0,{P(a),P(c)});
        Check(controls[0][1]==P(c) && c[1]==P(b) && b[1]==P(a));
        Call(0x9a4d60,{0,P(b)});
        Check(c[1]==P(a));
        Call(0x9b9310,{0,P(c)});
        Check(controls[0][1]==P(a));
        c[0]=c[1]=0;
        Call(0x9a4d80,{P(c),Control(2)});
        Call(0x9b8760,{P(a),0,P(c)});
        Check(!controls[0][1] && controls[1][1]==P(a));
        Call(0x9b9330,{P(a)});
        Call(0x9b9260,{0,P(c)});
        Check(!controls[1][1]);
    }
    U Size() { return Call(0x9b87f0); }
    U Capacity() { return Call(0x9b8990); }
    U At(U i) { return Call(0x9b8820,{i}); }
    bool Any() {
        bool found=Call(0x9b6d80)!=0;
        Check(found==!Call(0x9b8800));
        U first{},last{};
        Call(0x9b87d0,{P(&first)});
        Call(0x9b87e0,{P(&last)});
        Check(last-first==Size()*8);
        if (found) Check(Call(0x9b8830)==last-8);
        return found;
    }
    void Add(U id) { Call(0x9b6c00,{},{Control(id)}); }
    void Insert(U index,U id) {
        U out=0,source[2]{};
        Call(0x9a4d80,{P(source),Control(id)});
        Call(0x9b89c0,{0,0,0,0,0,P(&out)},{At(index),P(source)});
        Call(0x9a4d60,{0,P(source)});
        Check(out==At(index));
    }
    void Erase(U index,U count) {
        U out=0;
        if (count==1) Call(0x9b88b0,{0,0,0,0,0,P(&out)},{At(index)});
        else Call(0x9b8a00,{0,0,0,0,0,P(&out)},{At(index),At(index+count)});
        Check(out==At(index));
    }
    void Remove(U id) { Call(0x9b6c90,{},{Control(id)}); }
    U Current() { return Id(Call(0x9b6d40)); }
    void Clear() { Call(0x9b6da0); }
    U Owner(U i) { return Id(Call(0x9a4dd0,{At(i)})); }
    void Chain(U id) {
        U first=At(0),end=At(Size()),n=0;
        for (U p=controls[id-1][1];p;p=Word(p+4)) {
            Check(p>=first && p<end && Word(p)==Control(id)+4 && ++n<=Size());
            std::printf("%u,",(p-first)/8);
        }
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    maui32::Prepare();
    int result=mauitest::CaptureCases<mauitest::Original>(argc,argv);
    maui32::Finish();
    return result;
}
