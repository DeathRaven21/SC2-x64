#include "script_state.h"
#include "statvalues.h"
#include "../uilanguage_fixture.h"
namespace languagetest {
using script32::U;
static U& Word(U p) { return *reinterpret_cast<U*>(p); }
static auto& language=*reinterpret_cast<stats32::Text*>(0x18f250c);
static void Bind(script32::State& vm,U ctor,U list) {
    U prior=Word(list),def=Call(ctor);
    Require(def==Word(list) && Word(def+16)==prior && !Word(def+24));
    std::printf("%s %s\n",reinterpret_cast<const char*>(Word(def+4)),
                reinterpret_cast<const char*>(Word(def+12)));
    Call(Word(Word(def)),{0,def},{P(vm.wrapper)});
}
struct Original {
    script32::State vm;
    Original() {
        stats32::Init(language,"US");
        Set(0,0,true);
        for (U f:{0x108eef0,0x108ef00,0x108ef10,0x108ef20}) Bind(vm,f,0x1528288);
        for (U f:{0x1080070,0x1080360,0x1080370}) Bind(vm,f,0x152933c);
    }
    ~Original() { stats32::Take(language); }
    void Show() {
        stats32::Text copy{};
        Require(Call(0xb25960,{0,0,0,0,P(&copy)})==P(&copy));
        Print(int(Word(0x18f2500)),int(Word(0x18f2504)),(Word(0x18f2508)&255)!=0,stats32::Take(copy));
    }
    void Set(int sub,int track,bool wrap) {
        Call(0xb258d0,{U(sub)});
        Call(0xb258e0,{U(track)});
        Call(0xb258f0,{U(wrap)});
    }
    void Run(const char* text) {
        if (!vm.Run(text,"@lang") && !vm.Top()) return;
        std::fprintf(stderr,"UI script: %s\n",
                     reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        std::abort();
    }
    void Direct() {
        auto L=vm.Get(),p=P(vm.wrapper);
        Call(0xecf870,{},{L,P("-41.75")});
        for (U f:{0xb28bf0,0xb28cb0,0xb28d90,0xb28e30}) Require(!Call(f,{p,p}));
        Require(Call(0x892e70,{p})==1 && vm.Top()==2 && !Word(Word(L+0x20)-4));
        Require(!Call(0x8979f0) && !Call(0x897a70));
        Call(0x426690,{},{L,2});
        Show();
    }
    void User() {
        script32::State user;
        Bind(user,0x108b5b0,0x1528298);
        auto def=Word(0x1528288);
        Call(Word(Word(def)),{0,def},{P(user.wrapper)});
        Require(!user.Run("assert(IsXbox()==false and HasLocalizedVO==nil) UISetLanguageId('fr')","@user"));
        Require(Call(0xa4df40,{P(user.wrapper)})==1 && user.Top()==1);
        Call(0x426690,{},{user.Get(),1});
        Show();
    }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return languagetest::Run<languagetest::Original>(argc,argv);
}
