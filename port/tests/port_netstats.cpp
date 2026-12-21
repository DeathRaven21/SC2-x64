#include "../src/moho/NetStats.h"
#include "float_fixture.h"
#include <stdexcept>

namespace {
struct Snapshot : Moho::NetStats { void Summary() const; };
struct History : Moho::NetHistory {
    void Get(Snapshot& s,uint64_t now,uint64_t duration) {
        static_cast<Moho::NetStats&>(s)=GetStats(now,duration);
    }
};
struct Rates {
    std::vector<Moho::NetRate> values;
    void Compare(const Snapshot& s,int count,uint64_t from,uint64_t to,uint64_t window) {
        s.Rates(values,count,from,to,window);
        for (auto rate:values) floats::Print(rate);
    }
};

#include "netstats_script.inc"

void Snapshot::Summary() const {
    Summarize(entries.data(),unsigned(entries.size()),begin,end);
    auto copy=entries;
    if (!copy.empty()) copy.push_back(copy.front());
    Summarize(copy.data(),unsigned(copy.size()),begin,end);
}

void Guards() {
    History h;
    try { h.Record(2,0,10); std::abort(); } catch (const std::invalid_argument&) {}
    auto empty=h.GetStats(10,10);
    if (!empty.entries.empty()) std::abort();
    std::vector<Moho::NetRate> values(1);
    empty.Rates(values,0,1,2,3);
    if (!values.empty()) std::abort();
    empty.entries.push_back({2,100,1});
    try { empty.Rates(values,1,101,110,10); std::abort(); } catch (const std::invalid_argument&) {}
}
}

int main(int argc,char** argv) {
    Guards();
    RunStats(argc>1?std::atoi(argv[1]):1024);
}
