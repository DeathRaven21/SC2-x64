#include "frontend_scene.h"
#include "../optionsdropdown_fixture.h"

namespace optionsdropdown {
using frontend32::Word;
using stats32::Text;
constexpr U self=0x18f6d10;
static U adapter,methods[8];
static U __cdecl View() { return P(&adapter); }
static int __fastcall Width(U p,U,U index) { Check(p==P(&adapter) && !index);return trial.Width(); }
static int __fastcall Height(U p,U,U index) { Check(p==P(&adapter) && !index);return trial.Height(); }
struct Original {
    frontend32::Scene main,advanced;
    frontend32::Control controls[Count];
    U records[2][52]{},font[10]{};
    static void Prepare() {
        frontend32::Prepare();
        methods[6]=P(reinterpret_cast<void*>(Width));
        methods[7]=P(reinterpret_cast<void*>(Height));
        adapter=P(methods);
        HookJump(0x4332a0,reinterpret_cast<void*>(View));
    }
    Original() {
        Check(Call(0xc5e2a0)==self);
        main.Reset(true,true);
        advanced.Reset(true,true);
        Word(0x151dc34)=trial.Height();
        font[5]=floats::Bits(trial.Font());
        font[9]=floats::Bits(trial.Leading());
        Word(self)=main.Address();
        Word(self+0x14)=advanced.Address();
        Word(self+0x34)=controls[List].Address();
        Word(self+0x2c)=controls[Group].Address();
        for (int j=0;j<Count;++j) {
            auto& c=controls[j];
            c.Init(names[j]);
            (j==Advanced?advanced:main).Add(c);
            c.data[3]=trial.Right(j);
            c.data[5]=trial.Bottom(j);
            if (j==List || j==Scroll) {
                c.data[2]=4;
                c.data[3]=4+(j==List?152:202);
                c.data[4]=10;
                c.data[5]=j==List?32:155;
                c.data[47]=P(font);
                Call(0xb1ced0,{0,0,P("stale")},{c.Address()});
                c.data[52]=3;
                c.data[54]=7;
            }
        }
        Word(self+0x20)=P(records);
        Word(self+0x24)=Word(self+0x28)=P(records+2);
        for (int j=0;j<2;++j) {
            U p=P(records[j]);
            Call(0xc5e1a0,{},{p});
            Word(p+0x60)=controls[Normal+j].Address();
            for (int n=0;n<trial.Choices(j);++n) {
                U choice[16]{};
                stats32::Init(*reinterpret_cast<Text*>(choice),Item(j,n).c_str());
                stats32::Init(*reinterpret_cast<Text*>(choice+7),"");
                Call(0xc661c0,{0,P(choice),0,0,0,p+0xbc});
                Call(0xc61530,{},{P(choice)});
            }
        }
    }
    ~Original() {
        for (int j:{List,Scroll}) Call(0x40f410,{0,0,0,0,P(controls[j].data+48)});
        for (auto& record:records) Call(0xc61390,{},{P(record)});
        Word(self+0x20)=Word(self+0x24)=Word(self+0x28)=0;
        Call(0xc5e350);
    }
    int Id(U p) {
        for (int j=0;j<Count;++j) if (p==controls[j].Address()) return j;
        Check(!p);
        return -1;
    }
    void Press(const char* label,int key) {
        U event[15]{};
        event[6]=key;
        Check(frontend32::Dispatch(0xc64f60,controls[Group],event,label));
    }
    void Dump() {
        State(Id(Word(self+0x34)),Id(controls[Group].data[20]));
        for (int j:{List,Scroll}) {
            auto* p=controls[j].data;
            Box(p[2],p[4],p[3],p[5],controls[j].Flag(0x78),p[20],p[52],p[54]);
            for (U text=p[49];text!=p[50];text+=28) std::printf(" %s",reinterpret_cast<Text*>(text)->c_str());
        }
    }
};
} // namespace optionsdropdown
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return optionsdropdown::Run<optionsdropdown::Original>(argc,argv);
}
