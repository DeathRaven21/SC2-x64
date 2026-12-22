#include "bvser.h"
#include "console.h"
#include "vector_length.h"
#include "classic_locale.h"
#include "../sceneticks_fixture.h"

namespace sceneticks {
using bvser32::Word;
inline unsigned char& Byte(U addr) { return *reinterpret_cast<unsigned char*>(addr); }
template<class T> U Address(T f) { return P(reinterpret_cast<void*>(f)); }
inline void Change(U i,bool add) {
    using Modify=void(__stdcall*)(Hook);
    reinterpret_cast<Modify>(add?0xb27530:0xb275d0)(hooks[i]);
}
static std::int64_t __cdecl Ticks() { return Sample{step}.Time(); }
static void __thiscall Layer(U,float elapsed) { Update(elapsed); }
static bool __thiscall Receive(U* item,U* event) {
    for (U i=4;i<10;++i) Check(!event[i]);
    Check(!(event[13]&255) && event[14]==14);
    auto* xy=reinterpret_cast<std::int16_t*>(event+11);
    // Focus enter/exit never initializes the two raw sample words.
    bool focus=event[0]==2 || event[0]==4;
    return Handle(item[2],event[0],event[10],xy[0],xy[1],focus?0:xy[2],focus?0:xy[3],event[2],event[3]);
}
constexpr U active=0x18f2480;
void ProbeContainers() {
    U tree[3]{},pending[3]{};
    Call(0xb2d390,{0,0,0,0,P(tree)});
    pending[1]=Call(0xb2b680);
    for (U i=0;i<count;i+=2) {
        U value=Address(hooks[i]),result[2]{};
        Call(0xb29990,{P(tree)},{P(result),P(&value)});
        Check(result[1]==1 && Word(result[0]+12)==value);
        Call(0xb2b650,{0,P(&value)},{P(pending),pending[1]});
    }
    Check(tree[2]==pending[2]);
    U head=tree[1];
    Check(Call(0xb2b590,{P(tree)})==head);
    Check(Call(0xb2b5a0,{P(tree)})==head+4);
    Check(Call(0xb2d440,{P(tree)})==head+8);
    Check(Call(0xb2e390,{Word(head+4)})==Word(head+8));
    Check(Call(0xb2e3b0,{Word(head+4)})==Word(head));
    U node=Word(pending[1]);
    for (U i=0;i<count;++i) {
        U key=Address(hooks[i]),upper=0,tmp=0,pair[2]{};
        Call(0xb2b3a0,{P(&tmp),P(tree)},{P(&key)});
        Check(Call(0xb2d3c0,{P(tree),0,P(&key)})==tmp);
        Call(0xb2b3d0,{P(tree),0,0,0,P(pair)},{P(&key)});
        Check(pair[0]==tmp);
        if (i%2==0) {
            Check(tmp!=head && Word(tmp+12)==key);
            Check(Word(node+8)==key);
            node=Word(node);
        }
        upper=i%2==0?Address(hooks[i]):0;
        Check(Call(0xb2b610,{P(&upper),0,P(&key)})==i%2);
        std::printf(" %d.%d",int(pair[0]==pair[1]),int(pair[1]==head));
    }
    Check(node==pending[1]);
    Call(0xb2d2e0,{P(tree)});
    Check(!tree[2] && Word(head)==head && Word(head+4)==head && Word(head+8)==head);
    Call(0xb2b5b0,{P(tree)});
    Call(0xb2b6a0,{P(pending)});
    std::puts("");
}
struct Original {
    U vtable[6]{},controls[3][17]{},scene[10]{},layer=0,pair[2]{};
    Original() {
        console32::SetupCommands();
        Call(0x108ee10);
        auto* var=console32::FindCommand("joy_uiAnalogRepeatRate");
        Check(var);
        std::printf("%s [%s] %08x\n",var->name,var->help,Word(0x152b200));
        console32::ExecuteCommand("joy_uiAnalogRepeatRate -0.25");
        std::printf("configure %08x\n",Word(0x152b200));
        ProbeContainers();
        Word(0x152b200)=Bits(.3f);
        Word(0x18f2534)=Word(0x133d8a0);
        HookJump(0xb81330,reinterpret_cast<void*>(Ticks));
        Word(0x18f9c50)=1;
        Word(0x18f9c48)=Word(0x18f9c4c)=0;
        Word(0x18ca790)=1024;Word(0x18ca794)=0;
        Word(0x18ca78c)=Bits(1.f/1024);
        Call(0xb2d390,{0,0,0,0,active});
        Word(0x18f2490)=Call(0xb2b680);
        Word(0x18f249c)=Call(0xb2b680);
        vtable[2]=Address(Layer);
        vtable[5]=Address(Receive);
        for (U i=0;i<3;++i) {
            controls[i][0]=P(vtable);
            controls[i][1]=1;
            controls[i][2]=i;
            if (i<2) controls[i][16]=P(controls[i+1]);
        }
        pair[0]=P(scene);layer=P(controls);
        scene[2]=P(&layer);scene[3]=P(&layer+1);
        Word(0x18f2434)=P(pair);Word(0x18f2438)=P(pair+2);
    }
    void Status() {
        Show(Word(0x18f2534),Word(0x18f2538),Call(0xb28460)&255,Call(0xb11460)&255,
             Call(0xb11470)&255,Call(0xb11480)&255);
    }
    void Frame(Sample s) {
        State state=s.Data();
        Call(0xb284b0,{P(&state)});
        Check(!std::memcmp(reinterpret_cast<void*>(0x18f2540),&state,sizeof state));
        Word(0x18f252c)=s.Focus()?P(controls):0;
        Byte(P(scene)+0x25)=s.Active();
        Byte(0x18f2529)=s.Enabled();
        Byte(0x18f253d)=s.Left();
        Byte(0x18f253e)=s.Right();
        Byte(0x18f253c)=s.Navigation();
        Word(0x152b200)=s.Rate();
        if (s.i%4==1) Call(0xb28400);
        Word(0x18f2538)=s.Deadline();
        Call(0xb26500,{},{s.Elapsed()});
        Status();
        U event[15]{s.Type()};
        event[10]=s.Axis();
        std::memcpy(event+11,&state.left,4);
        std::memcpy(event+12,&state.rawLeft,4);
        event[14]=14;
        std::printf(" D%d",int(Call(0xb11c10,{0,P(controls)},{P(event)})&255));
        Status();
        U target=s.i%4==3?0:P(controls[s.i%4]);
        Call(0xb28320,{0,0,0,0,target});
        Check(Word(0x18f252c)==target);
        Word(0x18f252c)=0;
        if (s.i%12==3) {
            Call(0xb28420);
            Status();
        }
    }
    ~Original() {
        Word(0x18f2434)=Word(0x18f2438)=Word(0x18f252c)=0;
        Call(0xb2b6a0,{0x18f248c});
        Call(0xb2b6a0,{0x18f2498});
        Call(0xb25dd0,{active});
        Check(!Word(0x18f2484) && !Word(0x18f2490) && !Word(0x18f249c));
        Call(0x10bee20);
        Check(!console32::FindCommand("joy_uiAnalogRepeatRate"));
        console32::FinishCommands();
    }
};
} // namespace sceneticks
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    bvser32::Redirect();
    int result=sceneticks::Run<sceneticks::Original>(argc,argv);
    using namespace sceneticks;
    U full[3]{0,0,0x3fffffffu};
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
    vector32::expectedMessage="list<T> too long";
    Call(0xb2d5b0,{0,P(full)});
    Check(vector32::captured);
    std::puts(vector32::expectedMessage);
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
    vector32::expectedMessage="map/set<T> too long";
    vector32::captured=false;
    --full[2];
    Call(0xb2b3e0,{0,0,0,0,0,P(full)});
    Check(vector32::captured);
    std::puts(vector32::expectedMessage);
    return result;
}