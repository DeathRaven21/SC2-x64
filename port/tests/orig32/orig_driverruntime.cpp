#include "client32.h"
#include "entity_catch.h"
#include "../driverruntime_fixture.h"

namespace driverruntime {
using clients::W;
using clients::Byte;
struct Original final : Script {
    static inline Original* self=nullptr;
    U driver=0,sim=0,made=0,profile[4]{};
    U methods[23]{},client[0x410/4]{};
    U appMethods[23]{},app=P(appMethods);
    U requestMethods[3]{},request=P(requestMethods);
    U streamMethods[1]{},stream=P(streamMethods);
    bool ran=false;
    static void __thiscall DeleteClient(U p,U flags) {
        Check(p==P(self->client) && flags==1 && !W(p+12));
        Call(0x4a4260,{0,0,0,0,p+4});
        ++self->clientsGone;
    }
    static void __thiscall DropReplay(U p,U flags) {
        Check(p==P(&self->stream) && flags==1);
        ++self->release;
    }
    static void __thiscall DropRequest(U p,U flags) {
        Check(p==P(&self->request) && flags==1);
        ++self->requests;
    }
    static void __thiscall SetEvent(U p,U event) {
        Check(p==P(self->client));
        if (!event) ++self->detached;
        else Check(event==901);
    }
    static void __thiscall Broadcast(U p,U message) {
        Check(p==P(self->client) && Byte(W(message))==1 && W(message+4)-W(message)==4);
        self->source=Byte(W(message)+3);
    }
    static void __thiscall Poll(U p) { Check(p==P(self->client)); }
    static U __thiscall Available(U p,U out) {
        Check(p==P(self->client));
        W(out)=self->Count();
        return out;
    }
    static bool __cdecl Option(const char* name,U count) {
        Check(!count);
        if (!std::strcmp(name,"/interlocked")) return self->Interlocked();
        Check(!std::strcmp(name,"/NUMA"));
        return false;
    }
    static void __cdecl Precision(U value,U mask) { Check(value==0x20000 && mask==0x30000); }
    static void __thiscall Name(const char* name) { Check(!std::strcmp(name,"Sim")); }
    static U __cdecl Profile() { return P(self->profile); }
    static U __cdecl Boot() {
        if (self->FailLaunch()) return 0;
        U s=self->sim=Call(0xefe00e,{},{0xb70});
        std::memset(reinterpret_cast<void*>(s),0,0xb70);
        return s;
    }
    static void __stdcall Destroy(U s) { Check(s==self->sim); }
    static U __stdcall CreateSignal(U attributes,U manual,U initial,U name) {
        Check(!attributes && !initial && !name && manual==self->events);
        return 901+self->events++;
    }
    static int __stdcall CloseSignal(U event) {
        Check(event==901+self->closed++);
        return 1;
    }
    static int __stdcall Signal(U event) { Check(event==901 || event==902);return 1; }
    static int __stdcall Reset(U event) { Check(event==902);return 1; }
    static bool __thiscall None(U) { return false; }
    // The original executable runs one thread at a time in this fixture.
    // Retain the actual scheduler and inject only the transitions at wait.
    static U __stdcall Sleep(U ms,U alertable) {
        Check(ms==100 && alertable==1 && !self->ran);
        self->RunWorker();
        return 0;
    }
    static U __stdcall LaunchThread(U worker,U proc,U instance) {
        Check(proc==(self->launched ? 0x869c20u:0x86bc30u));
        if (self->launched) Check(self->driver==instance);
        self->driver=instance;
        W(worker)=proc;
        W(worker+4)=instance;
        ++self->launched;
        return worker;
    }
    static void __thiscall Join(U worker) { Check(W(worker+4)==self->driver); }
    static void __stdcall Wait(U cond,U lock) {
        U d=self->driver;
        Check(cond==d+0x74 && W(lock)==d+0x30 && Byte(lock+4));
        if (self->Interlocked() || self->steps==self->Count()) Byte(d+0x70)=1;
        else W(d+0x98)=2;
    }
    static void __stdcall Publish(U lock) {
        U d=self->driver;
        Check(W(lock)==d+0x30 && Byte(lock+4));
        U frame=Call(0xefe00e,{},{0x258});
        std::memset(reinterpret_cast<void*>(frame),0,0x258);
        Check(Call(0x892150,{},{frame})==frame);
        W(frame)=self->made++;
        W(frame+4)=U(self->Focus());
        Call(0x86e6a0,{},{d+0x9c,frame});
    }
    static void __thiscall Step(U d,U lock) {
        Check(d==self->driver && W(d+0x98)==(self->Interlocked()?2u:3u));
        U p=P(self->client);
        Check(W(p+12) && W(p+12)==W(p+12+49*4) && !W(p+12+50*4));
        Check(W(d+0x20)++==++self->steps);
        if (!self->FailStep()) Publish(lock);
    }
    static const char* __thiscall What(U) { return "fixture"; }
    static void __cdecl Logging(const char* fmt,...) {
        char buf[512]{};
        va_list ap;
        va_start(ap,fmt);
        std::vsnprintf(buf,sizeof(buf),fmt,ap);
        va_end(ap);
        self->failure=buf;
    }
    static void Setup() {
        bvser32::Redirect();
        clients::Init();
        clients::ticks=7654321;
        HookJump(0x41f790,reinterpret_cast<void*>(Option));
        HookJump(0xf03fc8,reinterpret_cast<void*>(Precision));
        HookJump(0xb83ba0,reinterpret_cast<void*>(Name));
        HookJump(0x518ce0,reinterpret_cast<void*>(Profile));
        W(0x18ca4d0)=1;
        HookJump(0x873980,reinterpret_cast<void*>(Boot));
        HookJump(0x878010,reinterpret_cast<void*>(Destroy));
        HookJump(0x878260,reinterpret_cast<void*>(Destroy));
        HookJump(0x86fd70,reinterpret_cast<void*>(LaunchThread));
        HookJump(0xefd8b0,reinterpret_cast<void*>(Join));
        HookJump(0xefd710,reinterpret_cast<void*>(Join));
        HookJump(0x415490,reinterpret_cast<void*>(Wait));
        HookJump(0x86c3c0,reinterpret_cast<void*>(Publish));
        HookJump(0x86c110,reinterpret_cast<void*>(Step));
        HookJump(0xb7d2b0,reinterpret_cast<void*>(Logging));
        SetImport(0x10c5570,reinterpret_cast<void*>(CreateSignal));
        SetImport(0x10c55bc,reinterpret_cast<void*>(CloseSignal));
        SetImport(0x10c55b4,reinterpret_cast<void*>(Signal));
        SetImport(0x10c54c0,reinterpret_cast<void*>(Reset));
        SetImport(0x10c54f4,reinterpret_cast<void*>(Sleep));
    }
    void RunWorker() {
        ran=true;
        Call(0x86bc30,{0,driver});
        if (FailStep()) {
            // Microsoft exception unwinding cannot cross the host boundary.
            U errorMethods[]{0,P(reinterpret_cast<void*>(What))},error=P(errorMethods);
            U frame[20]{},bp=P(frame+18);
            W(bp-0x40)=P(&error);
            W(bp-0x3c)=driver;
            W(bp-0x2c)=driver+0x30;
            Check(entitycatch32::InvokeCatch(0x86c06f,bp)==0x86c0e7);
            Call(0x40f090,{0,bp-0x2c});
        }
    }
    void Take() {
        U frame=0;
        Check(Call(0x86a4f0,{0,driver},{P(&frame)})==P(&frame));
        Receive(W(frame),W(frame+4));
        Call(0x86e8f0,{P(&frame)});
    }
    void CheckOwners() {
        U base=0;
        Call(0x868e60,{0,P(&base)});
        Check(base==0x13807cc);
        base=0;
        Check(Call(0x868e70,{0,P(&base)},{0})==P(&base) && base==0x13807cc);
        U control[3]{0,2,1},owner[2]{1,P(control)};
        Call(0x86e470,{P(owner)});
        Check(!owner[0] && !owner[1] && control[1]==1);
        U result[8]{};
        Call(0x869730,{P(result)});
        Check(result[7]==15);
        if (trial%2) {
            result[2]=Call(0xefe00e,{},{32});
            result[6]=21;
            result[7]=31;
        }
        Call(0x869740,{0,0,0,0,P(result)});
        Check(result[7]==15 && !result[6] && !Byte(P(result)+8));

        U empty=0;
        for (U fn:{0x86e4f0u,0x86e570u,0x86e5b0u,0x86e610u}) Call(fn,{P(&empty)});
        U send=Call(0xefe00e,{},{8});
        Call(0x7f0970,{send,P(client)});
        Call(0x86e5b0,{P(&send)});
        U decoder=Call(0xefe00e,{},{0x1c});
        Call(0x7ee400,{decoder,0,P(&empty)},{0,0,0});
        Call(0x86e610,{P(&decoder)});
        U session=sim=Call(0xefe00e,{},{0xb70});
        Call(0x86e4f0,{P(&session)});
        sim=0;
        U recording=P(&stream);
        Call(0x86e570,{P(&recording)});
        Check(release==1);
        release=0;
    }
    void Run() {
        self=this;
        client[0]=P(methods);
        Call(0x4a4220,{0,0,P(client)+4});
        methods[0]=P(reinterpret_cast<void*>(DeleteClient));
        methods[17]=P(reinterpret_cast<void*>(Broadcast));
        methods[18]=P(reinterpret_cast<void*>(Poll));
        methods[19]=P(reinterpret_cast<void*>(SetEvent));
        methods[21]=P(reinterpret_cast<void*>(Available));
        streamMethods[0]=P(reinterpret_cast<void*>(DropReplay));
        requestMethods[2]=P(reinterpret_cast<void*>(DropRequest));
        appMethods[19]=appMethods[22]=P(reinterpret_cast<void*>(None));
        W(0x157841c)=P(&app);
        CheckOwners();
        U launchInfo[0xb4/4]{},control[]{0,1,1},launch[]{P(launchInfo),P(control)};
        launchInfo[0x68/4]=U(Focus());
        Byte(0x155cb8a)=trial==0;
        Byte(0x1526a1e)=trial && Interlocked();
        U owner=Call(0x86e220,{},{P(client),Replay()?P(&stream):0,P(launch),Source()});
        Check(owner==driver && W(driver)==0x13808a4 && ran==Interlocked());
        Check(W(driver+0x24)==1 && W(driver+0x1c)==~0u && W(driver+0x3c)==1);
        Check(W(driver+0x40)==clients::ticks && W(driver+0xc8)==U(Focus()));
        Check(Byte(driver+0xc0)==Interlocked() && W(driver+0xbc)==902);
        Call(0x869c10,{0,driver});
        Check(CallF(0x86a650,{0,driver})==0.);
        if (!ran) RunWorker();
        Check(control[1]==1 && !W(driver+0x10) && !W(driver+0x14));
        for (U i=0;i<Frames();++i) {
            if (i && Interlocked()) {
                W(driver+0x98)=2;
                Call(0x86a120,{0,driver});
            }
            Take();
        }
        if (Interlocked() && !FailLaunch()) W(driver+0x98)=4;
        Call(0x8699f0,{0,driver});
        Call(0x8699f0,{0,driver});
        Check(!W(driver+4) && !W(driver+0x6c) && !W(driver+0x38));
        U phase=W(driver+0x98);
        if (!FailLaunch()) Take();
        Check(!W(driver+0xb8));
        Call(0x86c830,{0,driver},{P(&request)});
        Call(0x869690,{0,driver},{1});
        W(0x157841c)=0;
        Finish(phase);
    }
};
} // namespace driverruntime
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    driverruntime::Original::Setup();
    return driverruntime::Cases<driverruntime::Original>(argc,argv);
}
