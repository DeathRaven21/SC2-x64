#pragma once
#include "constructionmaps_fixture.h"

namespace constructionvec {
using namespace constructionmaps;
struct Trial {
    U i;
    U Count() const { return i%13; }
    U Existing() const { return i%3==0 ? Count()+1:Count()/2; }
    U Reserve() const { return i%3==1 ? Count()+3:Existing(); }
    U Selected() const { return (i*7+1)%Count(); }
    Strings Entry(U j) const { return Data{i*31+3*j}.Buildings(j+2*i); }
};
inline void Digest(const Strings& map) {
    U h=17;
    for (const auto& p:map) for (auto* s:{&p.first,&p.second}) {
        h=h*31+U(s->size());
        for (unsigned char ch:*s) h=h*31+ch;
    }
    std::printf("%u.%x ",U(map.size()),h);
}
template<class T> int Run(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        std::printf("%u ",i);
        T::Exercise(Trial{i});
        std::puts("");
    }
    return 0;
}
} // namespace constructionvec
