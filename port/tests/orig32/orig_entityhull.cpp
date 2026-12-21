#include "orig32.h"
#include "../entityhull_fixture.h"

namespace hull {
struct Original {
    Sample local[8]{};
    U vec[4]{P(local),P(local),P(local+8),P(local)};
    U entity[0x2c8/4]{},shape[19]{};
    ~Original() { Reset(); }
    U At(U i) const { return vec[0]+16*i; }
    void Print() {
        if (vec[0]!=vec[3]) Check(local[0].word[0]==P(local+8));
        Show((vec[1]-vec[0])/16,(vec[2]-vec[0])/16,vec[0]==vec[3],reinterpret_cast<void*>(vec[0]));
    }
    void Resize(U n,Sample fill) { Call(0x763510,{n},{P(vec),P(&fill)}); }
    void Write(U pos,Sample s) { std::memcpy(reinterpret_cast<void*>(At(pos)),&s,16); }
    void Reserve(U n) { Call(0x7642d0,{n,P(vec)}); }
    void Insert(U pos,U from,U count) {
        U capacity=(vec[2]-vec[0])/16;
        Call(0x7658f0,{capacity+count+1,0,0,0,P(vec)},{At(pos),At(from),At(from+count)});
    }
    void Erase(U first,U last) {
        Check(Call(0x7642f0,{0,At(last),0,0,0,At(first)},{P(vec)})==At(first));
    }
    void Reset() { Call(0x7bb820,{0,0,0,0,P(vec)}); }
    void SampleHull(U kind,const Shape& data) {
        entity[0x1d4/4]=kind?P(shape):0;
        if (kind==1) {
            shape[0]=0x134c5ec;
            std::memcpy(shape+13,data.extent,12);
            std::memcpy(shape+16,data.offset,12);
        } else if (kind==2) {
            shape[0]=0x134c560;
            std::memcpy(shape+4,data.extent,4);
            std::memcpy(shape+5,data.offset,12);
        }
        Call(0x761790,{P(vec),P(entity)});
    }
};
} // namespace hull
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return hull::Run<hull::Original>(argc,argv);
}
