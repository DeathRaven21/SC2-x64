#pragma once
#include "sound_mixer.h"
#include "../sound_fixture.h"

namespace soundtest {
struct Event : Data {
    Category* categories=nullptr;
    U callback=0;
    void Complete(unsigned type) {
        if (callback) Check(!Call(callback,{},{P(this),type,0,0,callbackId}));
        if (type==4) callback=0;
    }
    static U __stdcall State(Event* e,U* result) { *result=e->state; return 0; }
    static U __stdcall CategoryOf(Event* e,Category** out) {
        if (!e) return 1;
        *out=e->categories+e->CategoryIndex();
        return 0;
    }
    static U __stdcall Read(Event* e,const char* name,void* out,U alt) {
        Check(!alt);
        return !e->Property(name,out);
    }
    static U __stdcall ReadByIndex(Event* e,U key,void* out,U alt) {
        Check(!alt);
        if (key==11) return !e->Priority(*static_cast<float*>(out));
        Check(!key);
        *static_cast<const char**>(out)=e->NameProperty();
        return 0;
    }
    static U __stdcall Count(Event*,U* n) { *n=3; return 0; }
    static U __stdcall ByName(Event* e,const char* key,U* out) {
        int i=e->Find(key);
        *out=100+10*e->id+i;
        return i<0;
    }
    static U __stdcall ByIndex(Event* e,int key,U* out) {
        int i=e->Find(key);
        *out=100+10*e->id+i;
        return i<0;
    }
    static U __stdcall Set(U param,float v) { Param(int(param)-100,v); return 0; }
    static U __stdcall Reset(U param) { std::printf(" reset%u",param-100); return 0; }
    static U __stdcall SetCallback(Event* e,U fn,U tag) {
        Check(fn==0x511f80);
        e->callback=fn;
        e->SetCallbackId(tag);
        return 0;
    }
    static U __stdcall Start(Event* e) { e->Play(); return 0; }
    // 0xdf5890 passes a full word through, then 0xdf0f4d reads the low byte.
    static U __stdcall Stop(Event* e,unsigned char immediate) { e->Halt(immediate!=0); return 0; }
    static U __stdcall SetPoint(Event* e,Point* p,U v,U orientation) {
        Check(!v && !orientation);
        e->point=*p;
        return 0;
    }
    static U __stdcall GetPoint(Event* e,Point* p,Point* v,U orientation) {
        Check(!orientation);
        *p=e->point;
        *v={};
        return 0;
    }
    static U __stdcall Describe(Event* e,U index,const char** out,U* info) {
        Check(!index);
        for (int i=0;i<13;++i) Check(!info[i]);
        *out=e->Name();
        return 0;
    }
};
struct EventSystem : System {
    Event events[6];
    EventSystem() {
        for (int i=0;i<6;++i) {
            events[i].id=i;
            events[i].categories=categories;
        }
        slots[2]=Method(Update);
        slots[7]=Method(GetLow);
        slots[19]=Method(GetEvent);
    }
    static U __stdcall GetEvent(EventSystem* self,const char* path,U flags,Event** out) {
        int index;
        int result=GetStatus(path,flags,index);
        *out=self->events+index;
        return result;
    }
    static U __stdcall Update(EventSystem*) { Frame(); return 0; }
    static U __stdcall GetLow(EventSystem*,U* out) { *out=25; return 0; }
    static U __stdcall GetMaster(U low,U* out) { Check(low==25); *out=27; return 0; }
    static U __stdcall GetCount(U master,int* out) { Check(master==27); *out=Channels(); return 0; }
    static U __cdecl Option(const char* name,int) { return !std::strcmp(name,"/profileaudio") && profile; }
    static int64_t __cdecl Ticks() { static int n=0; return ++n; }
};
inline void InitEvents(EventSystem& sys) {
    Init(sys);
    stats32::PrepareValues(true);
    Call(0x411580,{123,0,0x18cb2e8});
    Word(0x18ca78c)=Bits(0.125f);
    Word(0x18ca790)=8;
    HookJump(0xb81330,reinterpret_cast<void*>(EventSystem::Ticks));
    HookJump(0x41f790,reinterpret_cast<void*>(EventSystem::Option));
    HookJump(0xe21030,reinterpret_cast<void*>(Profile));
    HookJump(0xe2af97,reinterpret_cast<void*>(EventSystem::GetMaster));
    HookJump(0xe2c08e,reinterpret_cast<void*>(EventSystem::GetCount));
    HookJump(0xefff41,reinterpret_cast<void*>(Chance));
    HookJump(0xdf4d20,reinterpret_cast<void*>(Event::State));
    HookJump(0xdf49a0,reinterpret_cast<void*>(Event::CategoryOf));
    HookJump(0xdf4880,reinterpret_cast<void*>(Event::Read));
    HookJump(0xdf48b0,reinterpret_cast<void*>(Event::ReadByIndex));
    HookJump(0xdf4850,reinterpret_cast<void*>(Event::Count));
    HookJump(0xdf47f0,reinterpret_cast<void*>(Event::ByName));
    HookJump(0xdf4820,reinterpret_cast<void*>(Event::ByIndex));
    HookJump(0xdf8740,reinterpret_cast<void*>(Event::Set));
    HookJump(0xdf88c0,reinterpret_cast<void*>(Event::Reset));
    HookJump(0xdf49d0,reinterpret_cast<void*>(Event::SetCallback));
    HookJump(0xdf4790,reinterpret_cast<void*>(Event::Start));
    HookJump(0xdf47c0,reinterpret_cast<void*>(Event::Stop));
    HookJump(0xdf4b90,reinterpret_cast<void*>(Event::SetPoint));
    HookJump(0xdf4bc0,reinterpret_cast<void*>(Event::GetPoint));
    HookJump(0xdf4730,reinterpret_cast<void*>(Event::Describe));
}
} // namespace soundtest
