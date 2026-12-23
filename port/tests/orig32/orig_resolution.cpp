#include "classic_locale.h"
#include "statvalues.h"
#include "../resolution_fixture.h"

namespace resolution {
struct Original {
    U data[4]{};
    explicit Original(const std::string& value) {
        stats32::Text text{};
        stats32::Init(text,value.c_str());
        Check(Call(0xc99480,{P(data),P(&text)})==P(data) && data[0]==0x13b5e6c);
        stats32::Take(text);
    }
    Original(U w,U h,U hz) {
        Check(Call(0xc99460,{P(data),w},{h,hz})==P(data) && data[0]==0x13b5e6c);
    }
    ~Original() {
        Call(0xc994a0,{0,P(data)});
        Check(data[0]==0x13b5e6c);
    }
    void Parse(const std::string& value) {
        stats32::Text text{};
        stats32::Init(text,value.c_str());
        Call(0xc99670,{0,P(&text),0,0,0,P(data)});
        stats32::Take(text);
    }
    std::string String(U address) {
        stats32::Text out{};
        Check(Call(address,{0,0,0,0,P(data)},{P(&out)})==P(&out));
        return stats32::Take(out);
    }
    void Print() {
        std::printf(" %u,%u,%u %s %s",data[1],data[2],data[3],
                    String(0xc994b0).c_str(),String(0xc995a0).c_str());
    }
    static void Release(U n) {
        U stack[4]{};
        U address=(n&1)?Call(0xefe00e,{},{16}):P(stack);
        Call(0xc99460,{address},{0,0});
        Check(Call(0xc99810,{0,address},{n&1})==address);
        if (!(n&1)) Check(stack[0]==0x13b5e6c && !stack[1] && !stack[2] && !stack[3]);
    }
};
} // namespace resolution

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    stats32::PrepareValues();
    return resolution::Run<resolution::Original>(argc,argv);
}
