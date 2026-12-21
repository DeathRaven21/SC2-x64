#pragma once
#include "float_fixture.h"
#include <string>

namespace shaderparse {

struct Input {
    std::string bytes;
    unsigned buffered,position,calls=0;
    unsigned Read(char* out,unsigned count) {
        if (count!=1) std::abort();
        ++calls;
        if (position==bytes.size()) return 0;
        *out=bytes[position++];
        return 1;
    }
};

inline void Output(const std::string& s,unsigned used,const Input& input) {
    std::printf("%u:%u:%u:",used,input.position,input.calls);
    for (unsigned char c:s) std::printf("%02x",c);
    std::printf(" ");
}

void Test(Input&,const std::string& rhs);

inline int Run(int argc,char** argv) {
    static constexpr const char* values[]{
        "wrap","mirror","clamp","border","mirroronce","none","point","linear","anisotropic",
        "zero","one","srccolor","invsrccolor","srcalpha","invsrcalpha","destalpha","invdestalpha",
        "destcolor","invdestcolor","srcalphasat","blendfactor","invblendfactor",
        "add","subtract","revsubtract","min","max","never","less","equal","lessequal","greater",
        "notequal","greaterequal","always","cw","ccw","keep","replace","incrsat","decrsat","invert",
        "incr","decr",""," none","max ","incr_sat","invblendfactorx","a nonstandard long spelling"
    };
    constexpr unsigned n=sizeof(values)/sizeof(*values);
    floats::Random random{0x45df50};
    const int count=argc>1 ? std::atoi(argv[1]) : 4096;
    for (int i=0;i<count;++i) {
        Input input{};
        std::string text=values[i%n];
        if (i>=int(n) && random.Next()%6==1) {
            text.clear();
            unsigned length=random.Next()%130;
            while (length--) text.push_back(char(random.Next()%255+1));
        }
        auto rhs=random.Next()%3 ? std::string(values[random.Next()%n]) : text;
        for (char& c:text)
            if (c>='a' && c<='z' && (random.Next()&1)) c=char(c-'a'+'A');
        input.bytes=text;
        if (i%3) input.bytes.append("\0next\0",6);
        input.position=input.buffered=random.Next()%(input.bytes.size()+1);
        Test(input,rhs);
    }
    return 0;
}
}
