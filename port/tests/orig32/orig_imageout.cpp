#include "../imageout_fixture.h"
#include "orig32.h"

struct Name {
    U proxy;
    union { char small[16]; const char* large; };
    U size,cap;
    explicit Name(const char* s) : proxy(0),size(std::strlen(s)),cap(size<16 ? 15 : size) {
        if (size<16) std::strcpy(small,s);
        else large=s;
    }
};
static void Apply(const char* path,U f,U initial) {
    Name name(path);
    U dev9[0xe4/4]{0x13a71d4},dev10[0x13c/4]{0x13a79b4};
    dev10[0x48/4]=P((void*)Create10);
    dev10[0x54/4]=P((void*)File10);
    dev10[0x58/4]=P((void*)Memory10);
    U raw9[0x64/4]{},raw10[0x74/4]{};
    raw9[0x10/4]=P(&cube);
    raw9[0x24/4]=P(&surf);
    raw9[0x38/4]=1;
    raw9[0x58/4]=P(&tex);
    raw10[0x24/4]=P(&surface10);
    raw10[0x58/4]=P(&texture10);
    U a=P(raw9),b=P(raw10);
    Regs x{0,P(dev9)},y{0,P(dev10)};
    *reinterpret_cast<U*>(0x18f3238)=P(dev9);
    Call(0xb9cd80,x,{P(&a),P(&name),f});
    Call(0xb9cdd0,x,{P(&a),P(&name)});
    Call(0xbb1b30,y,{P(&b),P(&name),f});
    Call(0xbb1b70,y,{P(&b),P(&name)});
    Call(0xb9cbd0,x,{P(&a),P(&name),f,0});
    Call(0xbb19f0,y,{P(&b),P(&name),f,0});
    for (int k=0;k<4;++k) {
        U out[4]{};
        if (initial) Call(0xb5aa70,{0,initial},{P(out)});
        auto* before=reinterpret_cast<char*>(out[2]);
        if (k==0) Call(0xb9cbd0,x,{P(&a),P(&name),f,P(out)});
        if (k==1) Call(0xbab5d0,{0,a},{P(out)});
        if (k==2) Call(0xbb19f0,y,{P(&b),P(&name),f,P(out)});
        if (k==3) {
            *reinterpret_cast<U*>(0x18f3238)=P(dev10);
            Call(0xbb8400,{0,b},{P(out)});
        }
        Dump(reinterpret_cast<char*>(out[2]),out[3]-out[2],before);
        Call(0xb5b170,{P(out)});
    }
    *reinterpret_cast<U*>(0x18f3238)=0;
}
#include "../imageout_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    SetImport(0x10c5a5c,(void*)Create9);
    SetImport(0x10c5a4c,(void*)Memory9);
    SetImport(0x10c5a30,(void*)Wide);
    SetImport(0x10c5a48,(void*)File9);
    SetImport(0x10c5a3c,(void*)Cube9);
    return Run(argc>1 ? std::atoi(argv[1]) : 10);
}
