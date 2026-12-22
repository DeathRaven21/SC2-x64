#include "lightstorage_fixture.h"
#include "../src/moho/NavigationIndexHandles.h"
#include <cstring>

namespace lightstorage {
using namespace Moho;
struct Tag : NavigationLink {
    U id=0;
    Tag() : NavigationLink(nullptr) {}
};
struct Native {
    NavigationIndexHandles handles;
    Tag tags[160];
    U Allocate(U id) {
        tags[id].id=id;
        return handles.Add(tags[id]);
    }
    void Release(U id) { handles.Remove(id);Check(!handles.Find(id)); }
    void Snapshot() {
        auto& data=handles.storage;
        Show(U(data.slots.size()));Show(U(data.slots.capacity()));
        for (U id=0;id<data.slots.size();++id) {
            auto& s=data.slots[id];
            Show(s.prev);Show(s.next);
            auto* link=handles.Find(id);
            Show(link?static_cast<Tag*>(link)->id:0);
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
        std::vector<DynamicLightStorage::Slot> slots;
        for (U i=0;i<21;++i) {
            std::size_t at=trial%3?(trial+i*7)%(i+1):i;
            DynamicLightStorage::Slot item{tags+i,i,i*43};
            auto it=InsertLightRecord<12>(slots,at,i&&i%3==0?slots[i/2]:item);
            Show(U(it-slots.begin()));Show(U(slots.capacity()));
        }
        for (auto s:slots) {
            Show(U(static_cast<Tag*>(s.data)-tags));Show(s.prev);Show(s.next);
        }
    }
    void Finish(U) {}
    static void Limits() {
        try { SimVectorAppendCapacity<12>(0x15555555); }
        catch (const std::length_error& e) {
            Check(!std::strcmp(e.what(),"vector<T> too long"));return;
        }
        std::abort();
    }
};
} // namespace lightstorage
int main(int argc,char** argv) { return lightstorage::Cases<lightstorage::Native>(argc,argv); }
