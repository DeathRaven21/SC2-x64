#include "../dxt5_fixture.h"
#include "orig32.h"

static U device[0x13c/4]{0x13a79b4};
struct Output {
    void* base=nullptr;
    U* control=nullptr;
    char* begin=nullptr;
    char* end=nullptr;
    U w=111,h=222;
    void Init(U n) { if (n) Call(0xb5aa70,{0,n},{P(this)}); }
    ~Output() { Call(0xb5b170,{P(this)}); }
    void Read(const char* p,U size) { Call(0xb9ce10,{},{P(p),size,P(this),P(&w),P(&h)}); }
    void GPU(const char* p,U size) { Call(0xbb1b80,{0,P(device)},{P(p),size,P(this),P(&w),P(&h)}); }
    U Size() const { return P(end)-P(begin); }
    char* Data() const { return begin; }
};
#include "../dxt5_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    device[0xd4/4]=P(&dev);
    device[0x50/4]=P((void*)Decode);
    return Run(argc,argv);
}
