#pragma once
#include <array>
#include <algorithm>
#include <string>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace luadoc {
using Record=std::array<std::string,3>;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Emit(int category,const std::string& text,const std::vector<std::string>& ctx,int prev) {
    Check(category==1 && ctx.size()==3);
    std::printf("%d [%s|%s|%s] %s\n",prev,ctx[0].c_str(),ctx[1].c_str(),ctx[2].c_str(),text.c_str());
}
inline void Print(const Record& r) {
    std::printf("heap[%s|%s|%s]\n",r[0].c_str(),r[1].c_str(),r[2].c_str());
}
inline std::vector<Record> Entries(unsigned n) {
    std::vector<Record> records;
    unsigned count=(n%11==0) ? 0 : n*37%221;
    for (unsigned i=0;i<count;++i) {
        unsigned j=(i*7919+n*371)%149;
        std::string category=j%4==0 ? "<global>" : j%4==1 ? "" :
                             j%4==2 ? "longer.category.named.here" : "a";
        auto key=j%3 ? "k"+std::to_string(j%7) : "";
        auto value=j%11 ? "message % "+std::to_string(j%43) : "";
        records.push_back({category,key,value});
    }
    return records;
}

template<class Host>
static int Run(unsigned count) {
    Host host;
    host.Defaults();
    for (unsigned i=0;i<count;++i) {
        auto records=Entries(i);
        host.Custom(records);
        if (i%17==3) host.Heap(records);
    }
    return 0;
}
} // namespace luadoc
