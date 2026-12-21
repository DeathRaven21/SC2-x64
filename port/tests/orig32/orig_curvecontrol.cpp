#include "scr_window.h"
#include "../curvecontrol_fixture.h"

namespace curvecontrol {
using scrwx::Fn;
using scrwx::String;
using scrwx::W;
struct Driver {
    U data[0x1a8/4]{};
    U self=P(data);
    static inline U events;
    static Definition Describe(U index) {
        auto* d=reinterpret_cast<const Definition*>(0x133e7c8+32*index);
        static_assert(sizeof(Definition)==32);
        return *d;
    }
    static U __stdcall Create(U target,U parent,int id,String* name) {
        Check(parent==77);
        W(target+0x28)=U(id);Created(id,name->text);
        return target;
    }
    static U __thiscall ShowWindow(U,bool enable) { Check(enable);Event('S');return 1; }
    static void __thiscall Capture(U) { Event('C'); }
    static void __thiscall Release(U) { Event('R'); }
    static U __thiscall Process(U target,U event) {
        Check(W(event+8)==target && W(event+12)==W(0x1578158));
        Changed(int(W(event+0x14)));
        return 1;
    }
    static void __thiscall Refresh(U,U erase,U rect) { Check(erase && !rect);Event('F'); }
    static void __thiscall Destroy(U) { Event('D'); }
    static String* __thiscall Copy(String* dst,const String* src) { *dst=*src;return dst; }

    // Keep the original CRT decimal formatting and query the fixture heap.
    __attribute__((regparm(1))) static U AllocationSize(void* p) { return _msize(p); }
    static void Setup() {
        HookJump(0xcbef10,Fn(scrwx::MakeString));
        HookJump(0xbbc9d0,Fn(AllocationSize));
        Call(0x1068d70);
        HookJump(0xcbf280,Fn(Copy));
        HookJump(0x7424a0,Fn(Create));
        HookJump(0xcd09e0,Fn(ShowWindow));
        HookJump(0xccf370,Fn(Capture));
        HookJump(0xccf3d0,Fn(Release));
        HookJump(0xce02f0,Fn(Process));
        HookJump(0xce00e0,Fn(Destroy));
        HookJump(0xcc1150,Fn(scrwx::Empty));
        W(0x136f7ec+0xf0)=P(Fn(Refresh));
        events=W(Call(0x7441e0)+4);
        Check(events==0x1528d48);
        for (U i=0;i<10;++i) W(W(events+20*i+16))=i+100;
        W(0x1578158)=800;
    }
    static void Finish() { Call(0x1098fc0); }
    Driver(int id,float range,const Definition& d) {
        Check(Call(0x742ca0,{},{self,77,U(id),Bits(range),Bits(d.minimum),Bits(d.maximum),
                                Bits(d.value),Bits(d.spread)})==self);
        Check(W(self)==0x136f7ec);
    }
    ~Driver() { Call(W(W(self)+4),{0,self},{0}); }
    void Name(const wchar_t* label,const wchar_t* name) {
        String text{scrwx::Keep(label)};
        Call(W(W(self)+0x40),{0,self},{P(&text)});
        W(self+0x190)=P(scrwx::Keep(name));
        Text(reinterpret_cast<const wchar_t*>(W(self+0x18c)));
        Text(reinterpret_cast<const wchar_t*>(W(self+0x190)));
    }
    void Size(int w,int h) { Call(0x742ad0,{0,U(h),U(w)},{self}); }
    void Mouse(Input kind,int x,int y,bool control,bool alt,int rotation) {
        U entry=events+20*U(kind),event[16]{};
        event[3]=W(W(entry+16));
        event[8]=U(x);event[9]=U(y);event[10]=U(control)<<24;
        event[11]=U(alt)<<8;event[12]=U(rotation);
        Call(W(entry+8),{0,self},{P(event)});
    }
    void Replace(Key k) { Call(0x742e70,{self,0,0,0,0,0,Bits(k.z),Bits(k.x)},{Bits(k.y)}); }
    void Range(float range) { Call(0x7431c0,{0,0,0,0,self},{Bits(range)}); }
    void Record() {
        U begin=W(self+0x148),end=W(self+0x14c),selected=W(self+0x130);
        State((selected-begin)/12,W(self+0x1a0),bool(W(self+0x188)&255),
              int(W(self+0x198)),int(W(self+0x19c)),(end-begin)/12);
        for (U i:{0x138,0x140,0x168,0x178,0x180}) {
            Show(floats::FromBits(W(self+i)));Show(floats::FromBits(W(self+i+4)));
        }
        for (U p=begin;p<end;p+=12) Show(*reinterpret_cast<Key*>(p));
        for (U line=0;line<3;++line) {
            Point point{};
            Call(0x742c00,{P(&point),0,self},{W(selected),W(selected+4),W(selected+8),line});
            std::printf(" %d,%d",point.x,point.y);
        }
    }
    void Write(U mode) {
        U stream[15]{},writer[3]{};
        Call(0xb81f30,{0,16},{P(stream)});
        Call(0xb83490,{P(writer),P(stream)});
        writer[1]=mode;
        Call(0x742f40,{},{self,P(writer)});
        Output(std::string(reinterpret_cast<char*>(stream[4]),stream[5]-stream[4]));
        Call(W(stream[0]),{0,P(stream)},{0});
    }
};
} // namespace curvecontrol
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return curvecontrol::Cases<curvecontrol::Driver>(argc,argv);
}
