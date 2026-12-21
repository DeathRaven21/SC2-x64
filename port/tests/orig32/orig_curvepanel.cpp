#include "scr_window.h"
#include "../curvepanel_fixture.h"

namespace curvepanel {
using scrwx::Fn;
using scrwx::W;
using scrwx::String;
struct Driver {
    static inline U handles[20]{},last,slots[140]{};
    U data[0x150/4]{};
    static U Id(U object) {
        if (object==77) return 77;
        for (U i=1;i<=last;++i) if (handles[i]==object) return i;
        std::abort();
    }
    static U Track(U target) {
        Check(last<19);
        handles[++last]=target;
        W(target)=P(slots);
        return last;
    }
    static U __stdcall Panel(U self,U parent,String* name) {
        Widget(Track(self),Id(parent),-1,name->text);
        return self;
    }
    static U __stdcall Curve(U self,U parent,int id,String* name) {
        W(self+0x28)=U(id);
        Widget(Track(self),Id(parent),id,name->text);
        return self;
    }
    static U __thiscall ShowWindow(U,bool v) { Check(v);Event('S');return 1; }
    static U __thiscall Process(U self,U event) {
        Check(W(event+8)==self && W(event+12)==W(0x1578158));
        Changed(int(W(event+0x14)));
        return 1;
    }
    static void __thiscall Refresh(U,U erase,U rect) { Check(erase && !rect);Event('F'); }
    static void __thiscall DestroyCurve(U) { Event('X'); }
    static void __thiscall DestroyPanel(U self) {
        U child=W(self+0x134);
        Call(W(W(child)+4),{0,child},{1});
        for (U i=3;i<=last;++i) Call(0xbbc8a0,{},{handles[i]});
        Event('D');
    }
    static U __thiscall Box(U self,int o) { Sizer(Track(self),o);return self; }
    static U __thiscall Label(U self,U parent,int id,String* text,U pos,U size,int style,String* name) {
        Check(pos==0x14fe578 && size==0x14fe570);
        Widget(Track(self),Id(parent),id,name->text,text->text,style);
        return self;
    }
    static U __thiscall Field(U self,U parent,int id,String* text,U pos,U size,int style,U validator,String* name) {
        Check(validator==0x15783d4);
        Label(self,parent,id,text,pos,size,style,name);
        Edit(id,text->text);
        return self;
    }
    static void __thiscall SetText(U self,String* s) { Set(Id(self),s->text); }
    static void __thiscall AddSizer(U self,U child,int p,int flags,int border,U extra) {
        Check(!extra);Add('Z',Id(self),Id(child),p,flags,border);
    }
    static void __thiscall AddWindow(U self,U child,int p,int flags,int border,U extra) {
        Check(!extra);Add('W',Id(self),Id(child),p,flags,border);
    }
    static void __thiscall AddSpacer(U self,int w,int h,int p,int flags,int border,U extra) {
        Check(!extra);Add('P',Id(self),U(w*1000+h),p,flags,border);
    }
    static void __thiscall SetSizer(U self,U s,int destroy) { Add('A',Id(self),Id(s),destroy,0,0); }
    __attribute__((regparm(1))) static U AllocationSize(void* p) { return _msize(p); }
    static void Setup() {
        Call(0x1068d70);
        HookJump(0xbbc9d0,Fn(AllocationSize));
        HookJump(0xcbef10,Fn(scrwx::MakeString));
        HookJump(0x52cf20,Fn(Panel));
        HookJump(0x7424a0,Fn(Curve));
        HookJump(0xcd09e0,Fn(ShowWindow));
        HookJump(0xce02f0,Fn(Process));
        HookJump(0xcc1150,Fn(scrwx::Empty));
        HookJump(0xce00e0,Fn(DestroyCurve));
        HookJump(0xd0ac40,Fn(DestroyPanel));
        HookJump(0xcef750,Fn(Box));
        HookJump(0x4ef6f0,Fn(Label));
        HookJump(0x4ef7f0,Fn(Field));
        HookJump(0xccea50,Fn(SetSizer));
        slots[0x10/4]=P(Fn(AddSpacer));
        slots[0x14/4]=P(Fn(AddSizer));
        slots[0x18/4]=P(Fn(AddWindow));
        slots[0x21c/4]=P(Fn(SetText));
        W(0x136f7ec+0xf0)=P(Fn(Refresh));
        W(0x1578158)=321;
    }
    static void Finish() { Call(0x1098fc0); }
    explicit Driver(const Trial& t) {
        scrwx::storage.clear();
        last=0;
        U target=P(data);
        Check(Call(0x744200,{},{target,77,U(t.id),Bits(t.range),Bits(t.lo),Bits(t.hi),
                                Bits(t.value),Bits(t.spread)})==target);
        Check(W(target)==0x136fa0c && W(target+0x134)==handles[2]);
        Check((W(target+0xcc)&1) && (W(target+0x14c)&255));Event('L');
    }
    ~Driver() { Call(W(W(P(data))+4),{0,P(data)},{0}); }
    void Record() {
        U e=handles[2],begin=W(e+0x148),end=W(e+0x14c);
        Mark((W(e+0x130)-begin)/12,(end-begin)/12,
             floats::FromBits(W(e+0x17c)),floats::FromBits(W(e+0x184)));
        for (U p=begin;p<end;p+=12) Show(*reinterpret_cast<Key*>(p));
    }
    static void Edit(int id,const wchar_t* text) {
        U event[13]{};
        event[5]=U(id);
        event[8]=P(scrwx::Keep(text));
        U binding=W(Call(0x7453f0)+4)+20*U(id-0x26e);
        Check(W(binding)==U(id) && W(binding+8)==0x7451a0);
        Call(W(binding+8),{0,handles[1]},{P(event)});
        Check((event[7]&255)==1);Event('K');
    }
    void First() { Call(0x742f10,{handles[2]}); }
    void Update() { Call(0x744f50,{0,0,0,0,handles[1]}); }
    void SetCurve(const Trial& t) {
        U src[]{0,Bits(t.lo),Bits(t.range),Bits(t.hi),P(t.keys),P(t.keys+t.count),P(t.keys+t.count),0};
        Call(0x74c760,{P(src),handles[2]});
    }
};
} // namespace curvepanel
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return curvepanel::Cases<curvepanel::Driver>(argc,argv);
}
