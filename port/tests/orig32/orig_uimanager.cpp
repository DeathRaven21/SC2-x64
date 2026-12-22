#include "bvser.h"
#include "../uimanager_fixture.h"

namespace uimanager {
using bvser32::Word;
using bvser32::Slot;
static U cleanup;
static int __cdecl SaveExit(U fn) { cleanup=fn;return 0; }
static void CheckExits() {
    HookJump(0xefdfec,reinterpret_cast<void*>(SaveExit));
    for (U i=0;i<2;++i) {
        Call(i?0x108b600:0x108b540);
        Check(cleanup==0x10bc9a0+32*i && !Word(0x18efba0+4*i));
        Call(cleanup);
    }
}
struct Window {
    U handler=0;
    static inline U live=0;
    static U __thiscall Construct(U ptr) { return ptr; }
    static void __thiscall Push(Window* self,U ptr) {
        Check(!self->handler && Word(ptr)==0x1398728);
        self->handler=ptr;
        ++live;
    }
    static U __thiscall Pop(Window* self,U destroy) {
        Check(self->handler && !(destroy&255));
        U ptr=self->handler;
        self->handler=0;
        return ptr;
    }
    static void __thiscall Delete(U ptr,U destroy) {
        Check((destroy&255)==1 && Word(ptr)==0x1398728 && live);
        --live;
        std::free(reinterpret_cast<void*>(ptr));
    }
    static void Setup() {
        HookJump(0xcc6540,reinterpret_cast<void*>(Construct));
        HookJump(0xccde50,reinterpret_cast<void*>(Push));
        HookJump(0xccde70,reinterpret_cast<void*>(Pop));
        HookJump(0xa36b10,reinterpret_cast<void*>(Delete));
    }
};
struct Original {
    U cursors[3][2]{};
    Window windows[12]{};
    U m,other;
    U Ptr(U i) const { return i?P(cursors[i]):0; }
    U Index(U target) const {
        for (U i=0;i<3;++i) if (target==Ptr(i)) return i;
        std::abort();
    }
    const char* Shader() const {
        U p=m+0x38;
        return reinterpret_cast<const char*>(Word(m+0x4c)<16?p:Word(p));
    }
    static U Size(U v) { return Call(0xa4e440,{0,v}); }
    static U Cap(U v) { return (Word(v+8)-Word(v))/4; }
    static U At(U v,U i) { return Word(Call(0xa4e4b0,{v,0,i})); }
    Original() {
        Check(!Call(0xa4c4e0) && !Call(0xa4c0e0));
        m=Call(0xa4c470);
        Check(m && Word(m)==0x139a47c && m==Call(0xa4c4e0) && m==Call(0xa4c470));
        Check(!Word(m+0x30) && !(Call(Slot(m,3),{0,m})&255));
        Check(Word(m+8)==m+0x18 && Word(m+16)-Word(m+8)==16);
        Check(!std::strcmp(Shader(),"TAlphaBlendLinearSampleNoDepth") && !Call(Slot(m,14),{0,m}));
        Check(!(Call(Slot(m,23),{0,m})&255) && CallF(Slot(m,11),{0,m})==1 && !Word(m+0x98));
        Check((Call(Slot(m,26),{0,m})&255) && (Call(Slot(m,27),{0,m})&255));
        other=Call(0xefe00e,{},{0xa0});
        Check(Call(0xa4c540,{0,0,0,0,other})==other);
        U link[2]{};
        Call(0xa4e380,{P(link),Ptr(1)});
        Check(cursors[1][1]==P(link));
        Call(0xa4e360,{0,P(link)});
        Check(!cursors[1][1]);
    }
    void Set(const Trial& t) {
        Call(Slot(m,13),{0,m},{P(t.shader.c_str())});
        Call(Slot(m,10),{0,m},{t.alpha});
        Call(Slot(m,15),{0,m},{t.x,t.y});
        Call(Slot(m,22),{0,m},{t.n&1});
        Change(1);
    }
    void Change(U i) { Call(Slot(m,12),{0,m},{Ptr(i)}); }
    void SetOther(U i) { Call(0xa4e380,{other+0x28,Ptr(i)}); }
    void Sample(const Trial& t) {
        U links=0;
        for (U i:{1u,2u}) {
            for (U p=cursors[i][1];p;p=Word(p+4)) {
                Check(Word(p)==Ptr(i)+4 && links<4);
                links+=i;
            }
        }
        U xy[2]{};
        Check(Call(Slot(m,16),{0,m},{P(xy)})==P(xy));
        U a=Call(Slot(m,14),{0,m});
        U b=Call(Slot(other,14),{0,other});
        Check(Call(0xa4e3d0,{m+0x28})==a && Call(0xa4e3e0,{other+0x28})==b);
        t.Print(Index(a)+10*Index(b),Shader(),floats::Bits(float(CallF(Slot(m,11),{0,m}))),
                xy[0],xy[1],Call(Slot(m,23),{0,m})&255,links);
    }
    void Windows(const Trial& t) {
        Check(Call(Slot(m,1),{0,m},{0,P(windows)})==~0u);
        U a=m+0x60,b=m+0x78;
        for (U i=0;i<t.windows;++i) {
            U parent=i%3 ? P(&windows[i+1]):0;
            Check(Call(Slot(m,1),{0,m},{P(&windows[i]),parent})==i);
            Check(At(a,i)==P(&windows[i]) && At(b,i)==parent && windows[i].handler);
            std::printf("%u/%u ",Cap(a),Cap(b));
        }
        if (t.n%3!=1) {
            Call(Slot(m,4),{0,m});
            Check(!Size(a) && Cap(a)==2 && Cap(b)==2 && !Window::live);
        }
    }
    void Insert(const Trial& t) {
        U data[6]{},v=P(data),range[20];
        if (t.n%2) Call(0xa4e3f0,{v});
        else Call(0xa4e880,{v,v+16});
        for (U i=0;i<20;++i) range[i]=P(windows+(i+7)%12);
        for (U i=0;i<t.start;++i) Call(0xa4e480,{v,0,P(range+i)});
        Call(0xa4e770,{v},{Word(v)+4*t.at,P(range),P(range+t.count)});
        std::printf("%u/%u ",Size(v),Cap(v));
        for (U i=0;i<Size(v);++i) std::printf("%u,",(At(v,i)-P(windows))/U(sizeof(Window)));
        U dtor[]{0xa4e410,0xa4e450,0xa4e890};
        Call(dtor[t.n%3],{0,0,0,0,v});
        Check(Cap(v)==2 && !Size(v));
    }
    void Close(bool first) {
        if (first) Call(0xa4c520,{0,0,0,0,other});
        Call(0xa4c4f0);
        Call(0xa4c4f0);
        Check(!Call(0xa4c4e0));
        if (!first) Call(0xa4c520,{0,0,0,0,other});
        Check(!Window::live && !cursors[1][1] && !cursors[2][1]);
    }
};
} // namespace uimanager
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    uimanager::CheckExits();
    uimanager::Window::Setup();
    return uimanager::Run<uimanager::Original>(argc,argv);
}