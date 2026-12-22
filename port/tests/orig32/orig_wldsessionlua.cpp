#include "blueprint.h"
#include "client32.h"
#include "../wldsessionlua_fixture.h"

namespace wldsessionlua {
using bvser32::Word;
struct Original {
    static inline Original* self;
    script32::State vm;
    U world[0x500/4]{},armies[2]{},sv[4]{},driver=P(sv),mv[16]{},manager=P(mv);
    U cv[12]{},data[maxClients][12]{},sets[maxClients][8]{},words[maxClients][2]{};
    Case q{};
    static U Index(U p) { return Word(p+0x20); }
    static U __thiscall Manager(U) { return P(&self->manager); }
    static U __thiscall Count(U) { return self->q.Count(); }
    static U __thiscall Client(U,U k) {
        Check(k<self->q.Count());
        return P(self->data[k]);
    }
    static U __thiscall Local(U) { return P(self->data[self->q.Local()]); }
    static int __thiscall GetSpeed(U) { return self->q.Speed(); }
    static void __thiscall SetSpeed(U,int value) { Speed(value); }
    static U __thiscall Sources(U p) { return P(self->sets[Index(p)]); }
    static bool __thiscall Active(U p) { return self->q.Active(Index(p)); }
    static float __thiscall Latency(U p) { return self->q.Latency(Index(p)); }
    static float __thiscall Quiet(U p) { return self->q.Quiet(Index(p)); }
    static void __thiscall SendTo(U p,U* bytes) {
        Send(Index(p),reinterpret_cast<const char*>(bytes[2]),bytes[3]-bytes[2]);
    }
    static void __thiscall EjectClient(U p) { Eject(Index(p)); }
    static void __thiscall Requesters(U p,U* out) {
        for (U j=0;j<self->q.Requesters(Index(p));++j) {
            Check(out[1]<out[2]);
            Word(out[1])=P(self->data[self->q.Sender(Index(p),j)]);
            out[1]+=4;
        }
    }
    Original() {
        self=this;
        auto address=[](auto fn){return P(reinterpret_cast<void*>(fn));};
        sv[3]=address(Manager);
        mv[6]=address(Count);mv[7]=address(Client);mv[9]=address(Local);
        mv[13]=address(SetSpeed);mv[15]=address(GetSpeed);
        cv[0]=address(Sources);cv[1]=address(Active);cv[2]=address(Latency);
        cv[3]=address(Quiet);cv[8]=address(SendTo);cv[10]=address(EjectClient);
        cv[11]=address(Requesters);
        for (U i=0;i<maxClients;++i) {
            data[i][0]=P(cv);
            data[i][8]=i;
            auto name=q.Name(i);
            Call(0x405770,{0,P(data[i]+1)},{P(name.c_str()),U(name.size())});
            sets[i][2]=P(words[i]);sets[i][3]=P(words[i]+2);
        }
        for (U a:{0x1066560,0x108d1d0,0x108d1e0,0x108d1f0,0x108d200,
                  0x108d210,0x108d220,0x108d3b0,0x108d3c0,0x108d780,0x108d790,
                  0x108d7a0,0x108d7b0,0x108d7c0,0x108d7d0,0x108d7e0,0x108d7f0,
                  0x108d800,0x108d810,0x108d830,0x108d840,0x108d860,0x108d870,0x108d890}) Call(a);
        for (U p=Word(0x1528298);p;p=Word(p+16))
            std::printf("%s %s %s\n",reinterpret_cast<char*>(Word(p+4)),reinterpret_cast<char*>(Word(p+8)),
                                     reinterpret_cast<char*>(Word(p+12)));
        Call(0x500e80,{0x1528294,0,0,0,0,P(vm.wrapper)});
        blueprint32::Run(vm,"result=type(GetSessionClients())");
        std::printf("%s\n",blueprint32::Result(vm).c_str());
        Word(0x18f0698)=P(&driver);
    }
    ~Original() {
        Word(0x18f0698)=Word(0x18ca63c)=Word(0x18ca630)=0;
        for (auto& c:data) Call(0x4034a0,{0,P(c+1)});
        self=nullptr;
    }
    void Test(Case t) {
        q=t;
        Word(0x18ca630)=q.Phase();
        Word(0x18ca63c)=q.Present()?P(world):0;
        world[0x408/4]=P(armies);
        world[0x4c0/4]=U(q.Focus());
        clients::Byte(P(world)+0x4bc)=q.Replay();
        clients::Byte(P(world)+0x4be)=q.Restricted();
        armies[0]=armies[1]=q.Army()?1:0;
        for (U i=0;i<q.Count();++i) {
            data[i][9]=q.Id(i);
            words[i][0]=q.Word(i,0);words[i][1]=q.Word(i,1);
        }
        blueprint32::Run(vm,q.Script());
        if (q.Launch()) {
            U launch=Word(0x18f069c);
            Check(launch!=0);
            U info=Word(launch+0x1c);
            Launch(Word(0x18ca630),clients::String(launch),(Word(info+0x4c)-Word(info+0x48))/32);
            Word(0x18f069c)=0;
            Call(0xa75020,{P(&launch)});
        }
        std::printf("%s\n",blueprint32::Result(vm).c_str());
    }
};
} // namespace wldsessionlua
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    clients::Init();
    return wldsessionlua::Run<wldsessionlua::Original>(argc,argv);
}
