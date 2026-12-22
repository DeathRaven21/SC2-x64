#include "maui_control.h"
#include "../wldui_fixture.h"

namespace wldui {
using bvser32::Slot;
using bvser32::Word;

struct Request {
    U data[5]{},record[12]{};
};
static Request requests[24];
static U count;
extern "C" __attribute__((used)) U* __cdecl ProviderRequest(U* out,const char* name,U type) {
    CheckUI(!std::strcmp(reinterpret_cast<const char*>(Call(Slot(type,3),{0,type})),"SBatchTextureData"));
    CheckUI(count<24);
    auto& entry=requests[count++];
    entry={};
    entry.data[0]=P(entry.record);
    entry.record[8]=1;
    out[0]=Requested(name)?P(entry.data):0;
    out[1]=0;
    return out;
}
static __attribute__((naked)) void RequestView() {
    asm volatile("pushl 8(%esp); pushl 8(%esp); pushl %esi; call _ProviderRequest; addl $12,%esp; ret");
}

// The script Destroy method calls the deleting slot on both the checked
// object and the current owner. Observe the calls without freeing storage
// through an alias until the callback has returned.
static U deletion,attempts;
static U __thiscall ObserveDelete(U self,U flags) {
    CheckUI(flags==1 && (!deletion || deletion==self));
    deletion=self;
    ++attempts;
    return self;
}
static void ReleaseOwner() {
    CheckUI(deletion && attempts<=2);
    Call(0xa692c0,{},{deletion});
    Call(0xbbc8a0,{},{deletion});
    deletion=attempts=0;
}
struct Original : maui32::State {
    U Current() { return Word(0x18ca62c); }
    Original() {
        Call(Slot(0x18cde58,0),{0,0x18cde58},{P(vm.wrapper)});
        for (U form=Word(0x1528298);form;form=Word(form+16)) {
            auto text=[&](U i) { return reinterpret_cast<const char*>(Word(form+i)); };
            Form(text(4),text(8),text(12));
        }
        Bind();
        CheckUI(!Current());
        Run("first=InternalCreateWldUIProvider({}) second=InternalCreateWldUIProvider({}) "
            "assert(IsDestroyed(first)) assert(not IsDestroyed(second))");
        U scriptBase=Current()+4;
        Word(0x18ca62c)=0;
        Call(Slot(scriptBase,2),{0,scriptBase},{1u});
        Run("assert(IsDestroyed(second))");
        HookJump(0x4d8710,reinterpret_cast<void*>(RequestView));
        HookJump(0xa69290,reinterpret_cast<void*>(ObserveDelete));
    }
    void Script(const char* source) {
        Run(source);
        if (deletion) {
            CheckUI(Current() && Current()!=deletion && attempts==1);
            ReleaseOwner();
        }
    }
    void Destroy() {
        U p=Current();
        Run("moho.WldUIProvider_methods.Destroy(active)");
        CheckUI(!Current() && deletion==p && attempts==2);
        ReleaseOwner();
        Run("moho.WldUIProvider_methods.Destroy(active)");
        CheckUI(!Current() && !deletion);
    }
    void Exercise(U j) {
        U p=Current(),ref[2]{};
        CheckUI(p && Word(p)==0x139bea4 && Word(p+4)==0x139bee0);
        CheckUI(Call(0xa690a0,{0,p+4})==0x18eff98);
        CheckUI(Call(0xa690c0,{0,p+4},{P(ref)})==P(ref) && ref[0]==p && ref[1]==0x18eff98);
        CheckUI(Word(ref[1]+8)==0x48);
        int top=vm.Top();
        stats32::Text name{};
        stats32::Init(name,j%3?"campaign":"a very long skirmish map");
        U data[7];
        std::memcpy(data,&name,sizeof data);
        Call(Slot(p,1),{0,p},{data[0],data[1],data[2],data[3],data[4],data[5],data[6]});
        Call(Slot(p,2),{0,p},{floats::Bits(.25f)});
        Status(Call(Slot(p,3),{0,p})&255);
        Call(Slot(p,4),{0,p});
        Call(Slot(p,5),{0,p},{floats::Bits(-.125f)});
        Call(Slot(p,6),{0,p});

        count=0;
        auto ready=[&] { Status(Call(Slot(p,8),{0,p})&255); };
        ready();
        Call(Slot(p,7),{0,p});
        ready();
        if (j%3==0) Call(Slot(p,7),{0,p});
        CheckUI(Word(p+0x40)-Word(p+0x3c)==count*8);
        for (U k=0;k<count;++k) {
            auto& r=requests[k];
            if (k%3==0) r.record[0x2c/4]=1;
            if (k%3==1) r.data[3]=1;
            if (k%3==2) { r.data[1]=1;r.record[8]=0; }
            ready();
        }
        Call(Slot(p,9),{0,p},{j&1});
        for (U slot:{12u,13u,10u,11u}) Call(Slot(p,slot),{0,p});
        CheckUI(vm.Top()==top);
    }
};

void Setup() {
    taskcounts32::Prepare();
    bvser32::Redirect();
    stats32::PrepareValues(true);
    for (U fn:{0xb5ec70u,0xb5edb0u,0x1066240u,0x10662a0u,0x10662b0u}) Call(fn);
    Call(0x44d660);
    for (U fn:{0x108ca20u,0x108ca40u,0x108ca60u,0x108ca70u,0x108ca80u}) Call(fn);
    Call(0xb5d550);
    Call(0xb661b0);
}
} // namespace wldui

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    wldui::Setup();
    int status=wldui::Run<wldui::Original>(argc,argv);
    for (auto fn:{0x10bdad0u,0x109bca0u,0x109bc40u,0x109bbb0u}) Call(fn);
    return status;
}
