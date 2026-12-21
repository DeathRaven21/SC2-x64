#include "influencevec_fixture.h"
#include "../src/moho/GameSort.h"
#include "../src/moho/InfluenceMap.h"
#include "gpg/MD5.h"
#include <windows.h>

namespace influencevec {
using namespace Moho;
struct Native {
    gpg::MD5Context sync{};
    Native() { sync.Init(); }
    std::vector<InfluenceGrid> cells;
    void Reserve(U n) { cells.reserve(n); }
    void Resize(U n) { cells.resize(n); }
    void Fill(U i,U seed,U n) {
        auto& g=cells[i];
        g.mObserved.reserve(n+2);
        g.mAssigned.reserve(n+2);
        g.mDecay.reserve(n+2);
        g.mEntries[seed].mId.value=seed;
        for (U j=0;j<n;++j) {
            Data data(seed+j);
            SThreat a,b;
            SDecay f;
            std::copy_n(data.a,10,a.mValues.begin());
            std::copy_n(data.b,10,b.mValues.begin());
            std::copy_n(data.decay,10,f.mValues.begin());
            U p=j/2;
            g.mObserved.insert(g.mObserved.begin()+p,a);
            g.mAssigned.insert(g.mAssigned.begin()+p,b);
            g.mDecay.insert(g.mDecay.begin()+p,f);
        }
        g.mObserved.resize(n-1);
        g.mObserved.resize(n);
        g.mDecay.resize(n-1);
        g.mDecay.resize(n);
    }
    void Insert(U pos,U source) { cells.insert(cells.begin()+pos,cells[source]); }
    void Shift(U n) {
        std::copy(cells.begin()+1,cells.end(),cells.begin());
        std::copy_backward(cells.begin(),cells.end()-2,cells.end());
        cells[n-2].mObserved[0].mValues[4]=12;
        Require(cells[n-2].mObserved.data()!=cells[n-4].mObserved.data());
    }
    void Snapshot(U count) {
        auto copy=cells;
        Require(copy.size()==count);
        for (U j=0;j<count;++j) {
            InfluenceGrid v(copy[j]);
            Require(v.mEntries.size()==1 && v.mEntries.begin()->first==v.mEntries.begin()->second.mId.value);
            Require(v.mObserved.data()!=cells[j].mObserved.data());
            U id=v.mEntries.begin()->first;
            sync.Update(&id,4);
            Show(id);
            for (U i=0;i<v.mObserved.size();++i) {
                auto& a=v.mObserved[i].mValues;
                auto& b=v.mAssigned[i].mValues;
                auto& f=v.mDecay[i].mValues;
                for (U k=0;k<10;++k) {
                    sync.Update(&a[k],2);
                    sync.Update(&b[k],2);
                    sync.Update(&f[k],4);
                }
            }
        }
    }
    static void Pop(std::vector<Sample>& v,Sample extra,U pos) {
        v.reserve(v.size()+1);
        v.insert(v.begin()+pos,extra);
        auto less=[](Sample a,Sample b){ return a.value>b.value; };
        detail::GameSorter<decltype(v.begin()),decltype(less)> sorter{less};
        for (int n=int(v.size());n>1;) {
            Sample tail=v[--n];
            v[n]=v[0];
            sorter.Sift(v.begin(),0,n,tail);
        }
    }
    void Summarize(const std::vector<Sample>& v) {
        U x=0,y=0;
        for (auto& p:v) {
            sync.Update(&p.position,12);
            sync.Update(&p.value,2);
            sync.Update(&p.type,4);
            x=p.type;
            std::swap(x,y);
            Show(y);
        }
        U digest[4]{};
        sync.Final(digest);
        for (U word:digest) Show(word);
    }
};
} // namespace influencevec
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return influencevec::Cases<influencevec::Native>(argc>1 ? std::atoi(argv[1]):256);
}
