#include "maui_control.h"
#include "shape_batch.h"
#include "../mauibitmap_fixture.h"

namespace mauitest {
using namespace maui32;
static U __thiscall Pixel(U* self,U x,U y) { return Alpha(self[1],x,y); }
static U __thiscall Size(U* self,float* result) {
    result[0]=W(self[1])+.5f;result[1]=H(self[1])+.25f;result[2]=1;
    return P(result);
}
static void __cdecl Log(const char* fmt,...) {
    char text[384];
    va_list ap;
    va_start(ap,fmt);
    std::vsnprintf(text,sizeof(text),fmt,ap);
    va_end(ap);
    std::printf(" {%s}",text);
}
static void __stdcall Bind(U* ref) { Check(ref[0] && !ref[1]); }
static void __stdcall BindSheet(U,U sheet,U count) { Check(sheet && !count); }
static void __stdcall Override(U text,U yuv) { Check(Word(text+20)==4 && !(yuv&255)); }
struct Original : State {
    U storage[2][0x1c0/4]{},frames[8][5]{},refs[8][2]{};
    U table[3]{0,P(reinterpret_cast<void*>(&Size)),P(reinterpret_cast<void*>(&Pixel))};
    U image=P(storage[0]),shared=P(storage[1]);
    shapes::Session batch;
    void Build(U) {
        Run(bitmapScript);
        U value[5]{};
        Global(value,"picture");
        Check(Call(0x97b8f0,{},{image,P(value),0,0,0x656c6974,0,0,0,4,15})==image);
        Call(0x97ba90,{P(value)});
        Global(value,"shared");
        Check(Call(0x97b8f0,{},{shared,P(value),0,0,0,0,0,0,0,15})==shared);
        Release(value);
        U ref[2]{};
        Call(0x97b770,{0,image},{P(ref)});
        Check(ref[0]==image && ref[1]==0x18ea158 && Word(ref[1]+8)==0x1c0);
        Check(!std::strcmp(reinterpret_cast<const char*>(Call(0x97b830)),"CMauiBitmap"));
    }
    void Append(U i,bool direct) {
        auto* p=frames[i];
        p[0]=P(table);p[1]=i;p[3]=W(i);p[4]=H(i);
        refs[i][0]=P(p);
        if (direct) Call(0x97c070,{0,0,0,0,0,image},{P(refs[i])});
        else Call(0x97be40,{0,P(refs[i])},{image});
    }
    void Share() {
        Call(0x97bd50,{image,shared});
        std::printf(" %u %08x %08x",(Word(shared+0x138)-Word(shared+0x134))/20,
            Bits(float(CallF(0x980340,{},{shared+0x140}))),Bits(float(CallF(0x980340,{},{shared+0x154}))));
    }
    void Set(U n) {
        auto sequence=Sequence(n);
        U begin=P(sequence.data()),end=begin+4*U(sequence.size()),source[]{0,begin,end,end};
        switch (n%5) {
        case 0: Call(0x97c630,{},{image,P(source)});break;
        case 1: Call(0x97c730,{},{image});break;
        case 2: Call(0x97c800,{},{image});break;
        case 3: Call(0x97c8d0,{image});break;
        case 4: Call(0x97ca30,{image});break;
        }
        U p=Word(image+0x194);
        Pattern(reinterpret_cast<int*>(p),(Word(image+0x198)-p)/4,(Word(image+0x19c)-p)/4);
        Call(0x97c4c0,{0,image,n%11-2});
        Call(0x97c220,{image,0,0,0,0,0,0,Bits(-.25f)},{Bits(.125f),Bits(1.5f),Bits(.875f)});
        Byte(image+0x17c)=n&1;
        Byte(image+0x17d)=bool(n&2);
        Word(image+0x104)=Bits((n&4)?.25f:0);
        Word(image+0x108)=Bits(12.25f);
        Word(image+0x10c)=Bits(5.5f);
        Byte(image+0x185)=bool(n&8);
        Call(0x97c430,{0,0,0,0,image});
        if (n&16) {
            U mask=Call(0xefe00e,{},{20}),pixels=Call(0xefe00e,{},{56});
            Word(mask)=pixels;Word(mask+16)=2;
            for (U i=0;i<14;++i) Word(pixels+4*i)=MaskWord(i);
            Word(image+0x178)=mask;
        }
        if (n&64) Call(0x97cf00,{},{image,0,0x74736574,0,0,0,4,15});
        if (n%37==0) Call(0x97bad0,{0,image});
    }
    bool Hit(float x,float y) { return (Call(0x97c310,{0,image},{Bits(x),Bits(y)})&255)!=0; }
    void Draw(U) {
        Call(0x97cb90,{0,image},{P(&batch),1});
        batch.Flush();
    }
    void Tick(float dt) {
        Call(0x97c5d0,{0,image},{Bits(dt)});
        Status(Word(image+0x188),Byte(image+0x184),Byte(image+0xeb),Float(Word(image+0x18c)));
    }
    void End() {
        Call(0x97c500,{0,0,0,0,image});
        Call(0x97c470,{0,image});
        Call(0x97c1c0,{0,0,0,0,image});
        Status(Word(image+0x188),Byte(image+0x184),Byte(image+0xeb),Float(Word(image+0x18c)));
        Delete(image);
        Delete(shared);
    }
};
} // namespace mauitest

int main(int argc,char** argv) {
    using namespace mauitest;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    maui32::Prepare();
    Call(0x10859a0);
    Call(0xb661b0);
    shapes::InitShapes();
    HookJump(0xb7d2b0,reinterpret_cast<void*>(&Log));
    HookJump(0x43a9d0,reinterpret_cast<void*>(&Bind));
    HookJump(0x43ad00,reinterpret_cast<void*>(&BindSheet));
    HookJump(0x43af40,reinterpret_cast<void*>(&Override));
    U temp[0x78/4]{};
    Call(0xb5cb00,{0,P(temp)});
    temp[0]=maui32::Word(0x18ea158);
    Check(Call(0x97b840,{0,P(temp)},{0})==P(temp));
    int status=Cases<Original>(argc,argv);
    Call(0x10b9320);
    maui32::Finish();
    return status;
}
