#include "orig32.h"
#include "../viewportfocus_fixture.h"

namespace viewportfocus {
struct Original {
    U slots[3]{},renderer=P(slots),view=0x1395f64,entries=0;
    static inline U context[13]{},display[3][0x98/4]{};
    static U& Word(U address) { return *reinterpret_cast<U*>(address); }
    static U __thiscall GetContext(void*) {
        std::putchar('C');
        return P(context);
    }
    Original() {
        slots[2]=P(reinterpret_cast<void*>(GetContext));
        SetImport(0x10c5890,reinterpret_cast<void*>(Focus));
        U method=Word(view+0x18);
        Ensure(method==0x9ff310);
        U table=Call(method,{0,P(&view)});
        Ensure(table==0x133deb0 && Word(table)==Call(0x433a80));
        Ensure(table==Call(method,{0,P(&view)}));
        entries=Word(table+4);
        Ensure(entries==0x152a328 && !Word(entries+40+8));
    }
    void Setup(const Trial& t) {
        Word(0x18f3238)=t.device?P(&renderer):0;
        *reinterpret_cast<unsigned char*>(0x18ed498)=t.enabled;
        context[10]=P(display); context[11]=context[12]=P(display+t.heads);
        for (U i=0;i<t.heads;++i) {
            display[i][1]=i+100;
            display[i][2]=t.Window(i);
        }
    }
    void Send(U i) {
        U* entry=reinterpret_cast<U*>(entries+20*i);
        Ensure(entry[2]==(i?0x9ff2b0u:0x9ff280u) && !entry[3]);
        Ensure(entry[4]==(i?0x157812cu:0x1577fe8u));
        floats::Print(entry[0]); floats::Print(entry[1]); floats::Print(i);
        Call(entry[2],{0,P(&view)},{0});
    }
};
} // namespace viewportfocus
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return viewportfocus::Run<viewportfocus::Original>(argc,argv);
}