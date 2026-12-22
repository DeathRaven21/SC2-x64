#include "blueprint.h"
#include "../uimanagerlua_fixture.h"

namespace uimanagerlua {
using bvser32::Word;
struct Window {
    U slots[8]{},n=0;
    static void __thiscall Push(Window* w,U handler) {
        Check(w->n<8);
        w->slots[w->n++]=handler;
    }
    static U __thiscall Pop(Window* w,U destroy) {
        Check(!(destroy&255));
        return w->n?w->slots[--w->n]:0;
    }
};
struct App {
    U* methods=vt;
    U vt[21]{};
    Trial* t=nullptr;
    Window* windows=nullptr;
    void Show() {
        for (U j=0;j<t->heads;++j) {
            std::putchar('[');
            for (U p=0;p<windows[j].n;++p) std::putchar('0'+windows[j].slots[p]);
            std::putchar(']');
        }
    }
    static U __thiscall Pending(App* self) { self->Show();return self->t->Pending(); }
    static U __thiscall Dispatch(App* self) {
        auto& t=*self->t;
        ++t.step;
        if (t.Change()) Window::Push(&self->windows[t.i%t.heads],1);
        return t.step&1;
    }
    App() {
        vt[19]=P(reinterpret_cast<void*>(Pending));
        vt[20]=P(reinterpret_cast<void*>(Dispatch));
        Word(0x157841c)=P(this);
        HookJump(0xccde50,reinterpret_cast<void*>(Window::Push));
        HookJump(0xccde70,reinterpret_cast<void*>(Window::Pop));
    }
    ~App() { Word(0x157841c)=0; }
};
struct Original {
    script32::State vm;
    App app;
    Original() {
        for (U f:{0x1066560,0x108b560,0x108b580,0x108b590,0x108b5a0,0x108b5d0,0x108b5e0,0x108b5f0}) Call(f);
        for (U p=Word(0x1528298);p;p=Word(p+16))
            std::printf("%s %s %s\n",reinterpret_cast<char*>(Word(p+4)),reinterpret_cast<char*>(Word(p+8)),
                                     reinterpret_cast<char*>(Word(p+12)));
        Call(0x500e80,{0x1528294,0,0,0,0,P(vm.wrapper)});
    }
    void Test(Trial& t) {
        app.t=&t;
        Window windows[8];
        U m=t.Live()?Call(0xa4c470):0;
        U entries[8]{};
        app.windows=windows;
        if (m) {
            for (U j=0;j<t.heads;++j) {
                entries[j]=P(windows+j);
                for (U p=0;p<t.Initial(j);++p) Window::Push(windows+j,1+p%2);
            }
            Word(m+0x60)=P(entries);
            Word(m+0x64)=P(entries+t.heads);
            Word(m+0x68)=P(entries+8);
        }
        blueprint32::Run(vm,t.Script());
        std::printf("%s ",blueprint32::Result(vm).c_str());
        if (m) {
            U p=m+0x38;
            auto* shader=reinterpret_cast<const char*>(Word(m+0x4c)<16?p:Word(p));
            std::printf("%s ",shader);
            app.Show();
            Word(m+0x60)=Word(m+0x64)=m+0x70;
            Word(m+0x68)=m+0x78;
            Call(0xa4c4f0);
        }
    }
};
} // namespace uimanagerlua
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return uimanagerlua::Cases<uimanagerlua::Original>(argc,argv);
}