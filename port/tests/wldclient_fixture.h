#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace wldclient {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
constexpr auto script=R"LUA(
result=""
function LOC(text)
    if text ~= "<LOC Engine0002>%s disconnected." then error(text) end
    return prefix..": %s left"
end
function import(path)
    return { NoteGameSpeedChanged=function(index,speed)
        result=result..path.."("..index..","..speed..")"
    end }
end
)LUA";
inline void Payload(U id,const char* bytes,U size) {
    std::printf(" p%x:",id);
    for (U i=0;i<size;++i) std::printf("%02x",static_cast<unsigned char>(bytes[i]));
}
inline void Printed(U,const char* s) { std::printf(" d[%s]",s); }

struct Trial {
    U i;
    bool Active() const { return i&1; }
    bool Worker() const { return i&2; }
    bool UseBase() const { return i%11==0; }
    U Index() const { return (i*17)%29; }
    int Speed() const { return int(i%21)-10; }
    U Id() const { return i*0xb19873u; }
    std::string Name() const {
        static constexpr U sizes[]={0,1,15,16,29,97};
        return std::string(sizes[(i/4)%6],char('a'+i%26));
    }
    std::string Bytes() const { return std::string("a\0b\xFF",4).substr(0,i%5); }
};

template<class Backend> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    Backend world;
    for (U i=0;i<n;++i) {
        Trial trial{i};
        world.Begin(trial.Active());
        std::printf("%u",i);
        world.Post(trial);
        std::printf(" |");
        world.Drain(!trial.Active());
        std::printf(" [%s]\n",world.Result().c_str());
    }
    return 0;
}
} // namespace wldclient
