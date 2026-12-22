#include "maui_control.h"
#include "../mauikey_fixture.h"

namespace mauikey {
using namespace maui32;
struct Original : State {
    static inline Original* active;
    Trace trace;
    U methods[3]{},app=P(methods),config[12]{},windows[3][0x98/4]{},foreground=0;
    static U __thiscall Configuration(void*) { return P(active->config); }
    static U __stdcall Foreground() { return active->foreground; }
    static short __stdcall KeyState(int key) { return active->trace.Read(key); }
    Original() {
        active=this;
        Word(0x18f3238)=P(&app);
        methods[2]=P(reinterpret_cast<void*>(Configuration));
        SetImport(0x10c58a0,reinterpret_cast<void*>(Foreground));
        SetImport(0x10c589c,reinterpret_cast<void*>(KeyState));
        for (U i=0;i<3;++i) { windows[i][1]=2*i+1;windows[i][2]=2*i+2; }
        for (U fn:{0x1086be0,0x1086bf0,0x1086c00}) {
            U entry=Call(fn);
            Call(Slot(entry,0),{0,entry},{P(vm.wrapper)});
        }
    }
    ~Original() {
        Word(0x18f3238)=Word(0x18ec0c0)=Word(0x18c98a8)=0;
        Byte(0x1526a1d)=1;
        active=nullptr;
    }
    void Describe(std::vector<std::string>& names) {
        U t=bvser32::Lookup(0x15692c0);
        Check(t==0x18ec0c8 && Call(Slot(t,8),{0,t})==t && Word(t+8)==4);
        std::printf("%s %s",reinterpret_cast<const char*>(Call(Slot(t,3),{0,t})),
                    reinterpret_cast<const char*>(Word(t+0x64)));
        for (U p=Word(t+0x6c);p!=Word(t+0x70);p+=8) {
            names.emplace_back(reinterpret_cast<const char*>(Word(p+4)));
            std::printf(" %d=%s",int(Word(p)),names.back().c_str());
        }
        std::puts("");
        U code=306;
        for (U p:{P(&code),0u}) {
            U ref[2]{};
            Check(Call(0x98e360,{},{P(ref),p})==P(ref) && ref[1]==t && ref[0]==p);
        }
        U temporary[0x78/4]{};
        Call(0x41f430,{},{P(temporary)});
        temporary[0]=Word(t);
        Check(Call(0x9a5a50,{0,P(temporary)},{0})==P(temporary));
    }
    void Configure(const Sample& t) {
        config[10]=P(windows);
        config[11]=P(windows+t.count);
        foreground=t.foreground;
        Word(0x18ec0c0)=t.keyboard?P(this)+4:0;
        Byte(0x1526a1d)=t.blocking;
        Word(0x18c98a8)=t.text;
    }
    void Direct(int k) {
        unsigned char translated=9;
        int vk=int(Call(0xcd4170,{},{U(k),P(&translated)}));
        int code=int(Call(0xcd3d60,{},{U(k)}));
        int activeFlag=Call(0x9a57c0)&255,down=Call(0x9a5820,{},{U(k)})&255;
        std::printf("%d %d %d %d %d %d",k,vk,translated,code,activeFlag,down);
    }
};
} // namespace mauikey
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    maui32::Prepare();
    Call(0x1086bc0);
    Call(0xb661b0);
    int rc=mauikey::Run<mauikey::Original>(argc,argv);
    Call(0x10b9980);
    maui32::Finish();
    return rc;
}
