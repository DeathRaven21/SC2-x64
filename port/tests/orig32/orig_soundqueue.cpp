#include "sound_events.h"
#include "sti_sound.h"
#include "../soundqueue_fixture.h"

namespace soundtest {
constexpr U user=0x18f0c20;
static U list[4],slots[21],*camera=slots,view[0x160/4];
static U __cdecl CameraList() { return P(list); }
static const char* __thiscall Name(U) { return "WorldCamera"; }
static U __thiscall View(U) { return P(view); }
static void __thiscall Viewport(U,float* origin,float* size) {
    origin[0]=origin[1]=0;size[0]=size[1]=2;
}
static float* __thiscall Project(U,float* dst,float* p) {
    dst[0]=1+p[0];dst[1]=1-p[1];return dst;
}
static float __thiscall Distance(U) { return 31.f+attempt; }
static U __stdcall Listener(EventSystem*,U n,const void* p,const void* v,const void* f,const void* u) {
    Check(!n);
    ListenerData(p,v,f,u);
    return 0;
}
static void Flag(U addr,bool value) { *reinterpret_cast<unsigned char*>(addr)=value; }

struct Original {
    EventSystem system;
    Original() {
        InitEvents(system);
        system.slots[34]=Method(Listener);
        HookJump(0x9c12a0,reinterpret_cast<void*>(CameraList));
        slots[1]=Method(Name);slots[2]=Method(View);slots[4]=Method(Viewport);
        slots[5]=Method(Project);slots[20]=Method(Distance);
        static U entry=P(&camera);
        list[1]=P(&entry);
        Point p{2,7,9};
        std::memcpy(view+4,&p,12);
        view[0x130/4]=Bits(3.f);
        view[0x13c/4]=Bits(1.f);
        view[0x144/4]=Bits(2.f);
    }
    ~Original() { Finish(); }
    void Begin(int lod) {
        Call(0x108dbe0);
        list[2]=list[1]+(attempt%3?4:0);
        Word(manager)=attempt%13?P(&system):0;
        Word(manager+0x118)=U(lod);
        Flag(0x18ca4ce,attempt&2);
        Flag(0x1527723,false);
        Flag(0x1526abb,false);
        Flag(0x18ca4cd,false);
        Flag(0x18ca64d,attempt&4);
        Flag(0x15205b6,!(attempt&8));
        Word(0x1526570)=Bits(attempt%7*.5f);
        for (auto& e:system.events) e.state=1;
        for (U i=0;i<20;++i) {
            Lock(true);
            Queue(i%4);
        }
    }
    void Lock(bool on) {
        Call(on?0xa9d840:0xa9d850);
        Check(bool(Word(user+0x70)&255)==on);
    }
    void Queue(U count) {
        std::vector<sounds::Request> raw(count);
        for (U i=0;i<count;++i) {
            auto v=Input(i);
            auto& r=raw[i];
            Call(0x781220,{0,0,P(v.name),0,P(&r)});
            r.kind=v.kind;
            std::memcpy(r.position,&v.point,sizeof v.point);
            r.extra=Bits(v.value);
        }
        sounds::Queue q{0,raw.data(),raw.data()+count,raw.data()+count};
        Call(0xa9e1b0,{0,user},{P(&q)});
        for (auto& r:raw) r.Destroy();
    }
    void Process(float t) { Call(0xa9e310,{},{user,Bits(t)});Trace(); }
    void Update(float t) {
        Call(0xa9e7c0,{0,user},{Bits(t)});
        Check(Word(Word(0x18f9588)+0x24)==Word(user+0x64));
        Check(Word(Word(0x18f958c)+0x24)==(Word(user+12)-Word(user+8))/60);
        Trace();
    }
    void Trace() {
        auto& q=*reinterpret_cast<sounds::Queue*>(user+4);
        std::printf(" <%u/%u/%d:",Word(user+0x6c),U(q.end-q.begin),int(Word(user+0x64)));
        for (auto* p=q.begin;p!=q.end;++p) std::putchar(p->flag35?'1':'0');
        std::putchar('>');
    }
    void End() { Call(0x10be600); }
};
} // namespace soundtest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return soundtest::RunQueue<soundtest::Original>(argc,argv);
}
