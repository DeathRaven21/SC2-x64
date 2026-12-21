#include "orig32.h"
#include "../float_fixture.h"

namespace {
using U=uint32_t;
U Lo(uint64_t t) { return U(t); }
U Hi(uint64_t t) { return U(t>>32); }
struct Entry { U direction,pad; uint64_t time; int bytes; U tail; };
static_assert(sizeof(Entry)==24);
struct Snapshot {
    U tag=0;
    Entry *start=nullptr,*stop=nullptr,*limit=nullptr;
    uint64_t begin=0,end=0;
    void Clear() { Call(0x4a5260,{0,0,0,0,P(this)}); }
    void Summary() const;
    unsigned Count() const { return start?unsigned(stop-start):0; }
    ~Snapshot() { Clear(); }
};
static_assert(sizeof(Snapshot)==32);
struct History {
    Entry entries[4096];
    U first=0,next=0;
    void Clear() {
        Call(0x4a59a0,{P(this)});
        if (first || next) std::abort();
    }
    void Record(unsigned direction,uint64_t time,int bytes) {
        Call(0x4a50b0,{0,0,P(this)},{direction,Lo(time),Hi(time),U(bytes)});
    }
    void Get(Snapshot& s,uint64_t now,uint64_t duration) {
        s.Clear();
        if (Call(0x4a5120,{},{P(this),P(&s),Lo(now),Hi(now),Lo(duration),Hi(duration)})!=P(&s))
            std::abort();
    }
};
static_assert(sizeof(History)==0x18008);
struct Rate { float sent,received; };
struct Rates {
    U tag=0;
    Rate *start=nullptr,*stop=nullptr,*limit=nullptr;
    ~Rates() { std::free(start); }
    void Compare(const Snapshot& s,int count,uint64_t from,uint64_t to,uint64_t window) {
        Call(0x4a4c10,{0,0,0,0,P(this)},{P(&s),U(count),Lo(from),Hi(from),Lo(to),Hi(to),Lo(window),Hi(window)});
        if (stop-start!=count) std::abort();
        for (Rate* p=start;p!=stop;++p) floats::Print(*p);
    }
};

#include "../netstats_script.inc"

void Snapshot::Summary() const {
    Summarize(start,Count(),begin,end);
    Snapshot copy;
    if (Call(0x4a52d0,{},{P(&copy),P(this)})!=P(&copy)) std::abort();
    if (copy.start) Call(0x4a54f0,{P(&copy)},{P(copy.start)});
    Summarize(copy.start,copy.Count(),begin,end);
}
}

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    RunStats(argc>1?std::atoi(argv[1]):1024);
}
