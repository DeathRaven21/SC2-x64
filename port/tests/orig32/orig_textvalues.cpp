#include "classic_locale.h"
#include "../binaryvalues_fixture.h"
#include <string>
using namespace binary;
struct String {
    U proxy=0;
    union { char buf[16]; char* ptr; };
    U length=0, capacity=15;
    String():buf{} {}
    explicit String(const std::string& s):String() {
        Call(0x405770,{0,P(this)},{P(s.data()),U(s.size())});
    }
    ~String() { Call(0x4034a0,{0,P(this)}); }
    std::string Get() const { return {capacity<16 ? buf : ptr,length}; }
};
struct StringStream {
    alignas(8) U stream[0xa0/4]{};
    StringStream() { Call(0x4dd730,{},{P(stream)}); }
    explicit StringStream(const std::string& s) {
        String str(s);
        Call(0x4dd7b0,{},{P(stream),P(&str)});
    }
    std::string Get() {
        String s;
        Call(0x4dd8e0,{P(&s),P(stream)});
        return s.Get();
    }
    ~StringStream() {
        auto* ios=stream+0x54/4;
        Call(0x4dd840,{0,P(ios)});
        *ios=0x13423b8;
        Call(0xefa491,{},{P(ios)});
    }
};
struct Archive {
    U obj[0x44/4]{};
    Archive(StringStream& s,bool read) {
        U sp[]{P(s.stream)+(read ? 0u : 8u),0};
        if (read) Call(0xb6aa40,{0,0,0,0,0,P(sp)},{P(obj)});
        else Call(0xb6b0d0,{0,0,0,0,P(obj),P(sp)});
    }
    U Invoke(U slot,std::initializer_list<U> args={}) {
        return Call(reinterpret_cast<const U*>(obj[0])[slot],{0,P(obj)},args);
    }
    ~Archive() { Invoke(0,{0}); }
};

static std::string Write(const Record& r,const std::string& label,int token) {
    StringStream stream;
    Archive out(stream,false);
    auto wide=[&](U slot,uint64_t v){ out.Invoke(slot,{U(v),U(v>>32)}); };
    out.Invoke(14,{U(r.vBool)});
    out.Invoke(13,{U(r.vChar)});
    out.Invoke(12,{U(r.vUChar)});
    out.Invoke(11,{U(r.vShort)});
    out.Invoke(10,{U(r.vUShort)});
    out.Invoke(9,{U(r.vInt)});
    out.Invoke(8,{U(r.vUInt)});
    out.Invoke(7,{U(r.vLong)});
    out.Invoke(6,{U(r.vULong)});
    wide(5,r.vInt64);
    wide(4,r.vUInt64);
    out.Invoke(3,{floats::Bits(r.vFloat)});
    out.Invoke(1,{P(r.data),r.used});
    String str(label);
    out.Invoke(2,{P(&str)});
    out.Invoke(17,{U(token)});
    return stream.Get();
}
static int Read(const std::string& input,Record& r,std::string& label) {
    StringStream stream(input);
    Archive in(stream,true);
    in.Invoke(15,{P(&r.vBool)});
    in.Invoke(14,{P(&r.vChar)});
    in.Invoke(13,{P(&r.vUChar)});
    in.Invoke(12,{P(&r.vShort)});
    in.Invoke(11,{P(&r.vUShort)});
    in.Invoke(10,{P(&r.vInt)});
    in.Invoke(9,{P(&r.vUInt)});
    in.Invoke(8,{P(&r.vLong)});
    in.Invoke(7,{P(&r.vULong)});
    in.Invoke(6,{P(&r.vInt64)});
    in.Invoke(5,{P(&r.vUInt64)});
    in.Invoke(4,{P(&r.vFloat)});
    in.Invoke(2,{P(r.data),r.used});
    String str;
    in.Invoke(3,{P(&str)});
    label=str.Get();
    return int(in.Invoke(17));
}

#include "../textvalues_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return Run(argc>1 ? U(std::atoi(argv[1])) : 4096);
}
