#pragma once
#include "float_fixture.h"
#include <string>
#include <vector>

namespace catmaptest {
using U=std::uint32_t;
inline U trial,signature,lookups;
inline void Check(bool ok,unsigned line=__builtin_LINE(),const char* file=__builtin_FILE()) {
    if (!ok) {
        std::fprintf(stderr,"%u: %s:%u\n",trial,file,line);
        std::abort();
    }
}
inline int Resolve(int ordinal) {
    ++lookups;
    signature=(signature^U(ordinal))*16777619u;
    return trial%3 ? ordinal:(ordinal*5+17)%512;
}
inline void Show(bool owner,U first,const U* begin,const U* end) {
    Check(owner);
    std::printf("%u.%u",first,unsigned(end-begin));
    for (auto p=begin;p!=end;++p) std::printf(".%08x",*p);
    std::putchar(' ');
}
template<class Session> int Run(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):256;
    std::vector<std::string> keys{"ALL","AIR","AB","A-B","LAND","TECH","WATER",
        "Experimental_Mobile_Engineers","air","A\tB","",std::string("A\0B",3)};
    std::vector<std::string> exprs{""," , , ","  AIR  LAND","ALL UNKNOWN","UNKNOWN ALL",
        "WATER,-AIR","-AIR","ALL -A-B","ALL --AB","AIR LAND, WATER -TECH","ALL AB A-B -WATER",
        " - ","aIr","AIR\tLAND","A\tB","Experimental_Mobile_Engineers,-TECH","A-B","AB",
        "  UNKNOWN    -AIR  LAND  ,,  LAND -WATER, , , ,   air  ","ALL -AIR -TECH","AIR -AIR"};
    floats::Random rng{0x605c90};
    for (trial=0;trial<n;++trial) {
        Session s;
        signature=2166136261u;
        lookups=0;
        s.Parse(nullptr);
        s.Parse("ALL");
        s.Lookup("MISSING");
        for (U j=0;j<keys.size();++j) {
            auto& key=keys[(trial+5*j)%keys.size()];
            for (U k=0;k<1+trial%13;++k) {
                U id=k ? rng.Next()%512:31;
                s.Add(key,id);
                if (!(k%3)) s.Add(key,id);
                if (key!="ALL") s.Add("ALL",id);
            }
        }
        s.Validate(keys);
        for (auto& key:keys) s.Lookup(key);
        s.Lookup("MISSING");
        for (auto& expr:exprs) s.Parse(expr.c_str());
        for (U i=0;i<8;++i) {
            std::string text;
            for (U j=0;j<9;++j) {
                text+=rng.Next()%5==0 ? ",":"  ";
                if (rng.Next()%4==0) text+='-';
                text+=keys[rng.Next()%keys.size()];
            }
            s.Parse(text.c_str());
        }
        std::printf("%u %08x\n",lookups,signature);
    }
    return 0;
}
} // namespace catmaptest
