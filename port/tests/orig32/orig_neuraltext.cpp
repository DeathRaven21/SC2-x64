#include "vector_unwind.h"
#include "bvser.h"
#include "../neuraltext_fixture.h"

namespace neuraltext {
using bvser32::Word;
struct Original {
    U data[4]{},p=P(data);
    bool alternate;
    static void Setup() {
        bvser32::Redirect();
        vector32::LengthError(0x66a5a0);
        vector32::Cleanup(0x669e70,{0x66a01b,0x66a0ee});
        vector32::Cleanup(0x66bb20,{0x66bb63});
        vector32::Cleanup(0x66d220,{0x66d265});
    }
    Original(U n,bool second):alternate(second) {
        Check(Call(0x882170,{n,0,0,0,0,p})&255);
        Check(data[1]==data[2] && data[1]+44*n==data[3]);
    }
    ~Original() {
        Call(alternate?0x8821c0:0x8806c0,{0,0,0,0,p});
        Check(!data[1] && !data[2] && !data[3]);
    }
    U At(U index) const { return data[1]+44*index; }
    void Place(U index,U source) {
        U out=0;
        Check(Call(0x6695f0,{0,0,0,0,0,p},{P(&out),At(index),source})==P(&out));
        Check(out==At(index));
    }
    void Insert(U index,const Entry& item) {
        U value[]{Bits(item.x),Bits(item.y),0,0,0,0,0,0,15,U(item.height),item.color};
        Call(0x405770,{0,P(value+2)},{P(item.name.c_str()),U(item.name.size())});
        Place(index,P(value));
        Call(0x66c090,{0,0,0,0,P(value)});
        Check(value[8]==15 && !value[7] && !(value[3]&255));
    }
    void Alias(U index,U from) { Place(index,At(from)); }
    void Dump() const {
        for (U v=data[1];v<data[2];v+=44) {
            auto* text=reinterpret_cast<const char*>(Word(v+32)<16 ? v+12 : Word(v+12));
            Record(Word(v),Word(v+4),text,int(Word(v+36)),Word(v+40));
        }
    }
    void Truncate(U count) {
        Call(0x66a580,{0,data[2]},{At(count)});
        data[2]=At(count);
    }
};
} // namespace neuraltext
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return neuraltext::Run<neuraltext::Original>(argc,argv);
}