#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <io.h>
#include <string>
#include <vector>

namespace mappropstream {
using U=std::uint32_t;
using Bytes=std::vector<char>;
inline void Check(bool ok,unsigned line=__builtin_LINE()) {
    if (!ok) {
        std::fprintf(stderr,"mappropstream at %u\n",line);
        std::abort();
    }
}
inline void Emit(const void* data,U n) { if (n) std::fwrite(data,1,n,stdout); }
inline void Emit(U x) { Emit(&x,4); }
inline void Prop(const char* name,const void* pose,float scale,bool flag) {
    Emit(name,U(std::strlen(name)+1));Emit(pose,28);Emit(&scale,4);Emit(U(flag));
}
struct Pipe {
    Bytes bytes;
    U left,requests=0,trace=0;
    explicit Pipe(Bytes input,U buffered) : bytes(std::move(input)),left(std::min(buffered,U(bytes.size()))) {}
    void Transfer(char*& pos,char*& end,U n,void* dst,const void* src) {
        Check(pos>=bytes.data() && pos+n<=bytes.data()+bytes.size());
        ++requests;
        trace=trace*31+n;
        std::memcpy(dst,src,n);
        pos+=n;
        end=pos;
    }
    void Finish(const char* pos,bool output) const {
        U used=U(pos-bytes.data());
        Check(used<=bytes.size() && (output || used==bytes.size()));
        Emit(requests);Emit(trace);Emit(used);
        if (output) Emit(bytes.data(),used);
    }
};
inline Bytes Generate(U id) {
    const U count=(id*11)%29;
    Bytes data;
    auto append=[&](const void* p,U n) {
        const char* first=static_cast<const char*>(p);
        data.insert(data.end(),first,first+n);
    };
    append(&count,4);
    U state=id^0x73d321f5;
    auto Random=[&]() {
        state=1664525u*state+1013904223u;
        return float(int(state%1025)-512)/191.f;
    };
    for (U j=0;j<count;++j) {
        U k=j+id;
        std::string name(k%8==0 ? 0:k%8==1 ? 15:k%8==2 ? 16:k%87+1,char('a'+(k%26)));
        append(name.c_str(),U(name.size()+1));
        float pos[]{Random(),Random(),Random()};
        if (k%23==0) {
            const U bits=0x7f800031;
            std::memcpy(pos,&bits,4);
        }
        float axes[]{1,0,0,0,1,0,0,0,1};
        if (k%3) for (float& v:axes) v=Random();
        else if (k&1) axes[0]=axes[4]=-1;
        float scale[]{Random(),Random(),Random()};
        append(pos,12);append(axes,36);append(scale,12);
    }
    return data;
}

inline std::array<U,8> Pattern(U id) {
    return {{0x7f801201u+id,0x3f800000,0x80000000,0xff800001,0x7fa00100,
             0xbe123456u+id,0x7f800000,0xff800017}};
}
template<class Driver> int Run(int argc,char** argv) {
    _setmode(_fileno(stdout),_O_BINARY);
    U n=argc>1 ? U(std::atoi(argv[1])):128;
    Driver driver;
    for (U i=0;i<n;++i) {
        auto data=Generate(i);
        const U cap=U(data.size());
        Pipe reader(std::move(data),i%3==0 ? cap:i%3==1 ? 0:cap/2);
        Pipe writer(Bytes(cap),i%5==0 ? cap:i%5==1 ? 0:cap/3);
        driver.RoundTrip(i%7==6 ? -1:int(i%7),reader,writer);
        driver.Transfer(i);
        std::putchar('\n');
    }
    return 0;
}
} // namespace mappropstream
