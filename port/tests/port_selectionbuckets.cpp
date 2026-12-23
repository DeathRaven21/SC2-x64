#include "../src/moho/SelectionBuckets.h"
#include "selectionbuckets_fixture.h"
#include <cstring>

namespace selectionbuckets {
using namespace Moho;
struct Host {
    UserEntity raw[targets];
    SelectionBuckets data;
    void Hits(U at,U count) {
        gpg::fastvector_n<void*,100> hits;
        void* added[]{raw+3,raw+1,raw+4};
        for (U i=0;i<4;++i) {
            void* hit=raw+i;
            hits.InsertRange(hits.end(),&hit,&hit+1);
        }
        hits.InsertRange(hits.begin()+at,added,added+count);
        Check(hits.size()==4+count);
        for (auto* p:hits) Put(static_cast<UserEntity*>(p)-raw);
    }
    WeakLink* Head(U i) { return raw[i].mWeakHead; }
    WeakLink* Next(WeakLink* link) { return link->mNext; }
    const WeakLink* Link(U row,U i) {
        auto& set=data[row].units;
        auto it=set.find(raw+i);
        return it==set.end() ? nullptr : &it->second;
    }
    U Mask(const UserSelection& set) {
        U result=0;
        for (auto& [key,ref]:set) {
            U id=key-raw;
            Check(id<targets && (!ref.Get() || ref.Get()==key));
            result|=(ref.Get()?0x101u:1u)<<id;
        }
        return result;
    }
    U Row(U row) { return Mask(data[row].units); }
    U Size() { return data.Size(); }
    U Capacity() { return data.Capacity(); }
    void Reserve(U n) { data.Reserve(n); }
    void Resize(U n) { data.Resize(n); }
    void Add(U i,U id) { data.Add(i+1,raw[id]); }
    void Insert(U pos,U n,U from) { data.Insert(pos,n,data[from]); }
    void Erase(U begin,U end) { data.Erase(begin,end); }
    void Copy(U i,U j) {
        auto a=data[i],b=data[j];
        Put(Mask(a.units));
        Put(Mask(b.units));
        b=a;
        a.units.clear();
        Put(Mask(b.units));
    }
    void Expire(U i) { WEAK_InvalidateAll(raw[i].mWeakHead); }
    U First() { return Mask(data.First()); }
    void Release(bool) {
        data=SelectionBuckets{};
        Check(!Size() && !Capacity());
        for (auto& entity:raw) Check(!entity.mWeakHead);
    }
};

void Limits() {
    SelectionBuckets rows;
    rows.Resize(1);
    bool caught=false;
    try { rows.Insert(0,0x15555555u,rows[0]); }
    catch (const std::length_error& err) { caught=!std::strcmp(err.what(),"vector<T> too long"); }
    Check(caught && rows.Size()==1);
    caught=false;
    try { rows.Reserve(0x15555556u); }
    catch (const std::length_error& err) { caught=!std::strcmp(err.what(),"vector<T> too long"); }
    Check(caught && rows.Size()==1);
}
} // namespace selectionbuckets
int main(int argc,char** argv) {
    selectionbuckets::Limits();
    return selectionbuckets::Run<selectionbuckets::Host>(argc,argv);
}
