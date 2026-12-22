#include "../src/moho/AiResourceStorage.h"
#include "reskeys_fixture.h"

namespace reskeys {
using namespace Moho;
struct Native {
    AiResourceTypeManager manager;
    resource::Keys keys;
    std::deque<EntId> pending;
    void Set(U k,float value) { manager.mStored.emplace(ESkirmishResourceType(k),value); }
    void Insert(U pos,U k) {
        resource::Insert(keys,pos,ESkirmishResourceType(k));
        Emit(U(keys.capacity()));
    }
    void Sort(U depth) {
        resource::Sort(keys,manager,int(depth));
        for (auto k:keys) Emit(U(k));
    }
    void Append(U id) { resource::Append(pending,{id}); }
    void Pop() {
        Emit(pending.front().value);
        pending.pop_front();
    }
    void Drain() { while (!pending.empty()) Pop(); }
    static void Limits() {
        Check(SimVectorAppendCapacity<4>(0x3ffffffe)==0x3fffffff);
        try { SimVectorAppendCapacity<4>(0x3fffffff);std::abort(); }
        catch (const std::length_error& e) { Check(!std::strcmp(e.what(),"vector<T> too long")); }
        resource::CheckPendingSize(0x3ffffff7);
        try { resource::CheckPendingSize(0x3ffffff8);std::abort(); }
        catch (const std::length_error& e) { Check(!std::strcmp(e.what(),"deque<T> too long")); }
    }
};
} // namespace reskeys

int main(int argc,char** argv) {
    return reskeys::Cases<reskeys::Native>(argc,argv);
}
