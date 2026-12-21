#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace armydebugstats {
using U=std::uint32_t;
struct Trial {
    U i;
    std::string unit,platoon,plan;
    U Squad() const { return (i/3)%6; }
    bool Assigned() const { return i%5!=0; }
    U Queue() const { return i%4; }
    std::uint64_t Mask() const {
        if (i%17==0) return ~std::uint64_t(0);
        if (i%11==0) return 0;
        return (std::uint64_t(1)<<(i%64)) | (std::uint64_t(i*7019)<<(i%43));
    }
    explicit Trial(U n) : i(n) {
        unit=i%4 ? "tank("+std::to_string(i)+")-1":"scout_long_unit_name-"+std::to_string(i);
        if (i%9) platoon=std::string(i%2 ? "Team":"Land_formation_number_")+std::to_string(i);
        if (i%7) plan=i%2 ? "Attack":"Combined Assault AI Plan";
    }

    template<class Add> void Categories(Add add) const {
        for (U k=0;k<29;++k) {
            U ordinal=(k*97+i*71)%537;
            if (i%13 && k%4) add(0,ordinal);
            if (k%3) add(1,ordinal);
            if (i%17 && ((i+k)%5)) add(2,ordinal);
        }
    }
};

inline void Show(U n) { std::printf("%x ",n); }
inline void Item(const char* key,int type,int mode,int n,const char* value) {
    std::printf("[%s %d %d %d %s]",key,type,mode,n,value);
}
template<class T> int Cases(int argc,char** argv) {
    int count=argc>1 ? std::atoi(argv[1]):16;
    for (int i=0;i<count;++i) {
        Trial trial(i);
        T d(trial);
        d.Categories(trial);
        d.Strings(trial);
        d.Write();
        d.Enable();
        d.Write();
        d.Detach();
        d.Write();
        std::putchar('\n');
    }
    return 0;
}
} // namespace armydebugstats
