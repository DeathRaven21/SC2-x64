#pragma once
#include "float_fixture.h"
#include <cstring>

namespace scenerequest {
using U=std::uint32_t;
inline void Check(bool value) { if (!value) std::abort(); }
inline constexpr const char* names[]{"vendor","Vendor","vendor",nullptr,"","second","a long scene identifier"};
inline constexpr U slots=12;
inline void Event(U id,U kind,const char* name,bool flag,const char* arg) {
    std::printf(" %u(%u,%s,%u,%s)",id,kind,name ? name:"-",U(flag),arg ? arg:"-");
}
struct Trial {
    U i;
    U Count() const { return 1+i%9; }
    U Reserve() const { return (i/4)%16; }
    U Position(U j) const { return (i+j)%3==0 ? j:(i+j)%3==1 ? 0:j/2; }
    U Source(U j) const { return j && (i+j)%2 ? i%j:j; }
    template<class Queue> void Requests(Queue emit) const {
        emit(1,"vendor",false,"vendor/id");
        emit(0,"vendor",true,nullptr);
        emit(2,"late",false,nullptr);
        emit(3,"vendor",true,"register");
        emit(4,"late",true,"delivered");
        for (U j=0;j<9;++j)
            emit(5+j,names[(i+j)%7],(i+j)&1,j%2 ? "sample":nullptr);
    }
};
template<class Driver> int Run(int argc,char** argv) {
    Driver d;
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Trial t{i};
        d.Frame(t);
        d.Add("vendor");
        for (U j=1;j<t.Count();++j) d.Add(names[(i+j)%7]);
        d.Vector(t);
        d.Frame(t);
        d.Remove(0);
        d.Frame(t);
        d.Clear();
        d.Add("left");d.Add("middle");d.Add("right");
        d.Fifo();
        d.Clear();
        std::putchar('\n');
    }
    d.Finish();
    return 0;
}
} // namespace scenerequest
