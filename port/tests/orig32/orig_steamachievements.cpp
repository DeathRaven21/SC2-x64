#include "steam_profile.h"
#include "script_state.h"
#include "../steamachievements_fixture.h"

namespace steamachievements {
using profile32::B;
using profile32::Word;
using profile32::Func;
constexpr U base=0x1521aa8,head=0x1528298;
static unsigned char initial[47*400];
struct Host {
    static bool HasStats() { return trial.Stats(); }
    static bool HasUser() { return trial.User(); }
    static bool LoggedOn() { return trial.LoggedOn(); }
    static U App() { return trial.App(); }
    static Id UserId() { return trial.UserId(); }
    static Id Request(Id id) { return steamachievements::Request(id); }
    static void Watch(U event,U size,Id pending,bool active) {
        steamachievements::Watch(event,size,pending,active);
    }
    static bool __thiscall Get(U,const char* key,bool* value) { return Earned(key,*value); }
    static const char* __thiscall Attribute(U,const char* key,const char* field) { return Text(key,field); }
    static bool __thiscall Unlock(U,const char* key) { return Set(key); }
    static bool __thiscall Write(U) { return Store(); }
    static void Prepare() {
        using Service=profile32::Services<Host>;
        Service::Prepare();
        Service::callbacks[6]=Func(Get);
        Service::callbacks[7]=Func(Unlock);
        Service::callbacks[10]=Func(Write);
        Service::callbacks[12]=Func(Attribute);
        std::memcpy(initial,reinterpret_cast<void*>(base),sizeof(initial));
        Word(head)=0;
        // The CRT calls these entries in registry order. Each tail-jumps
        // to its existing b03ec0, b03f40 or b04020 registration body.
        for (U f:{0x108ed10,0x108ed20,0x108ed30}) Call(f);
    }
};
static const char* Field(U p) { return reinterpret_cast<const char*>(Word(p)); }
struct Original {
    script32::State vm;
    U owner[0x70/4]{},provider[0x660/4]{};
    U self=P(owner),received=self+0x20,stored=self+0x40,achieved=self+0x54;
    Original() {
        std::memcpy(reinterpret_cast<void*>(base),initial,sizeof(initial));
        B(0x18f2340)=trial.Enabled();
        Word(0x18f207c)=P(provider);
        Word(P(provider)+0x658)=trial.Owner()?self:0;
        Check(Call(0xb05fa0,{},{self})==self);
        Check(Word(self+0x10)==base && Word(self+0x14)==47);
        U demo[5]{},earned[5]{},result[8]{0x13a4e14,0,1101};
        Check(Call(0xb0c060,{self,P(demo)})==P(demo));
        Check(Call(0xb0c110,{self,P(earned)})==P(earned));
        Call(0xb0cfb0,{0,0,0,0,P(demo),self});
        Call(0xb0cff0,{0,0,0,0,P(earned),self});
        for (U n:{28,29}) {
            Id token=trial.Token(n);
            Call(0xb0bf70,{0,0,0,0,P(result)},{U(token),U(token>>32),self});
        }
        Call(0xb0bfc0,{P(result)});
        Call(0xb0c150,{P(earned)});
        Call(0xb0c0a0,{P(demo)});
    }
    ~Original() {
        if (trial.i&1) Check(Call(0xb06080,{0,self},{0})==self);
        else Call(0xb060a0,{0,self});
        Word(0x18f207c)=0;
    }
    void Forms() {
        for (U p=Word(head);p;p=Word(p+16)) Form(Field(p+4),Field(p+8),Field(p+12));
    }
    bool RequestAgain() { return Call(0xb06120,{},{self})&255; }
    Id Pending() { return profile32::Wide(received+0x10); }
    bool Ready() { return B(self+0x18); }
    void Receive(Event& e) { profile32::Deliver(received,P(&e)); }
    void Receive(Event& e,Id token) { profile32::Deliver(received,P(&e),true,token); }
    void Stored(Event& e) {
        if (trial.i&1) {
            profile32::Deliver(stored,P(&e),true,17);
            profile32::Deliver(achieved,P(&e));
        } else {
            profile32::Deliver(stored,P(&e));
            profile32::Deliver(achieved,P(&e),true,17);
        }
    }
    void Apply() {
        Call(0xb04090,{trial.Key(),P(provider)});
        U L=vm.Get();
        Check(!vm.Run(("argument="+trial.Argument()).c_str()));
        Call(0x46f8c0,{},{L,P("argument")});
        Check(vm.Top()==1);
        Check(!Call(Word(0x18f2398),{},{L}));
        Check(!Call(Word(0x18f23bc),{},{L}));
        Check(!Call(Word(0x18f23e0),{},{L}));
        Call(0x426690,{},{L,1});
        Check(!vm.Top());
    }
    void Show() {
        std::printf(" %u.%llx",Ready(),(unsigned long long)Pending());
        for (U n=0;n<47;++n) {
            U p=base+n*400;
            Check(Word(p)==n);
            Row(n,Field(p+4),B(p+0x188),reinterpret_cast<const char*>(p+8),
                reinterpret_cast<const char*>(p+0x88));
        }
    }
};
} // namespace steamachievements
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    steamachievements::Host::Prepare();
    return steamachievements::Run<steamachievements::Original>(argc,argv);
}
