#include "decalinfo_native.h"
#include "decalcopy_fixture.h"
#include <algorithm>
#include <list>

namespace decalcopy {
using namespace Moho;
static void Record(const SDecalInfo& info,Data d,U j) {
    Verify(info,d,j);
    decal::Add(info.mId);decal::Add(info.mSortOrder);
    decal::Name(info.mTextures[0]);decal::Name(info.mTextures[1]);decal::Name(info.mType);
}
static void Test(Data d) {
    U n=d.Count();
    std::vector<SDecalInfo> v;
    for (U i=0;i<=n;++i) v.push_back(Make(d,i));
    auto first=v.front();
    Record(first,d,0);
    std::vector<SDecalInfo> copy(v.begin(),v.begin()+n),other;
    copy.swap(copy);
    copy.swap(other);
    Check(copy.empty() && other.size()==n);
    auto deep=other;
    for (U i=0;i<n;++i) Record(other[i],d,i);
    other.clear();
    for (U i=0;i<n;++i) Record(deep[i],d,i);
    std::vector<SDecalInfo> run(1+n);
    if (n) {
        std::fill_n(run.begin(),n,v[0]);
        for (U i=0;i<n;++i) Record(run[i],d,0);
        std::copy_n(v.begin(),n,run.begin());
        std::copy_backward(run.begin(),run.begin()+n,run.end());
        for (U i=0;i<n;++i) Record(run[i+1],d,i);
    }
    auto source=std::vector<SDecalInfo>(v.begin(),v.begin()+n);
    for (U i=0;i<n;++i) Record(source[i],d,i);

    std::list<SDecalInfo> a(v.begin(),v.begin()+n),b;
    a.swap(b);
    Check(a.empty() && b.size()==n);
    decal::Add(U(b.size()));
    CDecalHandle handles[13];
    std::map<U,std::set<CDecalHandle*>> expires;
    for (U j=0;j<11;++j) {
        auto& values=expires[Tick(d.i,j)];
        for (U k=0;k<Count(d.i,j);++k) values.insert(&handles[Member(d.i,j,k)]);
        auto copy=values;
        decal::Add(U(copy.size()));
        for (auto* p:copy) decal::Add(U(p-handles));
        copy.clear();
        Check(values.size()==std::min(13u,Count(d.i,j)));
    }
    decal::Add(U(expires.size()));
    for (auto& entry:expires) decal::Add(entry.first);
}
} // namespace decalcopy

int main(int argc,char** argv) { return decalcopy::Cases(argc,argv,decalcopy::Test); }
