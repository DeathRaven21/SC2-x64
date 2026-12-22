#include "lightstorage_fixture.h"
#include "../src/moho/DynamicLightStorage.h"
#include <cstring>
#include <iterator>

namespace lightstorage {
using namespace Moho;
struct Native {
    DynamicLightStorage data;
    U tags[160]{};
    U Allocate(U id) { return data.Allocate(&tags[id]); }
    void Release(U id) { data.Release(id); }
    void Snapshot() {
        Show(U(data.slots.size())); Show(U(data.slots.capacity()));
        for (U id=0;id<data.slots.size();++id) {
            auto& s=data.slots[id];
            Show(s.prev); Show(s.next);
            Show(data.Active(id)?U(static_cast<U*>(s.data)-tags):0);
        }
        Show(U(data.free.size()));
        for (U id:data.free) Show(id);
        Show(U(data.index.size()));
        for (auto& [id,it]:data.index) {
            Check(*it==id);
            Show(id);
        }
        for (auto it=data.index.rbegin();it!=data.index.rend();++it) Show(it->first);
    }
    void Containers(U trial) {
        auto& q=data.free;
        auto& m=data.index;
        for (U i=0;i<18;++i) {
            U id=201+(trial+13*i)%11;
            auto at=i&1?q.end():q.begin();
            auto it=q.insert(at,id);
            auto p=m.insert(m.begin(),{id,it});
            Show(p->first);
            Show(U(std::distance(q.begin(),p->second)));
        }
        auto end=m.erase(std::next(m.begin()),std::prev(m.end()));
        Show(end->first); Show(U(m.size()));
        auto p=q.erase(std::next(q.begin()));
        Show(*p); Show(U(q.size()));
        std::vector<DynamicLightStorage::Slot> slots;
        for (U i=0;i<21;++i) {
            std::size_t at=(trial+i*7)%(i+1);
            DynamicLightStorage::Slot item{tags+i,i,i*43};
            auto it=InsertLightRecord<12>(slots,at,i&&i%3==0?slots[i/2]:item);
            Show(U(it-slots.begin()));
            Show(U(slots.capacity()));
        }
        for (auto s:slots) {
            Show(U(static_cast<U*>(s.data)-tags)); Show(s.prev); Show(s.next);
        }
    }
    void Finish(U) {}
    static void Limits() {
        using Table=DynamicLightStorage;
        Table::CheckFreeCount(0x3ffffffe);
        Table::CheckIndexCount(0x1ffffffd);
        auto test=[](auto fn,U n,const char* name) {
            try { fn(n); } catch(const std::length_error& e) {
                Check(!std::strcmp(e.what(),name));
                return;
            }
            std::abort();
        };
        test(Table::CheckFreeCount,0x3fffffff,"list<T> too long");
        test(Table::CheckIndexCount,0x1ffffffe,"map/set<T> too long");
        test(SimVectorAppendCapacity<12>,0x15555555,"vector<T> too long");
    }
};
} // namespace lightstorage

int main(int argc,char** argv) { return lightstorage::Cases<lightstorage::Native>(argc,argv); }