#include "shape_batch.h"
#include "script_state.h"
#include "bvser.h"
#include "taskcounts.h"
#include "../mauicursor_fixture.h"

namespace pointers {
using bvser32::Word;
using bvser32::Slot;
static U slots[15]{},deviceSlots[16]{},resSlots[13]{},sheetSlots[2]{};
static U root=P(slots),res=P(resSlots),device=P(deviceSlots);
static U sheets[4][2]{};
static U context[11]{},flags[8]{},application[17]{};
static U current;
static Point screen{};
static void Flag(U ptr,bool value) { *reinterpret_cast<unsigned char*>(ptr)=value; }
static U Byte(U ptr) { return *reinterpret_cast<unsigned char*>(ptr); }
static U Id(U s) { return s?Word(s+4):0; }
static U __thiscall Resources(void*) { return P(&res); }
static U __thiscall Config(void*) { return P(context); }
static U __thiscall LoadCached(void*,U out,const char* name,U watcher,U fallback) {
    Check(!watcher && !(fallback&255));
    U id=Load(name);
    Word(out)=id?P(sheets[id]):0;
    Word(out+4)=0;
    return out;
}
static U __thiscall Size(U* sheet,float* out) {
    auto p=sizes[sheet[1]];
    out[0]=p.x;out[1]=p.y;out[2]=1;
    return P(out);
}
static void __thiscall TextureDevice(void*,int x,int y,U ptr,U shared) {
    Check(!shared);
    Texture(x,y,Id(ptr));
}
static void __thiscall Visible(void*,U visible) { Enable(visible&255); }
static void __stdcall Bind(U,U ptr,U shared) { Check(!shared);SetSheet(Id(ptr)); }
static void __thiscall Set(void*,U cursor) { current=cursor; }
static U __thiscall Get(void*) { return current; }
static U __thiscall Mouse(void*,Point* out) { *out=screen;return P(out); }

static void Setup() {
    taskcounts32::Prepare();
    bvser32::Redirect();
    shapes::InitShapes();
    HookJump(0x43ad00,reinterpret_cast<void*>(&Bind));
    for (U fn:{0xb5ec70u,0xb5edb0u,0x1066240u,0x10662a0u,0x10662b0u}) Call(fn);
    U index=Word(0x18ca4c4);
    Call(0x1086070);
    Check(Word(0x1577e28)==index+1 && Word(0x1577e24)==0x138e044);
    Check(Slot(0x1577e24,0)==0x98d0f0);
    Call(0x98d280);
    Call(0x1085f40);
    Call(0x1085f60);
    for (U fn=0x1085f80;fn<=0x1086060;fn+=16) Call(fn);
    Call(0xa4d9a0);Call(0xa4dbd0);
    Check(Call(0x98b3f0)==0x18eab50 && Call(0x98d0b0)==0x18eab50);
    U temp[0x78/4]{};
    Call(0xb5cb00,{0,P(temp)});
    temp[0]=Word(0x18eab50);
    Check(Call(0x98b500,{0,P(temp)},{0})==P(temp));
    for (U i=1;i<=3;++i) { sheets[i][0]=P(sheetSlots);sheets[i][1]=i; }
    sheetSlots[1]=P(reinterpret_cast<void*>(&Size));
    slots[2]=P(reinterpret_cast<void*>(&Config));
    context[10]=P(flags);
    Word(0x18f3238)=P(&root);
    deviceSlots[10]=P(reinterpret_cast<void*>(&TextureDevice));
    deviceSlots[11]=P(reinterpret_cast<void*>(&Visible));
    deviceSlots[14]=P(reinterpret_cast<void*>(&Resources));
    resSlots[12]=P(reinterpret_cast<void*>(&LoadCached));
    Word(0x18f9760)=device;
    Flag(0x1937314,true);
    application[12]=P(reinterpret_cast<void*>(&Set));
    application[14]=P(reinterpret_cast<void*>(&Get));
    application[16]=P(reinterpret_cast<void*>(&Mouse));
}

struct Original {
    script32::State vm;
    shapes::Session batch;
    U ui=P(application),view[0x540/4]{},c=0;
    explicit Original(const Sample& s) {
        Word(0x18ca5d0)=P(&ui);
        Word(0x18ca63c)=s.Test(5)?P(view):0;
        screen=s.screen;
        view[0x480/4]=s.Test(6);
        std::memcpy(view+0x528/4,&s.world,sizeof(s.world));
        Flag(0x18ca540,s.Test(4));
        Flag(0x18ca543,s.Test(7));
        Flag(0x18ca52b,s.Test(9));
        flags[5]=s.Test(16);
        Flag(0x1937324,s.Test(18));
        for (U form=Word(0x1528298);form;form=Word(form+16))
            Call(Slot(form,0),{0,form},{P(vm.wrapper)});
    }
    void Run(const char* code) {
        if (vm.Run(code)) {
            auto* message=reinterpret_cast<char*>(Call(0x41b060,{},{vm.Get(),U(-1)}));
            std::fprintf(stderr,"%s -> %s\n",code,message?message:"error");
            std::abort();
        }
    }
    void Verify() {
        c=current;
        U ref[2]{};
        Check(c && Call(Slot(c,0),{0,c})==0x18eab50);
        Call(Slot(c,1),{0,c},{P(ref)});
        Check(Call(0x98d2a0,{},{P(ref)})==c);
        Check(ref[0]==c && ref[1]==0x18eab50 && Word(ref[1]+8)==0x6c);
        Check(!std::strcmp(reinterpret_cast<char*>(Call(Slot(ref[1],3),{0,ref[1]})),"CMauiCursor"));
        U previous=Word(c+4),copy[2]{},source[2]{c+4,previous},empty[2]{};
        Word(c+4)=P(source);
        Call(0x98d0d0,{P(copy),P(source)});
        Check(copy[0]==c+4 && copy[1]==P(source) && Word(c+4)==P(copy));
        Word(c+4)=previous;
        Call(0x98d0d0,{P(copy),P(empty)});
        Check(!copy[0] && !copy[1]);
        Word(c+0x60)=floats::Bits(13.25f);
        Word(c+0x64)=floats::Bits(-5.5f);
    }
    void Direct() {
        Check(!Call(0x98d090) && !Byte(c+0x45));
        Check(!Call(0x98cff0) && Byte(c+0x45));
        Call(0x98b450,{c,7},{U(-5)});
        Call(0x98b460,{c,17},{8});
        Call(0x98b800,{c,0xa1b2c3d4});
        Call(0x98bcd0,{c,0});
        Call(0x98b950,{c,0});
        Call(0x98b930,{},{c,0});
        Call(0x98bcf0,{c});
        Call(0x98bad0,{c,1});
        Call(0x98bce0,{c});
        Call(0x98b930,{},{c,1});
        Call(0x98bcd0,{c,1});
        Call(0x98b950,{c,1});
    }
    void Display() {
        Call(0x98b9c0,{0,0,0,0,c});
        Call(0x98bae0,{c,0,0,0,0,P(&batch)});
        batch.Flush();
    }
    void Trace() {
        U bits=Byte(c+0x44)|Byte(c+0x45)<<1|Byte(c+0x5c)<<2|Byte(c+0x69)<<3|
            Byte(c+0x6a)<<4|Byte(c+0x6b)<<5|Byte(0x1937324)<<6;
        State(Id(Word(c+0x34)),Id(Word(c+0x3c)),bits,Word(c+0x48),Word(c+0x4c),
              Word(c+0x50),Word(c+0x54),Word(c+0x58),*reinterpret_cast<float*>(c+0x60),
              *reinterpret_cast<float*>(c+0x64));
    }
    ~Original() {
        Check(!current);
        Call(Slot(c,2),{0,c},{1});
        Word(0x18ca5d0)=Word(0x18ca63c)=0;
    }
};
} // namespace pointers

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    pointers::Setup();
    pointers::Run<pointers::Original>(argc>1?std::atoi(argv[1]):1024);
    Call(0x10b9480);
    Call(0x109bca0);
    Call(0x109bc40);
    Call(0x109bbb0);
}
