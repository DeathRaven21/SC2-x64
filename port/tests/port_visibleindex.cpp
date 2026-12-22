#include "UserEntityInsert.h"
#include "visibleindex_fixture.h"
#include <cstring>
#include <iterator>

namespace visibleindex {
using namespace Moho;
struct Native {
    UserEntity entities[8];
    UserEntityMap index;
    U Target(UserEntity* entity) const { return entity?U(entity-entities)+1:0; }
    U Size() const { return U(index.size()); }
    void Add(U id,U target) {
        auto [it,added]=InsertUserEntity(index,id,target?entities+target-1:nullptr);
        Check(it->first==id && index.lower_bound(id)==it);
        Inserted(added,Target(it->second));
    }
    auto At(U i) { return std::next(index.begin(),i); }
    void Next(UserEntityMap::iterator it) const {
        if (it==index.end()) std::printf(" -");
        else Item(it->first,Target(it->second));
    }
    void Erase(U i) { Next(index.erase(At(i))); }
    void Remove(U first,U last) { Next(index.erase(At(first),At(last))); }
    void Trace() const {
        std::printf(" [%u]",Size());
        for (auto it=index.rbegin();it!=index.rend();++it) Item(it->first,Target(it->second));
    }
    static void Limit() {
        CheckUserEntitySize(0x1ffffffd);
        try { CheckUserEntitySize(0x1ffffffe); Check(false); }
        catch (const std::length_error& e) { Check(!std::strcmp(e.what(),"map/set<T> too long")); }
    }
};
} // namespace visibleindex
int main(int argc,char** argv) { return visibleindex::Run<visibleindex::Native>(argc,argv); }
