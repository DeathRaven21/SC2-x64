#include "joystick_host.h"
#include "script_state.h"
#include "../joystick_fixture.h"

namespace joysticktest {
using bvser32::Word;
using bvser32::Slot;
static unsigned char& Byte(U address) { return *reinterpret_cast<unsigned char*>(address); }

struct OriginalEvent {
    int type,button,stick,trigger;
    State* live;
    State state;
    float time;
};
static_assert(sizeof(OriginalEvent)==0x40);
static void Report(OriginalEvent* e) {
    auto code=int(Call(0x9a1810,{0,P(e)}));
    Event(e->type,code,e->type>=9?e->time:0,e->state,*e->live);
}

static U user;
static U __cdecl User() { return user; }
static U __stdcall Thread() { return 1; }
static U __cdecl Gamepad(const char* key,U) {
    Check(!std::strcmp(key,"/usegamepad"));
    return 1;
}
static void __cdecl Log(...) {}
static U __thiscall Base(U* object) { return P(object); }
static void __thiscall InitTimer(U* timer) { timer[6]=0; }
static U __thiscall Start(U* timer,int time,int once) {
    timer[6]=1;
    Timer(int(timer[3]),time,once!=0);
    return 1;
}
static void __thiscall Handle(void*,OriginalEvent* event) { Report(event); }

struct Original {
    joystick32::Device device;
    U table[2]{0,P(reinterpret_cast<void*>(Handle))},listener=P(table);
    script32::State vm;
    U mapper=0,stick=0,all=0;
    State& Last() { return *reinterpret_cast<State*>(0x18f2540); }
    Original(bool remap,bool suppress) {
        user=P(vm.wrapper);
        Last()={};
        Byte(0x18ca541)=suppress;
        Word(0x15296f4)=Bits(suppress?313.75f:330.0f);
        Word(0x1529708)=Bits(suppress?257.125f:600.0f);
        stick=Call(0x9a31b0);
        Check(stick && Word(stick)==0x13906c4 && Call(0x9a31b0)==stick);
        Check(Call(0x9a3130,{0,stick})==0x133e114);
        all=Word(stick+0x3c);
        Check(Word(all)==0x13906b4);
        Word(stick+0x64)=Word(stick+0x68)=0;
        for (U i=0;i<3;++i) {
            U timer=Word(stick+0x28+4*i);
            Check(Word(timer+8)==stick && Word(timer+12)==(i+1)%3);
            Check((Call(0x9a30f0,{0,timer})&255)==(i==2));
            Check(Call(0x9a3100,{0,timer})==0x1500d04);
        }
        for (U entry=Word(0x1528298);entry;entry=Word(entry+16))
            Call(Slot(entry,0),{0,entry},{P(vm.wrapper)});
        Run(mapping);
        if (remap) {
            Call(0x10869a0);
            Call(0x10869d0);
            Check(Call(0x9a1080,{},{P(&mapper)})==P(&mapper));
            Word(stick+0x44)=P(&mapper);
        }
    }
    ~Original() {
        if (mapper) {
            Call(0x9a10d0,{0,P(&mapper)},{0});
            Call(0x10b9800);
            Call(0x10b97e0);
        }
        for (U i=0;i<3;++i) Call(0x9a3110,{0,Word(stick+0x28+4*i)},{1});
        Call(0x10b9930);
        Word(0x18ebfe4)=0;
        user=0;
    }
    void Insertions(floats::Random& r) {
        U vector[4]{};
        Call(0x9a4c00,{P(vector)});
        State s[16]{};
        for (int i=0;i<16;++i) {
            joymapper::Randomize(r,s[i]);
            OriginalEvent e{1,i%14,0,0,s+i,s[i],0};
            unsigned at=i%3==0?i:r.Next()%(i+1);
            Call(0x9a5050,{},{P(vector),vector[1]+at*64,P(&e)});
            std::printf("%u ",(vector[3]-vector[1])/64);
            for (U p=vector[1];p!=vector[2];p+=64) {
                auto& item=*reinterpret_cast<OriginalEvent*>(p);
                std::printf("%d.%u.%d ",item.button,unsigned(item.live-s),int(item.live->left.x));
            }
        }
        Call(0x9a4c10,{0,0,0,0,P(vector)});
        Check(!vector[1] && !vector[2] && !vector[3]);
        std::puts("");
    }
    void Run(const char* text) {
        int n=vm.Top();
        if (vm.Run(text) || n!=vm.Top()) {
            std::fprintf(stderr,"script %s failed, %s\n",text,
                reinterpret_cast<char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
            std::abort();
        }
    }
    void Load(const Frame& frame,U n) {
        device.changed=frame.changes;
        device.Count(n);
        for (U i=0;i<n;++i) {
            device.pads[i].current=frame.current[i];
            device.pads[i].previous=frame.previous[i];
        }
    }
    void Listen(bool active) { Word(stick+0x34)=active?P(&listener):0; }
    void Read() {
        U c=Call(0x9a3530,{},{stick});
        Print(*reinterpret_cast<State*>(c+4));
        Print(*reinterpret_cast<State*>(c+0x2c));
        for (U k=0;k<=14;++k) {
            auto down=Call(0x9a4640,{k})&255;
            auto released=Call(0x9a4690,{k})&255;
            std::printf("%u%u",down,released);
        }
        for (U k=2;k<=5;++k) {
            auto down=Call(0x9a3c30,{0,0,0,0,stick},{k})&255;
            auto up=Call(0x9a3c80,{0,0,0,0,stick},{k})&255;
            std::printf("%u%u",down,up);
        }
        auto active=Call(0x9a3360,{0,all})&255;
        std::printf(" %u ",active);
        Call(0x9a3390,{0,all});
        std::puts("");
    }
    void Select(U index) { Call(0x9a3480,{index,stick}); }
    void Update(float dt) { Call(0x9a3930,{stick},{Bits(dt)}); }
    void Tick(int id) {
        U event[6]{};
        event[5]=id;
        Call(Word(0x1529728+20*id),{0,stick},{P(event)});
    }
    void Dispatch() { Call(0x9a4420,{},{stick}); }
    void Flush() { Call(0x9a4370,{0,0,0,0,stick}); }
    void Queue(int type,int index,State& s,float time) {
        OriginalEvent e{type,index,index,index,&s,s,time};
        Call(0x9a41c0,{0,stick},{P(&e)});
    }
    void Dump() {
        auto f=[&](U off){return floats::FromBits(Word(stick+off));};
        Status(int(Word(stick+0x6c)),int(Word(all+0x60)),int(Word(stick+0x4c)),int(Word(stick+0x54)),
               Byte(stick+0x40),Byte(stick+0x90),f(0x58),f(0x5c),f(0x60),f(0x64),f(0x68),
               device.polls,device.refreshes);
        U first=Word(stick+0x74),end=Word(stick+0x78);
        std::printf("%u ",(end-first)/64);
        for (;first!=end;first+=64) Report(reinterpret_cast<OriginalEvent*>(first));
        Print(Last());
        for (U i=0;i<(device.context[4]-device.context[3])/4;++i) Print(device.pads[i].current);
        std::puts("");
    }
    void Ratios(float l,float r) { Call(0x9a3b40,{0,0,0,0,stick,0,0,Bits(l),0,Bits(r)}); }
    void Raw(U l,U r,float time) { Call(0x9a39f0,{l,r},{stick,Bits(time)}); }
    void Timed(float l,float r,float time) {
        Call(0x9a3a60,{0,0,stick,0,0,0,0,Bits(l),0,Bits(r)},{Bits(time)});
    }
    void Stop() { Call(0x9a3b90,{stick}); }
};
static void Prepare() {
    bvser32::Redirect();
    SetImport(0x10c5588,reinterpret_cast<void*>(Thread));
    HookJump(0x41f790,reinterpret_cast<void*>(Gamepad));
    HookJump(0xcc6540,reinterpret_cast<void*>(Base));
    HookJump(0xcc9100,reinterpret_cast<void*>(Base));
    HookJump(0xd13e90,reinterpret_cast<void*>(Base));
    U timerBase[7]{0x12edf58};
    Check(Call(0x9a3070,{0,P(timerBase)},{0})==P(timerBase));
    HookJump(0xd143e0,reinterpret_cast<void*>(InitTimer));
    HookJump(0xd14450,reinterpret_cast<void*>(Base));
    HookJump(0xd14550,reinterpret_cast<void*>(Start));
    HookJump(0xb7d210,reinterpret_cast<void*>(Log));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(Log));
    HookJump(0xac1100,reinterpret_cast<void*>(User));
    HookJump(0xf05a6b,reinterpret_cast<void*>(&_stricmp));
    Call(0x1086b90);
    for (U fn=0x1086b30;fn<=0x1086b80;fn+=16) Call(fn);
}
} // namespace joysticktest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    joysticktest::Prepare();
    return joysticktest::Run<joysticktest::Original>(argc,argv);
}
