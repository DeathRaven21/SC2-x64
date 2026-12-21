#pragma once
#include "float_fixture.h"
#include <cstring>

namespace weaponassign {
using U=std::uint32_t;
using floats::Print;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline constexpr const char* setup=R"(
result=''
weapon={
  OnGotTarget=function(self) if self==weapon then result=result..'G' end end,
  OnLostTarget=function(self) if self==weapon then result=result..'L' end end,
  OnHaltFire=function(self) if self==weapon then result=result..'H' end end,
  OnFire=function(self) if self==weapon then result=result..'F' end end
}
)";
struct Sample {
    U type,which,primary,water;
    bool active,competes,building,manual,asleep,known,moving;
    float x;
    Sample(U i,U a) {
        type=i%9<5?1:i%9<8?2:0;
        which=type==1?i%9:0;
        primary=(a>>8)%3;
        water=(a>>12)%3;
        active=a&1;competes=a&2;building=a&4;manual=a&8;asleep=a&16;known=a&32;
        moving=type==2 && (a&64);
        x=i%9==5 ? 2.f:i%9==6 ? 0.f:-0.f;
    }
};
template<class T> int Cases(int argc,char** argv,const char* filename) {
    int n=argc>1?std::atoi(argv[1]):1024;
    floats::Random rng{0x408e30};
    FILE* file=std::fopen(filename,"w+b");
    Check(file);
    {
        T test(file);
        for (int i=0;i<n;++i) {
            Sample s(i,rng.Next());
            test.Run(s);
            test.Events();
            std::putchar('\n');
        }
        test.Digest();
    }
    std::rewind(file);
    for (int c;(c=std::fgetc(file))!=EOF;) std::putchar(c);
    std::fclose(file);
    std::remove(filename);
    return 0;
}
} // namespace weaponassign
