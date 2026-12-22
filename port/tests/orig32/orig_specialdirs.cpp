#include "special_directories.h"

namespace specialdirs {
struct Original : Environment {
    bool Parse(const char* text,int& value) {
        U ref[2]{};
        Check(Call(0xa4a540,{},{P(ref),P(&value)})==P(ref) && ref[0]==P(&value) && ref[1]==type);
        return Call(bvser32::Slot(type,5),{0,type},{P(ref),P(text)})&255;
    }
    bool Enabled() { return Call(0xacbe10)&255; }
    std::string Part(U k) {
        stats32::Text out{};
        U result=k==0?Call(0xacbf30,{0,P(&out)}):
                 k==1?Call(0xacc050,{0,P(&out)}):
                 k==2?Call(0xacc100,{P(&out)}):Call(0xacbfe0,{P(&out)},{k-3});
        Check(result==P(&out) && !state.Top());
        return stats32::Take(out);
    }
};
} // namespace specialdirs
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return specialdirs::Cases<specialdirs::Original>(argc,argv);
}