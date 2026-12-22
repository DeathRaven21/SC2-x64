#include "objective_panel.h"
#include "../objectivedetail_fixture.h"

namespace objectivedetail {
static void __stdcall HideResearch(U hide) {
    Check(!hide);
    Byte(0x18f4588)=0;
    ClosePanel();
}
static void __cdecl ShowResearch() { Open(); }
static U __stdcall Lookup(stats32::Text name) {
    return Id(stats32::Take(name));
}
static void __stdcall Choose(stats32::Text category) {
    Category(stats32::Take(category).c_str());
}
static stats32::Text& Group() { return *reinterpret_cast<stats32::Text*>(0x18f464c); }
static void __stdcall Build(U force) { Built(Group().c_str(),force!=0); }
static void __stdcall Highlight(U address) {
    for (U p=Word(0x18f4714);p<Word(0x18f4718);p+=4)
        if (Word(p)==address) { Focus(int((p-Word(0x18f4714))/4));return; }
    Check(false);
}
struct Original : objectivepanel::Original {
    Control buttons[5];
    U army=0,list[5]{};
    explicit Original(U i) : objectivepanel::Original(i) {
        stats32::Init(Group(),"");
        session[0x4c0/4]=i%7==3?U(-1):0;
        army=i%11==4?0:P(session);
        session[0x408/4]=P(&army);
        for (int k=0;k<5;++k) {
            buttons[k].data[0x50/4]=ids[k];
            buttons[k].data[0x54/4]=k!=0?7:1;
            list[k]=buttons[k].Address();
        }
        Word(0x18f4714)=P(list);
        Word(0x18f4718)=P(list+5);
        Byte(0x18f4588)=i%3==0;
        Byte(0x18f505c)=i%5==0;
        Word(0x18f4378)=0;
        for (auto& c:controls) c.Flag(0x9d)=1;
    }
    ~Original() {
        Word(0x18f4714)=Word(0x18f4718)=0;
        stats32::Take(Group());
    }
    void Allow() { Byte(0x18f505c)=0; }
    void Event(int action,int index,int button) {
        U event[16]{};
        event[6]=U(button);
        Check(frontend32::Dispatch(pc[action],controls[index],event,""));
    }
    void Dump() {
        objectivepanel::Original::Dump();
        U mask=controls[Zoom].Flag(0x9d),dirty=0;
        for (int j=0;j<4;++j) {
            mask=2*mask+controls[Button+j].Flag(0x9d);
            dirty=2*dirty+Byte(0x18f42c0+j);
        }
        for (int j=0;j<3;++j) mask=2*mask+controls[Row+j].Flag(0x9d);
        Flags(mask,dirty,int(Word(0x18f4378)),int(Word(0x18f437c)));
    }
};
} // namespace objectivedetail

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using namespace objectivedetail;
    objectivepanel::Prepare();
    frontend32::refresh=[](U p) { Refresh(Index(p),Byte(p+0x9d)); };
    HookJump(0xb1f590,reinterpret_cast<void*>(frontend32::Refresh));
    HookJump(0xbfa7c0,reinterpret_cast<void*>(HideResearch));
    HookJump(0xbfaeb0,reinterpret_cast<void*>(ShowResearch));
    HookJump(0xc008f0,reinterpret_cast<void*>(Choose));
    HookJump(0xbfb400,reinterpret_cast<void*>(Build));
    HookJump(0xaa3910,reinterpret_cast<void*>(Lookup));
    HookJump(0xc002f0,reinterpret_cast<void*>(Highlight));
    return Test<objectivedetail::Original>(argc,argv);
}