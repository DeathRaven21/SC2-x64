#include "treevectors_fixture.h"
#include "../src/moho/DrawVector.h"
#include "gpg/fastvector.h"
#include <algorithm>
#include <vector>

namespace treevectors {

static void Fast(const Data& t) {
    gpg::fastvector_n<U,6> list;
    auto add=[&](unsigned pos,unsigned n) {
        list.InsertRange(list.begin()+pos,t.words,t.words+n);
        Print(U(list.capacity()));
        PrintRange(list.begin(),list.end());
    };
    add(0,3);
    add(t.pos%4,t.count);
    add(0,13);
    add(1,14);
    list.ResetStorage();
    add(0,2);
    list.ResetStorage();
    if (!list.empty() || list.capacity()!=6) std::abort();
}

static void Words(const Data& t) {
    std::vector<U> list(t.words,t.words+6);
    list.reserve(t.cap);
    list.insert(list.begin()+t.pos,t.words[7]);
    list.insert(list.begin()+t.first,t.words+8,t.words+8+t.count);
    auto copy=list;
    copy.swap(list);
    copy.swap(copy);
    if (list.data()==copy.data()) std::abort();
    PrintRange(copy.data(),copy.data()+copy.size());
    U pair[]{t.words[0],t.words[1]};
    std::swap(pair[0],pair[1]);
    std::swap(pair[0],pair[0]);
    Print(pair);
    U scratch[8]{};
    std::copy(t.words,t.words+t.count,scratch);
    Print(scratch);
    std::copy(t.words+1,t.words+1+t.count,scratch);
    Print(scratch);
    Print(t.words[0]+t.count);
}

template<class T>
static void Records(const T* rows,const Data& t) {
    std::vector<T> list(rows,rows+6);
    list.reserve(t.cap);
    list.insert(list.begin()+t.pos,rows[6]);
    list.push_back(rows[7]);
    PrintRange(list.data(),list.data()+list.size());
}

struct Split { Header header; std::vector<U> indices; };
static void Splits(const Data& t) {
    std::vector<Split> list;
    list.reserve(t.cap);
    for (U i=0;i<7;++i) {
        auto n=(t.first+i)%6;
        Split entry{GetHeader(t,i),std::vector<U>(t.words+i,t.words+i+n)};
        if (i<6) list.push_back(entry);
        else list.insert(list.begin()+t.pos,entry);
    }
    auto display=[&] {
        for (const auto& entry:list) {
            Print(entry.header);
            for (U id:entry.indices) Print(id);
            std::putchar('|');
        }
    };
    display();
    auto start=list.begin()+t.first;
    auto position=list.erase(start,start+std::min(t.count,7-t.first));
    if (position!=list.begin()+t.first) std::abort();
    display();
}

void Test(const Data& t) {
    Print(Moho::draw::Divide(t.vector,t.scale));
    auto v=t.vector;
    if (&Moho::draw::DivideInPlace(v,t.scale)!=&v) std::abort();
    Print(v);
    Print(U(Moho::draw::WithinTolerance(t.scale,t.tolerance)));
    Fast(t);
    Words(t);
    Records(t.small,t);
    Records(t.large,t);
    Splits(t);
}
} // namespace treevectors

int main(int argc,char** argv) { return treevectors::Run(argc,argv); }
