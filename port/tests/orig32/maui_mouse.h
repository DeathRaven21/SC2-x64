#pragma once
#include "maui_control.h"
#include "../mousepick_fixture.h"

namespace mousepick {
using maui32::Word;
using maui32::Byte;
struct Mouse {
    U data[0x40/4]{};
    Mouse(Sample s) {
        data[3]=Word(Word(0x1529930+20*s.message));
        data[8]=s.x;data[9]=s.y;
        const U bits[]{8,16,32,2,1,4};
        for (U i=0;i<6;++i) Byte(P(data)+0x28+i)=(s.flags&bits[i])!=0;
        data[12]=s.wheel;data[13]=s.delta;
        Byte(P(data)+0x1c)=s.skipped;
    }
    bool Skipped() { return Byte(P(data)+0x1c)!=0; }
};
struct Layers {
    U stack[count][2]{},scenes[count][12]{},elements[count*perLayer][32]{};
    U entries[count][perLayer]{};
    Layers() {
        Check(Call(0x9b6bf0)==0x133e0d8 && Word(0x133e0dc)==0x1529920);
        for (U i=0;i<13;++i) {
            U row=0x1529920+20*i;
            Check(Word(row+8)==0x9b70e0);
            Word(Word(row+16))=101+i;
        }
        for (U i=0;i<count;++i) {
            stack[i][0]=P(scenes[i]);
            scenes[i][2]=P(entries[i]);
            scenes[i][3]=P(entries[i]+perLayer);
            for (U j=0;j<perLayer;++j) entries[i][j]=P(elements[i*perLayer+j]);
        }
        Count(count);
    }
    ~Layers() { Word(0x18f2434)=Word(0x18f2438)=0; }
    void Count(U n) { Word(0x18f2434)=P(stack);Word(0x18f2438)=P(stack+n); }
    U Element(U i) { return P(elements[i]); }
    int Id(U p) {
        if (!p) return -1;
        for (U i=0;i<count*perLayer;++i) if (Element(i)==p) return int(i);
        std::abort();
    }
    void SetLayer(U i,bool visible,bool active) {
        Byte(P(scenes[i])+0x24)=visible;
        Byte(P(scenes[i])+0x25)=active;
    }
    void Set(U id,Box b) {
        auto* a=elements[id];
        a[2]=b.x0;a[3]=b.x1;a[4]=b.y0;a[5]=b.y1;
        Byte(P(a)+0x78)=b.visible;Byte(P(a)+0x79)=b.skip;Byte(P(a)+0x7a)=b.secondary;
    }
    int Pick(int x,int y,bool secondary) {
        return Id(Call(0xb277b0,{U(y),0,U(secondary)},{U(x)}));
    }
    void Classify(Sample sample) {
        Mouse m(sample);
        std::printf("%d ",int(Call(0xcc6310,{0,P(m.data)})));
        for (int j=-2;j<=4;++j) {
            for (U f:{0xcc6030,0xcc60c0,0xcc6150,0xcc61e0,0xcc62b0})
                std::printf("%u",Call(f,{0,P(m.data)},{U(j)})&255);
        }
    }
};
} // namespace mousepick
