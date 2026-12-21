#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace aicondreg {
using U=unsigned;
struct Case {
    U n;
    int Type() const {
        constexpr int types[]{47,48,49,53,54,16,62};
        return n<68 ? int(n):types[((n-68)/42)%7];
    }
    U Change() const { return n<68 ? 0:(n-68)%42; }
    const char* Base(bool next) const {
        return next && Change()==1 ? "secondary":"primary-landing-zone";
    }
    bool Engineer(bool next) const {
        return next ? Change()!=2:Change()!=3;
    }
    int Type(bool next) const { return next && Change()==4 ? (Type()+1)%68:Type(); }
    const char* Template(bool next) const {
        if (!next) return "original";
        if (Change()==5) return "unresolved";
        if (Change()==6 || Change()==7 || Change()==8) return "second-unit-template";
        return "original";
    }
    U SizeX() const { return Change()==7 ? 4:2; }
    U SizeZ() const { return Change()==8 ? 4:2; }
    const char* Text(U id,bool next) const {
        return next && Change()==id ? "alternate":id%2 ? "test":"a-condition-reference";
    }
    int I(U id,bool next) const { return next && Change()==id ? 1:0; }
    U calls=0;
    bool Eval(bool unit) { return ((++calls+n+U(unit))%3)==1; }
};
template<class Driver>
int Cases(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):362;
    for (U n=0;n<count;++n) {
        Case trial{n};
        Driver d(trial);
        for (U i=0;i<7;++i) {
            U id=d.Insert(i==1 || i==2 || i==5,i==4 || i==5);
            std::printf("%u/%u ",id,trial.calls);
        }
        d.Indices();
        for (U i=0;i<d.Count();++i) {
            auto first=d.Status(i,false),second=d.Status(i,true);
            std::printf(" %d%d/%u",int(first),int(second),trial.calls);
        }
        std::printf(" %d\n",int(d.Status(d.Count(),false)));
    }
    return 0;
}
} // namespace aicondreg
