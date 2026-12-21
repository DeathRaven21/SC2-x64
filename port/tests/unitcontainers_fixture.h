#pragma once
#include "entityser_fixture.h"
#include <map>

namespace unitcontainers {
using entityser::Check;
using entityser::Scalar;
using entityser::U;
using Armor=std::map<std::string,float>;
struct Data {
    U i;
    U Weak() const { return i*19%43; }
    U Damage() const { return i*17%37; }
    U Index(U n) const { return (i+7*n)%5; }
    // The read fixture includes unsorted, long, empty and duplicate keys.
    Armor Seed(FILE* f) const {
        if (f) std::rewind(f);
        Armor expected;
        U count=i*3%19;
        if (f) std::fwrite(&count,4,1,f);
        for (U j=0;j<count;++j) {
            U key=(i+7*j)%11;
            auto name=entityser::Name(key);
            if (key==6) name[1]='\0';
            auto scale=Scalar(i+3*j);
            if (f) {
                U n=U(name.size());
                std::fwrite(&n,4,1,f);
                std::fwrite(name.data(),1,n,f);
                std::fwrite(&scale,4,1,f);
            }
            expected.emplace(name,scale);
        }
        if (f) std::rewind(f);
        return expected;
    }
};
} // namespace unitcontainers
