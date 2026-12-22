#include "frameslots_fixture.h"
#include "../src/moho/ScopedWeakPtr.h"

namespace frameslots {
struct Native {
    std::vector<U> v;
    Native(U n,U cap) {
        v.reserve(cap);
        for (U j=0;j<n;++j) v.push_back(j+1);
    }
    void Insert(U index,U n,U value) {
        Moho::InsertWeakRecords<0x3fffffffu>(v,index,n,value);
    }
    void Assign(U n) {
        std::vector<U> items(n,n+17);
        v=items;
    }
    void Trace() {
        Show(U(v.end()-v.begin()));
        Show(U(v.capacity()));
        for (U x:v) Show(x);
    }
    void Swap(U i) {
        U a=i,b=~i;
        std::swap(a,b);Show(a);Show(b);
        std::swap(a,a);Show(a);
        std::vector<U> other(i%5,i+1);
        for (U k=0;k<6;++k) {
            v.swap((i+k)%3 ? other:v);
            Show(U(other.size()));Show(U(other.capacity()));
            for (auto x:other) Show(x);
        }
    }
    void Ranges(U i) {
        U n=1+i%7,first=i%n,last=first+(i/7)%(n-first+1);
        std::vector<Pair> pairs;
        std::vector<Triple> triples;
        for (U j=0;j<n;++j) {
            pairs.push_back({i+j,~j});
            triples.push_back({i+j,~j,j*3});
        }
        auto pos=pairs.erase(pairs.begin()+first,pairs.begin()+last);
        Show(U(pos-pairs.begin()));
        Show(pos==pairs.end());Show(pos!=pairs.end());
        for (auto item:pairs) { Show(item.a);Show(item.b); }
        pairs.clear();Check(pairs.empty());
        auto copy=triples;
        triples.clear();Check(triples.empty());
        for (auto item:copy) { Show(item.a);Show(item.b);Show(item.c); }
        v.resize(n);v.clear();Check(v.empty());
    }
};
} // namespace frameslots

int main(int argc,char** argv) {
    return frameslots::Run<frameslots::Native>(argc,argv);
}
