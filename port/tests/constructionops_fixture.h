#pragma once
#include "constructionmaps_fixture.h"
#include <iterator>

namespace constructionmaps {
struct Edit : Data {
    U First(U size) const {
        if (i%4==0 || !size) return 0;
        if (i%4==1) return size-1;
        return (i/4)%(size+1);
    }
    U Remove(U size) const {
        auto tail=size-First(size);
        return tail ? 1+(i/7)%tail:0;
    }
    U Count() const { return i/3%7+1; }
    U Position() const { return i/5%(Factions()+1); }
    bool Reserve() const { return i&2; }
    Strings Extra() const { return Buildings(i/7+43); }
    std::vector<Strings> FinalMaps() const {
        std::vector<Strings> fields;
        for (U j=0;j<Factions();++j) fields.push_back(Buildings(j));
        fields.insert(fields.begin()+Position(),Count(),Extra());
        return fields;
    }
    std::map<std::string,bool> Remaining() const {
        auto m=Templates();
        U n=U(m.size());
        auto start=std::next(m.begin(),First(n));
        m.erase(start,std::next(start,Remove(n)));
        return m;
    }
};

template<class T> int RunEdits(int argc,char** argv) {
    T ops;
    U n=argc>1 ? std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        Edit d{{i}};
        ops.Exercise(d);
        std::printf("edited %u %u %u\n",i,unsigned(d.FinalMaps().size()),unsigned(d.Remaining().size()));
    }
    return 0;
}
} // namespace constructionmaps
