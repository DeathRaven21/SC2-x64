#pragma once
#include <cstdlib>
#include <cstdio>
#include <cstdint>
#include <string>
#include <vector>

namespace rulecategories {
using U=std::uint32_t;
using Names=std::vector<std::string>;
inline void Trace(bool owner,U first,const U* values,U n) {
    if (!owner) std::abort();
    std::printf("%u,%u:",first,n);
    for (U i=0;i<n;++i) std::printf("%08x",values[i]);
    std::putchar(' ');
}
template<class Fixture> int Run(U n) {
    for (U i=0;i<n;++i) {
        Fixture f;
        unsigned count=(i*13)%139;
        for (U j=0;j<count;++j) {
            Names categories={j%2 ? "ODD" : "EVEN","COMMON",j%3 ? "SHORT" : "LONG_CATEGORY_NAME"};
            if (j%7==0) categories.push_back("ODD");
            if (j%13==0) categories.push_back("UNCOMMON");
            f.Add("item"+std::to_string(j),categories,
                  j%4==1 ? nullptr : j%4==3 ? "ALLPROJECTILES":"ALLUNITS");
        }
        for (const auto* value:{"","ALLUNITS","common","UNCOMMON","ODD","item35","item136","LONG_CATEGORY_NAME",
                               "ODD EVEN","ALLUNITS -ODD","UNCOMMON, ALLPROJECTILES","SHORT ODD, item12"}) {
            f.Lookup(value);
            f.Parse(value);
        }
        f.Apply({"ODD -SHORT, item17","UNCOMMON"},{"EVEN ALLUNITS","item14"});
        f.Apply({"item2, ALLPROJECTILES"},{"LONG_CATEGORY_NAME -UNCOMMON"});
        std::putchar('\n');
    }
    return 0;
}
}
