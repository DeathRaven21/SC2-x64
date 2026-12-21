#pragma once
#include "weapon_script.h"
#include "entity_category.h"
#include "unit_runtime.h"
#include "height_map.h"
#include "../attackdriver_fixture.h"
#include <cstdarg>

namespace attackdriver {
using bvser32::Word;
using floats::Bits;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static int __cdecl Format(char* dest,size_t count,const char* fmt,va_list args) {
    return _vsnprintf(dest,count,fmt,args);
}
struct Rules {
    U methods[51]{},vt=P(methods),category=0;
    category32::Category direct{};
    static U __thiscall Lookup(void* self,const char* name) {
        if (!std::strcmp(name,"DIRECTFIRE")) return Word(P(self)+4);
        Check(!std::strcmp(name,"ENGINEER"));return P(self)+4;
    }
    Rules() { direct.Init();direct.Add(0);category=P(&direct);methods[50]=P(reinterpret_cast<void*>(Lookup)); }
    ~Rules() { direct.Reset(); }
};
struct Army {
    U methods[41]{},reconMethods[20]{},recon=P(reconMethods);
    U vt=P(methods),unused=0,index=0,brain[0xf4/4]{},engineer=0;
    scripttask32::Stage stage;
    static U __thiscall GetBrain(U* self) { return P(self+3); }
    static U __thiscall GetRecon(U* self) { return P(self-1); }
    static U __thiscall FindBlip(U*,U) { return 0; }
    static U __thiscall Collect(U* self,U out,U) {
        Word(out)=Word(out+4)=out;
        Word(out+8)=Word(out+20)=out+24;
        Word(out+12)=out+28;Word(out+16)=out+40;
        Word(out+24)=self[3+0xf4/4];return out;
    }
    Army() {
        methods[7]=P(reinterpret_cast<void*>(GetBrain));
        methods[8]=P(reinterpret_cast<void*>(GetRecon));
        methods[40]=P(reinterpret_cast<void*>(Collect));
        reconMethods[19]=P(reinterpret_cast<void*>(FindBlip));
        Word(P(brain)+0xe4)=P(stage.data);
    }
};
struct Notice {
    U vt,prev,next;
    static void __thiscall Event(Notice*,U event) { std::printf("E%u",event); }
    void Add(U head) {
        static U method=P(reinterpret_cast<void*>(Event));vt=P(&method);
        prev=next=head;Word(head)=Word(head+4)=P(&prev);
    }
};
struct Pulse {
    U task[6]{},count=0;
    static U __thiscall Execute(Pulse* self) { ++self->count;return 1; }
    Pulse() {
        static U methods[2]{0x408130,P(reinterpret_cast<void*>(Execute))};
        Call(0x4080f0,{0,0,0,0,P(task),0});task[0]=P(methods);
    }
    ~Pulse() { Call(0x408150,{0,P(task)}); }
};
struct Original : weaponvm::Script {
    Rules rules;
    Army army;
    terrain32::Map heights{16,16};
    U map[0x1578/4]{P(&heights)},sim[0xb70/4]{},body[0x900/4]{},bp[0x3c0/4]{};
    unit32::Unit owner,victim,engineer;
    unit32::Entity plain;
    U u=owner.Obj(),v=victim.Obj(),e=engineer.Obj(),blip[0x780/4]{0x136715c},b=P(blip);
    U records[13]{},queue[11]{},cmd[0x170/4]{},links[4]{P(cmd)+4,0,P(cmd)+4,0},a,t;
    Notice observer;
    Pulse pulse;
    explicit Original(const char* code=setup) : Script(code) {
        HookJump(0xf21edc,reinterpret_cast<void*>(Format));
        Call(0x1097ec0);
        std::fill_n(heights.Data(),17*17,512);
        Word(P(map)+0x1534)=1;Word(P(sim)+0x8d0)=P(map);Word(P(sim)+0x8cc)=P(&rules.vt);
        Word(u+0x1b0)=P(&army.vt);Word(u+0x1ac)=P(sim);Word(u+0x75c)=P(queue);
        army.engineer=engineer.Entity();Word(u+0x19c)=P(body);
        Word(u+0x198)=0x81000001;Word(v+0x198)=0x82000002;
        Word(plain.Obj()+0x190)=0x82000003;Word(b+0x190)=0x82000004;
        Word(P(body)+0xb4)=Bits(1);Word(v+0x1b4)=Bits(1);
        Word(P(body)+0x25c)=Bits(5);Word(P(body)+0x250)=Bits(4);
        Word(u+0xb0)=Word(u+0xb8)=Bits(2);Word(b+0x75c)=P(records);
        Word(e+0xb0)=Bits(2);Word(e+0xb8)=Bits(6);
        Call(0xb7f3f0,{P(sim)+0x58});
        a=Call(0x6934c0,{},{u});t=a+0x68;Word(u+0x848)=a;
        Check(Word(a+0x40)==u && Byte(a+0xac) && Word(a+0x48));
        U thread=Word(a+0x48)-8;
        Check(Word(thread+12)==P(army.stage.data) && Byte(Word(thread+16)+20));
        Check(taskcounts32::Count(0x69acd0)==1);
        observer.Add(a+4);
        Call(0x408e30,{0,0,0,0,P(pulse.task),a+0x54},{0});
        Word(P(bp)+0x84)=6;Word(P(bp)+0xc8)=Bits(180);
        Word(P(bp)+0xd0)=Bits(3);Word(P(bp)+0xa0)=2;
        Call(0x5aa410,{0,0,0,0,P(bp)+0x288});
        Word(a+0x90)=P(&w);Word(a+0x94)=P(&w+1);
        Word(w+0x44)=P(sim);Word(w+0x48)=P(bp);Word(w+0x50)=a;
        Word(w+0x54)=u;Word(w+0x7c)=127;Word(w+0x98)=~0u;
        Word(w+0xc8)=Bits(1);Word(w+0xcc)=Bits(25);Word(w+0xd0)=Bits(4);
        Call(0x7e5fc0,{w+0x170});
    }
    void Prepare(const Sample& s) {
        for (U x:{plain.Obj(),victim.Entity(),b}) {
            Word(x+0x98)=Bits(1);Word(x+0x14c)=1;Word(x+0x194)=P(body);Word(x+0x1a4)=P(sim);
            std::memcpy(reinterpret_cast<void*>(x+0xa8),&s.target,12);
            Byte(x+0x185)=0;
        }
        Word(v+0x318)=s.Bit(29)?1u<<28:0;
        Call(0x664000,{e+0x78c,s.Bit(28)?victim.Entity():0});
        Byte(e+0x18d)=s.Bit(27);Byte(e+0x1a9)=s.Bit(26);
        Call(0x630860,{b+0x2cc,0,0,0,s.kind==4?v:0});
        records[1]=s.armyFlags;
        Word(u+0x758)=s.Bit(16)?u:0;Word(u+0x318)=s.Attack()?8:0;
        Word(u+0x740)=s.n%3;
        std::memcpy(reinterpret_cast<void*>(u+0x7a4),&s.guard,12);
        std::memcpy(reinterpret_cast<void*>(u+0x7e4),&s.escort,12);
        Call(0x630860,{u+0x79c,0,0,0,s.Bit(14)?e:0});
        Call(0x630860,{u+0x7dc,0,0,0,s.Bit(15)?e:0});
        Byte(P(body)+0x2d6)=s.Bit(12);Byte(P(body)+0x2da)=s.Bit(13);
        Byte(P(body)+0x22b)=s.Bit(17);Byte(P(body)+0x22a)=s.Bit(18);
        U targets[]{0,plain.Obj(),0,victim.Entity(),b,b,0};
        Word(t)=s.kind==0?0:s.kind==2?2:1;
        Call(0x664000,{t+4,targets[s.kind]});
        std::memcpy(reinterpret_cast<void*>(t+12),&s.target,12);
        Word(P(cmd)+0x98)=s.order;Word(P(cmd)+0x124)=1;
        Call(0x664000,{P(cmd)+0x128,s.Bit(20)?b:plain.Obj()});
        queue[4]=P(links);queue[5]=P(links)+8*s.queue;
        Byte(w+0x10c)=s.Track();Word(w+0xa0)=s.n%4;Byte(w+0x10f)=s.Bit(19);
        Word(w+0x5c)=0;Call(0x664000,{w+0x60,0});
        Word(a+0x50)=s.retry;Call(0x692fb0,{0,a});
        Byte(plain.Obj()+0x185)=s.Bit(21);
        Call(0x692fd0,{0,a},{U(s.n%23!=0)});
        Print(Call(0x694420,{0,a},{victim.Entity()})&255);
        Print(Call(0x694420,{0,a},{b})&255);
        Print((Call(0x695bb0,{0,a},{t})&255)+2*(Call(0x6959e0,{0,a},{t})&255));
        Print(Call(0x692880,{0,u},{2})&255);
        Print(*reinterpret_cast<Point*>(Call(0x6928c0,{u})));
        Point point{};
        Call(0x6928f0,{P(&point),u});Print(point);
        Print(Call(0x692930,{0,b}));Print(Call(0x692940,{0,b}));
        Print(CallSSE(0x692960,{w+0xa4}));
        Call(0x692970,{P(&point),w+0xa4});Print(point);
    }
    void Tick() {
        army.stage.Tick();
        Print(Word(a+0x88));Print(Word(a+0x50));Print(Word(w+0x5c));
        Print(Word(w+0xa0));Print(pulse.count);
        Events();
    }
    void Digest() {
        U words[4]{};
        Call(0xb7fcd0,{0,0,0,0,P(sim)+0x58,P(words)});
        for (U word:words) Print(word);
        for (U link:{b+0x2cc,u+0x79c,u+0x7dc}) Call(0x630860,{link,0,0,0,0});
        for (U link:{e+0x78c,u+0x794,w+0x60,P(cmd)+0x128}) Call(0x664000,{link,0});
        Call(0x5a7c20,{P(bp)+0x288});Call(0x7e5fd0,{0,0,0,0,w+0x170});
        Word(a+0x90)=Word(a+0x94)=0;Word(u+0x848)=0;
        Call(0x692840,{P(&observer.prev)});
        Call(0x6937a0,{0,a},{1});army.stage.Tick();
        Check(!pulse.task[3] && !taskcounts32::Count(0x69acd0));
    }
    static void Finish() { Check(!taskcounts32::Count(0x409980) && !taskcounts32::Count(0x409ab0)); }
};
} // namespace attackdriver
