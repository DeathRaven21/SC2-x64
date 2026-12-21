#pragma once
#include "aniresource_fixture.h"
#include <map>

namespace constructionmaps {
using anires::Check;
using anires::U;
using Strings=std::map<std::string,std::string>;
struct Data {
    U i;
    U Factions() const { return i%8==7 ? 15 : i%5; }
    static std::string Key(U n) {
        if (!(n%11)) return {};
        return n%7==0 ? std::string("X\0building",10)+std::to_string(n)
                      : std::string(n%29,'T')+std::to_string(n);
    }
    Strings Buildings(U faction) const {
        Strings out;
        for (U j=0;j<(i*5+faction)%4;++j)
            out.emplace(Key(i+7*j+faction),Key(i+faction*9+3*j));
        return out;
    }
    std::map<std::string,bool> Templates() const {
        std::map<std::string,bool> out;
        for (U k=0;k<(i*17)%12;++k)
            out.emplace(Key(i+5*k),bool((i+k)%3));
        return out;
    }
};
} // namespace constructionmaps
