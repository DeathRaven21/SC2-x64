#pragma once
#include "../include/gpg/Controller.h"
#include "float_fixture.h"
#include <string>

namespace joymapper {
using U=std::uint32_t;
using State=gpg::ial::Controller::CONTROLLER_STATE;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"joymapper %d\n",line);std::abort(); }
}
inline void Print(const State& state) { floats::Print(state); }
inline void Randomize(floats::Random& r,State& s) {
    for (auto& v:s.buttons) v=r.Next()&1;
    for (auto* a:{&s.left,&s.right,&s.rawLeft,&s.rawRight}) {
        a->x=std::int16_t(r.Next());
        a->y=std::int16_t(r.Next());
    }
    for (auto* t:{&s.leftTrigger,&s.rightTrigger,&s.rawLeftTrigger,&s.rawRightTrigger})
        t->value=std::uint8_t(r.Next());
    s.leftMotor.speed=std::uint16_t(r.Next());
    s.rightMotor.speed=std::uint16_t(r.Next());
    s.vibrationPending=r.Next()&1;
    s.connected=r.Next()&1;
}
struct Trial {
    int type,button,stick,trigger;
    float time;
    State saved{},current{};
};
inline std::string Script(U i,floats::Random& r) {
    auto id=[](int code) { return "Key for control "+std::to_string(code); };
    std::string text="local ns,bs={},{}\n";
    for (int j=0;j<24;++j) {
        char hex[5];
        std::snprintf(hex,sizeof hex,"%02x",j);
        text+="ns['"+std::string(hex)+"']='"+id(j)+"'\n";
        if ((i+j)%7==0) continue;
        int to=j<14?r.Next()%14:j<16?14+r.Next()%2:16+r.Next()%2;
        if (i%4==1) to=j;
        if ((i+j)%13==0) to=2;
        if ((i+j)%11==0) to=36;
        auto source=id(j);
        if (j&1) source[0]='k';
        text+="bs['"+source+"']={remapTo='"+id(to)+"'}\n";
    }
    text+="ns['20']='out' ns['FF']='ignored' bs.missing={remapTo='invalid'}\n";
    text+="function import(path) if path=='/lua/keymap/joyNames.lua' then ";
    text+=i%19==0?"return false ":"return {joyNames=ns} ";
    text+="end assert(path=='/lua/keymap/defaultJoyMap.lua') ";
    text+=i%17==0?"return nil end":"return {JoystickButtonMap=bs} end";
    return text;
}
template<class Table> void CheckBindings(U i) {
    Table table;
    floats::Random r{0x9a2590+i};
    for (unsigned j=0;j<40;++j) {
        U key=j%5?r.Next()%22:r.Next()|0x80000000u;
        table.Insert(key,int(r.Next()));
    }
    while (table.Size()>3) {
        unsigned count=table.Size();
        unsigned first=r.Next()%count;
        unsigned last=first+1+r.Next()%(count-first);
        table.Erase(first,last);
    }
    table.Erase(0,0);
    table.Erase(0,table.Size());
}
template<class Host> int Run(int argc,char** argv) {
    unsigned n=argc>1?std::atoi(argv[1]):512;
    floats::Random r{0x9a1080};
    for (U i=0;i<n;++i) {
        std::printf("trial %u\n",i);
        CheckBindings<typename Host::Table>(i);
        Host host(Script(i,r));
        for (int code=-1;code<=32;++code) host.Describe(code);
        for (int j=0;j<32;++j) {
            Trial t{};
            t.type=j<14?1+int(r.Next()%4):j<16?5:j<18?6:int(r.Next()%10);
            t.button=j<14?j:int(r.Next()%18)-2;
            t.stick=j<18?j&1:int(r.Next()%5)-2;
            t.trigger=j<18?j&1:int(r.Next()%5)-2;
            t.time=r.Value();
            Randomize(r,t.saved);
            Randomize(r,t.current);
            host.Remap(t);
        }
    }
    return 0;
}
} // namespace joymapper
