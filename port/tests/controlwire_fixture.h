#pragma once
#include "float_fixture.h"
#include <string>
#include <vector>
namespace controlwire {
using U=std::uint32_t;
inline void Check(bool v) { if (!v) std::abort(); }
struct Sample {
    U type,w[8]{};
    bool bit;
    std::string name,value,script;
    std::vector<U> ids;
    Sample(U i,floats::Random& random) {
        static const U types[]{2,3,4,5,6,7,8,9,10,11,12,13,14,0x12,0x13,0x1b,0x1c};
        type=types[i%17];
        for (auto& x:w) x=random.Next();
        if (i%4==0) w[0]=~0u;
        if (i%5==0) w[3]=0x7f801357;
        bit=i%2;
        switch (i%6) {
        case 0: break;
        case 1: name="UNITS\\UEF\\Heavy.BP";break;
        case 2: name="Abc";break;
        case 3: name=std::string("aa\0bb",5);break;
        case 4: name=std::string(294,'E');break;
        default:name="A//B";break;
        }
        value=i%3 ? "true":std::string(89,'q');
        switch (i%5) {
        case 0: script="v=nil";break;
        case 1: script="v={amount=37}";break;
        case 2: script="v={41,true,'head',3.25}";break;
        case 3: script="v={{15},'a',{true,false}}";break;
        default:script="v='payload'";break;
        }
        for (U j=0;j<i%33;++j) ids.push_back(random.Next()%683);
    }
};
struct Wire {
    std::string bytes;
    void Capture(const char* data,U n) {
        bytes.assign(data,n);
        Check(n>=3 && n==(uint8_t(bytes[1])+(U(uint8_t(bytes[2]))<<8)));
        for (char b:bytes) std::printf("%02x",uint8_t(b));
        std::putchar('|');
    }
    std::string Input(const Sample& s) {
        Check(uint8_t(bytes.front())==s.type);
        auto packet=bytes;
        if (s.type==0x13) std::memcpy(packet.data()+4,&s.w[1],4);
        return packet;
    }
};
template<class Engine> int Run(int argc,char** argv) {
    Engine engine;
    U n=argc>1?U(std::atoi(argv[1])):2176;
    floats::Random random{0x7ee4f0};
    for (U i=0;i<n;++i) {
        engine.Send(Sample(i,random));
        std::putchar('\n');
    }
    return 0;
}
} // namespace controlwire
