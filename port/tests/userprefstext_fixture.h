#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace prefstext {
using U=std::uint32_t;
inline void Check(bool ok,int source=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"preference text check failed at %d\n",source);std::abort(); }
}
struct Capture {
    std::string text;
    unsigned calls=0;
    void OnMessage(int category,const std::string& piece) {
        ++calls;
        text+=piece;
        std::printf("%d.%u.",category,unsigned(piece.size()));
        for (unsigned char c:piece) std::printf("%02x",c);
        std::putchar(' ');
    }
};
inline std::string Input(unsigned n) {
    auto suffix=std::to_string(n);
    auto number=std::to_string(int(1271*n)-72647);
    std::string nested="{}";
    for (unsigned i=0;i<n%8;++i) nested="{a="+nested+"}";
    switch (n%9) {
    case 0:return "nil";
    case 1:return n%2?"true":"false";
    case 2:return number+"/64";
    case 3:return "'a long string with spaces "+suffix+" and symbols %%'";
    case 4:return "{"+nested+",[10]="+number+",['4 name']='\\n\\t\\r\\\\'}";
    case 5:return "{['a b']=1,['a-b']=false,['% pct']='x'}";
    case 6:return "{level="+number+",dark=false,colour='0x00102030',x={},y=true}";
    case 7:return "{current=1,profiles={{Name='A"+suffix+"',options={display_eta=true}}}}";
    default:return "{[17]='bid',[0]='nil',u="+nested+",['']='empty',s='a\\\'bc\"def'}";
    }
}
template<class T> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):128;
    T test;
    for (U i=0;i<count;++i) {
        std::printf("%u ",i);
        Capture output;
        test.Print(output,Input(i));
        std::printf("%u %u\n",output.calls,U(output.text.size()));
    }
    return 0;
}
} // namespace prefstext
