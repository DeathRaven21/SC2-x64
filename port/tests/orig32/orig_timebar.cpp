#include "time_bar.h"
namespace bartest {
struct Entry {
    int64_t start,end;
    const char* name;
    U color;
};
struct Vector {
    Entry *first,*last,*limit,*original;
    Entry data[2];
    Vector() : first(data),last(data),limit(data+2),original(data) {}
    Entry* begin() const { return first; }
    Entry* end() const { return last; }
    U size() const { return last-first; }
    U capacity() const { return limit-first; }
};
static_assert(sizeof(Entry)==24);
template<class T> static void Print(const T&);
static void Snapshot(float seconds) {
    static Vector data;
    Call(0x518d50,{0,0,0,0,P(&data)},{manager,floats::Bits(seconds)});
    Print(data);
}
static void Clear() {
    U it[2]{};
    Call(0x519480,{P(it),manager+16});
    Check(it[0]==manager+16 && it[1]==Word(manager+0x3a994));
    Call(0x5193d0,{0,manager+16});
}
} // namespace bartest
#include "../timebar_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bartest::Init();
    bartest::Run(argc>1 ? std::atoi(argv[1]) : 4096);
    bartest::Finish();
}
