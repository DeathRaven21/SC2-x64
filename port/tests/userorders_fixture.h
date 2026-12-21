#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace userorders {
using U=std::uint32_t;
inline void Show(U n) { std::printf("%x ",n); }
inline void Wire(const char* p,U n) {
    Show(n);
    for (U i=0;i<n;++i) std::printf("%02x",static_cast<unsigned char>(p[i]));
    std::putchar(' ');
}
struct Sample {
    U i,source,beat,initial;
    bool mobile,missing;
    explicit Sample(U i) : i(i),source(i%31==30?255:i%255),beat((i&1)?0xfffffffd:i+2),
        initial(i%19==17?500:i%19==18?501:0),mobile(i%4!=0),missing(i%17==15) {}
};
struct Order {
    U type,target,id,active,count;
    bool clear,immediate,ignore,limits,observer,known,expired,factory;
    float position[3],radius;
    Order(U i,U k) {
        factory=k>=12;
        k%=12;
        constexpr U types[]={9,5,6,7,8,2,1,9,17,2,12,9};
        type=types[k];
        target=k<5?0:k%2?2:1;
        id=13;
        active=k==8?0:k==9?2:1;
        count=k==10?3:active;
        clear=k==7 || (i+k)%11==4;
        immediate=(i+k)%5==4;
        ignore=i%7==4;
        limits=i%5==4;
        observer=i%11==8;
        known=k!=6 || i%2==0;
        expired=!factory && k==8 && (i&1);
        constexpr float xs[]={255.99f,256.f,-.9f,-1.f,128.f,129.f,127.f,132.f};
        position[0]=xs[(i+k)%8];position[1]=7;position[2]=131;
        radius=i%2?5.f:4.999f;
    }
};
template<class Driver> int Run(int argc,char** argv) {
    int n=argc>1?std::atoi(argv[1]):256;
    for (int i=0;i<n;++i) {
        Sample s(i);
        Driver client(s);
        for (U k=0;k<24;++k) {
            Show(i);Show(k);
            client.Submit(s,Order(i,k),k);
            std::putchar('\n');
        }
    }
    return 0;
}
} // namespace userorders
