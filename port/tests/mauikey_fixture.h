#pragma once
#include "maui_host.h"
#include <vector>

namespace mauikey {
using mauitest::Check;
using mauitest::U;
struct Sample {
    U index,foreground,count;
    bool keyboard,blocking,text;
    int key;
    short state;
    explicit Sample(U i):index(i) {
        U r=i*1664525u+1013904223u;
        r^=r>>17;
        count=(r>>10)%4;
        foreground=1+(r>>7)%8;
        keyboard=(r&128)!=0;
        blocking=(r&16)!=0;
        text=(r&32)!=0;
        state=short(r>>15);
        key=i<600?int(i)-32:static_cast<int>(r);
    }
    std::string Lua(const std::string& name) const {
        std::string k=std::to_string(int(index%480)-31);
        switch (index%9) {
        case 0:k="'"+k+"'";break;
        case 1:k+=".875";break;
        case 2:k="false";break;
        case 3:k="nil";break;
        case 4:k="1e35";break;
        case 5:k="-2147483648";break;
        case 6:k="'bad'";break;
        case 7:k="0/0";break;
        }
        return "result=tostring(IsKeyDown('"+name+"'))..':'..KeycodeMSWToMaui("+k+
               ")..':'..KeycodeMauiToMSW("+k+")";
    }
};
struct Trace {
    int calls=0,last=0;
    short state=0;
    short Read(int vk) { ++calls;last=vk;return state; }
};
template<class Host> int Run(int argc,char** argv) {
    U count=argc>1?std::atoi(argv[1]):1024;
    Host host;
    std::vector<std::string> names;
    host.Describe(names);
    Check(names.size()==103);
    names.emplace_back("Shift");
    names.emplace_back("control");
    for (U i=0;i<count;++i) {
        Sample t(i);
        auto& trace=host.trace;
        trace={0,0,t.state};
        host.Configure(t);
        host.Direct(t.key);
        host.Run(t.Lua(names[i%names.size()]).c_str());
        std::printf(" %s %d %d\n",host.Result().c_str(),trace.calls,trace.last);
    }
    return 0;
}
} // namespace mauikey
