#pragma once
#include "float_fixture.h"
#include <string>
#include <cstring>

namespace simworld {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(U x) { std::printf("%x,",x); }
inline void Name(const char* s) { std::printf("[%s]",s); }
inline void Raw(const void* data,U count) {
    auto* p=static_cast<const char*>(data);
    for (U j=0;j<count;++j) { U x;std::memcpy(&x,p+j*4,4);Show(x); }
}
struct Input {
    U type,source,mask,id,army,live,command,slot,flags;
    bool cheats,blocked,lookup,repeat,clear;
    std::string message;
    explicit Input(U i) {
        floats::Random r{0x87be00u+i};
        type=i%5==4 ? 0x12:10+i%5;
        flags=r.Next();source=i%9?r.Next()%4:255;
        mask=r.Next()&15;id=i%8?17+U((i/8)%2):21;
        army=i%6?r.Next()%2:2;
        blocked=i%11==0;cheats=i%4!=3;lookup=i%13;
        repeat=i%3==0;clear=i%2;
        command=((i%4?(source&255):6)<<24)|(r.Next()&0xffffff);
        slot=i%6==0?command-1:command;live=i%3==1;
        message.assign(3,'\0');
        message[0]=char(type);
        auto word=[&](U x){ message.append(reinterpret_cast<const char*>(&x),4); };
        const char* name=(i%3)?"UNITS\\UEF\\thing.BP":"A/B";
        if (type==10) {
            message+=char(army);message.append(name);message+='\0';
            word(r.Next());word(r.Next());
            float heading=float(int(r.Next()%32000)-16000)*.001f;
            word(i%13?floats::Bits(heading):0x7f800003);
        } else if (type==11) {
            message.append(name);message+='\0';
            for (U j=0;j<3;++j) word(j==1 && i%3==0 ? 0x7f800123:r.Next());
        } else if (type==0x12) {
            word(command);word(army);message+=char(i%3);
            word(r.Next());word(r.Next());message+=char(clear);
        } else {
            word(id);
            if (type==13) for (U j=0;j<7;++j) word(j==4 && i%7==0?0x7f801134:r.Next());
        }
        message[1]=char(message.size());
    }
};
template<class Engine> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<count;++i) {
        Input x(i);
        Engine e(x);
        e.Fire();
        if (x.repeat) e.Fire();
        e.Report();
        std::putchar('\n');
    }
    return 0;
}
} // namespace simworld
