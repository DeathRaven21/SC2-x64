#pragma once
#include "script_task.h"
#include "entity_category.h"
#include <string>

namespace aibrain32 {
using namespace blueprint32;

inline void Setup() {
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    taskcounts32::Prepare();
    bvser32::Redirect();
    reftest::Register();
    HookJump(0xf05a6b,reinterpret_cast<void*>(&_stricmp));
    for (U f:{0xb5ec70,0xb5edb0,0x1066240,0x10662a0,0x10662b0,0x106ca90,
              0x106cbd0,0x107fdf0,0x106ce60,0x106a3b0}) Call(f);
    rules32::RegisterRules();
    category32::RegisterCategory();
    Check(Lookup(0x153fab0)==0x18d56b8 && Word(0x18d56c0)==0xf8);
}
inline void Bind(U start,U end) { for (U i=start;i<end;i+=16) Call(i); }
inline void Describe() {
    for (U f=Word(0x152933c);f;f=Word(f+16))
        std::printf("%s [%s] [%s]\n",reinterpret_cast<const char*>(Word(f+4)),
                    reinterpret_cast<const char*>(Word(f+8)),reinterpret_cast<const char*>(Word(f+12)));
}
inline void Apply(script32::State& vm) {
    Call(0x500e80,{0x1529338,0,0,0,0,P(vm.wrapper)});
    Check(vm.Top()<=1);
    if (vm.Top()) Call(0x426690,{},{vm.Get(),1});
}

struct Brain {
    U data[0xf8/4]{};
    Brain() { Check(Call(0x62b6d0,{},{P(data)})==P(data)); }
    ~Brain() { Call(0x62bc00,{},{P(data)}); }
    Brain(const Brain&)=delete;
    void Attach(script32::State& vm,const char* name) { scripttask32::Attach(vm,P(data),name); }
    U& At(U offset) { return data[offset/4]; }
    const char* Text(U offset) { return reinterpret_cast<stats32::Text*>(&At(offset))->c_str(); }
};

struct Stats {
    U data[11]{};
    explicit Stats(Brain& owner) {
        Check(Call(0x80ae40,{},{P(data),P(&owner)})==P(data));
        Check(data[0]==0x137c858 && data[4]==P(&owner) && data[6] && data[9]);
    }
    ~Stats() {
        Call(0x8119a0,{0,0,0,0,P(data)+0x20});
        Call(0x80af00,{P(data)+0x14});
        Call(0x80aed0,{0,0,0,0,P(data)});
    }
    Stats(const Stats&)=delete;
    void AddBlueprint(const char* name,Blueprint& bp,float value) {
        U item=Call(0x64f9a0,{},{P(data),P(name),1});
        U map=item+0xa8,head=Word(map+4),result=0;
        U pair[]{P(&bp),0};
        std::memcpy(pair+1,&value,sizeof value);
        Call(0x826b20,{map,0,0,0,P(&result)},{head,P(pair)});
        Check(Word(result+12)==pair[0] && Word(result+16)==pair[1]);
    }
};

struct Option {
    U* vt;
    bool enabled=false;
    static bool* __thiscall Get(Option* self) { return &self->enabled; }
    Option() {
        static U methods[]{0,0,P(reinterpret_cast<void*>(Get))};
        vt=methods;
    }
};
struct Sim {
    U data[0xa10/4]{};
    Option option;
    U setting=P(&option);
    rules32::Rules rules{0x3c};
    Sim() {
        data[0x8cc/4]=P(&rules);
        data[0x9fc/4]=P(&setting);
        data[0xa00/4]=P(&setting)+4;
    }
};
struct Army {
    U data[0x200/4]{};
    U methods[80]{};
    U brain=0,sim=0,economy=0;
    static U __thiscall GetEconomy(Army* self) { return self->economy; }
    Stats stats;
    static U __thiscall GetBrain(Army* self) { return self->brain; }
    static U __thiscall GetSimulation(Army* self) { return self->sim; }
    static U __thiscall GetStats(Army* self) { return P(self->stats.data); }
    Army(Brain& owner,Sim& world) : brain(P(&owner)),sim(P(&world)),stats(owner) {
        methods[1]=P(reinterpret_cast<void*>(GetSimulation));
        methods[7]=P(reinterpret_cast<void*>(GetBrain));
        methods[9]=P(reinterpret_cast<void*>(GetEconomy));
        methods[21]=P(reinterpret_cast<void*>(GetStats));
        data[0]=P(methods);
        owner.At(0x34)=P(this);
        owner.At(0xcc)=sim;
    }
};
inline void PutCategory(script32::State& vm,rules32::Rules& rules,const char* name,
                        std::initializer_list<U> ordinals) {
    category32::Category c{};
    c.Init();
    c.helper=P(&rules);
    for (U i:ordinals) c.Add(i);
    U result[5]{};
    Check(Call(0x5cfae0,{0,P(vm.wrapper)},{P(result),P(&c)})==P(result));
    c.Reset();
    Set(vm.Get(),result,name);
    Release(result);
}
} // namespace aibrain32
