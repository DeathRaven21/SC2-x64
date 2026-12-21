#include "../src/moho/Entity.h"
#include "../src/moho/EntityDB.h"
#include "dbhelpers_fixture.h"
#include <iterator>

namespace dbhelpers {
using namespace Moho;
struct Native {
    Entity objects[4];
    EntityDB db;
    void Append(U i) {
        auto e=std::make_unique<Entity>();
        e->mConstant.mEntity.value=i;
        db.mDeferred.push_back(std::move(e));
    }
    void First() {
        auto start=db.mDeferred.begin();
        Show(start!=db.mDeferred.end());
        if (start!=db.mDeferred.end()) Check((*start)->mConstant.mEntity.value==0);
    }
    U Size() const { return U(db.mIds.size()); }
    void AddPool(U key,U n) {
        auto& pool=db.mIds[key];
        while (n--) pool.Allocate();
        pool.Release(0);
        pool.Update();
    }
    void Pools() {
        Show(Size());
        for (auto it=db.mIds.end();it!=db.mIds.begin();) {
            --it;
            Show(it->first);
            Show(it->second.mNextId);
        }
    }
    void Erase(U index) {
        auto it=std::next(db.mIds.begin(),index);
        Show(it->first);
        it=db.mIds.erase(it);
        Show(it!=db.mIds.end());
        if (it!=db.mIds.end()) Show(it->first);
    }
    void Insert(U index,U owner,U first,U second,U handle) {
        EntityDB::Record value{int(first),int(second),{},int(handle)};
        if (owner<4) value.entity.Set(objects+owner);
        db.mHeap.insert(db.mHeap.begin()+index,value);
        Check(db.mHeap.size()==handle+1);
    }
    void Copy(U index,U source) {
        db.mHeap.insert(db.mHeap.begin()+index,db.mHeap[source]);
    }
    void Cleanup(U i) {
        U key=i*17;
        auto& pool=db.mIds[key];
        pool.Allocate();
        pool.Release(0);
        pool.Update();
        if (i&1) pool.mReleased.EnsureBounds(0,257);
        {
            auto pair=std::make_pair(key,pool);
            Show(U(pair.second.mReleased.mWords.size()));
        }
        decltype(db.mIds){}.swap(db.mIds);
        db.mDeferred.clear();
        Show(U(db.mIds.size()+db.mDeferred.size()));

        auto* e=objects+i%4;
        auto* old=e->mWeakHead;
        {
            ScopedWeakPtr<Entity> a(e),b(e);
            Check(e->mWeakHead==&b && b.mNext==&a);
            a.Set(nullptr);
            Check(e->mWeakHead==&b && b.mNext==old);
        }
        Check(e->mWeakHead==old);
        decltype(db.mHeap){}.swap(db.mHeap);
        for (auto& entry:objects) Check(!entry.mWeakHead);
        EntityDB empty;
        Check(empty.mHeap.empty() && empty.mIndices.empty());
        Show(U(empty.mFree));
    }
    void Records() {
        U assigned[4]{};
        for (auto& row:db.mHeap) {
            auto* e=row.entity.Get();
            U i=e ? U(e-objects):4;
            if (e) {
                Check(i<4);
                ++assigned[i];
            }
            Show(U(row.first));Show(U(row.second));Show(i);Show(U(row.handle));
        }
        for (U i=0;i<4;++i) {
            U count=0;
            auto** head=&objects[i].mWeakHead;
            for (auto* p=*head;p;p=p->mNext) {
                Check(p->mOwner==head && ++count<=assigned[i]);
                bool present=false;
                for (auto& row:db.mHeap) if (&row.entity==p) present=true;
                Check(present);
            }
            Check(count==assigned[i]);
            Show(count);
        }
    }
};
} // namespace dbhelpers
int main(int argc,char** argv) { return dbhelpers::Run<dbhelpers::Native>(argc,argv); }
