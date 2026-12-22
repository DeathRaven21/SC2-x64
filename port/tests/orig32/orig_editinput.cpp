#include "bvser.h"
#include "statvalues.h"
#include "../editinput_fixture.h"

namespace editinput {
using bvser32::Word;
using Text=stats32::Text;
static Text* __cdecl Read(Text* result) {
    stats32::Init(*result,ReadText());
    return result;
}
static int __stdcall FitText(U face,const char* text,float x) {
    Check(face!=0);
    return Fit(text,x);
}
static bool __thiscall Dispatch(U target,const U* event) {
    auto* text=reinterpret_cast<Text*>(target+0x80);
    return Dispatched(event[0],event[6],text->c_str());
}
__attribute__((naked)) static void Width() {
    asm volatile("xorps %xmm0,%xmm0;ret $4");
}
struct Original {
    U boxes[3][0x110/4]{},scene[17]{},def[39]{},filler[32]{},layers[4]{},font[12]{};
    U Id(int i) const { return P(boxes[i]); }
    U Method(int i,U slot) const { return Word(boxes[i][0]+slot*4); }
    Original() {
        font[1]=4;
        for (int i=0;i<3;++i) {
            auto& e=boxes[i];
            Check(Call(0xb14c50,{P(scene),0,0,0,Id(i),P(def)})==Id(i));
            e[2]=4;e[3]=404;e[0x100/4]=Limit();e[0x9c/4]=P(font);
            Text s{};
            stats32::Init(s,Contents(i));
            Call(0xb15bd0,{P(&s),Id(i)});
            Check(stats32::Take(s)==Contents(i));
        }
        layers[0]=Id(0);layers[1]=P(filler);layers[2]=Id(1);layers[3]=Id(2);
        scene[2]=P(layers);scene[3]=scene[4]=P(layers+4);
    }
    ~Original() {
        Word(0x18c98a8)=0;
        for (int i=0;i<3;++i) Call(Method(i,0),{0,Id(i)},{0});
        Check(font[1]==1);
    }
    void Acquire(int i,bool keys) { Call(Method(i,9),{0,Id(i)},{U(keys)}); }
    void Release(int i) { Call(Method(i,10),{0,Id(i)}); }
    bool Event(int i,U type,U key,U mask,float x) {
        U event[15]{};
        event[0]=type;event[2]=Bits(x);event[6]=key;event[8]=mask;
        return Call(Method(i,5),{0,Id(i)},{P(event)})&255;
    }
    void Show(int i) {
        int current=-1;
        for (int j=0;j<3;++j) if (Word(0x18c98a8)==Id(j)) current=j;
        auto* text=reinterpret_cast<Text*>(Id(i)+0x80);
        auto* p=boxes[i];
        Box(current,*reinterpret_cast<unsigned char*>(0x1526a1d)!=0,p[0xf4/4]&255,text->c_str(),
            p[0xe8/4],p[0xec/4],p[0xf0/4],p[0x104/4],p[0xfc/4]);
    }
};
} // namespace editinput
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    Call(0x1090050);
    HookJump(0x523640,reinterpret_cast<void*>(editinput::Read));
    HookJump(0x5237a0,reinterpret_cast<void*>(editinput::WriteText));
    HookJump(0x42a660,reinterpret_cast<void*>(editinput::Width));
    HookJump(0x42a6d0,reinterpret_cast<void*>(editinput::FitText));
    HookJump(0xb11cf0,reinterpret_cast<void*>(editinput::Dispatch));
    return editinput::Run<editinput::Original>(argc,argv);
}