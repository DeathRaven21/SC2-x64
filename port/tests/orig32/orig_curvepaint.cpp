#include "scr_window.h"
#include "../curvepaint_fixture.h"

namespace curvepaint {
using scrwx::W;
using scrwx::String;
using scrwx::Fn;
struct Driver {
    static inline U dc[64]{};
    static inline const Trial* trial;
    U data[0x1a8/4]{};
    static U __thiscall Begin(U target,U window) {
        Check(W(window)==0x136f7ec);
        W(target)=P(dc);
        return target;
    }
    static void __thiscall Size(U,int* w,int* h) { *w=trial->width;*h=trial->height; }
    static void __thiscall SetPen(U,U pen) {
        Check(pen==0x1578248 || pen==0x1578214);
        Pen(pen==0x1578214);
    }
    static void __thiscall DrawPolygon(U,int n,const Point* points,int dx,int dy,int fill) {
        Check(n==6 && !dx && !dy);
        Polygon(fill);
        for (int i=0;i<n;++i) XY(points[i].x,points[i].y);
    }
    static void __thiscall Line(U,int x,int y,int u,int v) { Segment(x,y,u,v); }
    static void __thiscall Rectangle(U,int x,int y,int w,int h) { Rect(x,y,w,h); }
    static U __cdecl SystemFont(U target,int id) { W(target)=U(id);return target; }
    static void __thiscall SelectFont(U,U font) { Font(int(W(font))); }
    static void __thiscall Extent(U,const String* s,int* w,int* h,U a,U b,U c) {
        Check(!a && !b && !c);
        auto p=Measure(s->text);
        *w=p.x;*h=p.y;
    }
    static void __thiscall DrawText(U,const String* s,int x,int y) { Label(s->text,x,y); }
    // Keep the original CRT decimal formatting and query the fixture heap.
    __attribute__((regparm(1))) static U AllocationSize(void* p) { return _msize(p); }
    static void Setup() {
        W(0x1578248)=0x1578248;W(0x1578214)=0x1578214;
        HookJump(0xcdd580,Fn(Begin));
        HookJump(0xcdd670,Fn(scrwx::Empty));
        HookJump(0xd0bb70,Fn(SystemFont));
        HookJump(0xd0fc20,Fn(SelectFont));
        HookJump(0xcc41b0,Fn(scrwx::Empty));
        HookJump(0xbbc9d0,Fn(AllocationSize));
        dc[0xe8/4]=P(Fn(Size));
        dc[0x38/4]=P(Fn(SetPen));
        dc[0xf4/4]=P(Fn(DrawPolygon));
        dc[0xb4/4]=P(Fn(Line));
        dc[0xc4/4]=P(Fn(Rectangle));
        dc[0xdc/4]=P(Fn(DrawText));
        W(0x136f7ec+0x120)=P(Fn(Extent));
    }
    explicit Driver(const Trial& t) {
        scrwx::storage.clear();
        trial=&t;
        data[0]=0x136f7ec;
        data[0x130/4]=P(t.keys+t.selected);
        data[0x148/4]=P(t.keys);data[0x14c/4]=P(t.keys+t.count);
        std::memcpy(data+0x178/4,t.minimum,sizeof t.minimum);
        std::memcpy(data+0x180/4,t.maximum,sizeof t.maximum);
        data[0x18c/4]=P(scrwx::Keep(t.label));
    }
    void Paint() {
        U table=Call(0x7441e0);
        U binding=W(table+4);
        Check(W(binding+8)==0x743d40);
        Call(W(binding+8),{0,P(data)},{0});
        Show(floats::FromBits(data[0x168/4]));
        Show(floats::FromBits(data[0x16c/4]));
    }
};
} // namespace curvepaint
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return curvepaint::Cases<curvepaint::Driver>(argc,argv);
}
