#include "mauiwheelvec_fixture.h"
#include "../src/moho/MauiWheelVector.h"

namespace wheelvec {
using namespace Moho;
template<bool vertex>
struct Native {
    using T=std::conditional_t<vertex,wheel::Vertex,wheel::Layer>;
    static constexpr U width=sizeof(T);
    std::vector<T> rows;
    U Size() const { return U(rows.size()); }
    U Capacity() const { return U(rows.capacity()); }
    void* At(U pos) { return &rows[pos]; }
    void Insert(U pos,const void* source,bool) {
        T local;
        std::memcpy(&local,source,width);
        auto* item=&local;
        for (auto& entry:rows) if (&entry==source) item=&entry;
        auto& entry=wheel::Insert(rows,pos,*item);
        Check(&entry==At(pos));
    }
    static void Limits() {
        constexpr U limit=0xffffffffu/width;
        Check(SimVectorAppendCapacity<width>(limit-1)==limit);
        try { SimVectorAppendCapacity<width>(limit);Check(false); }
        catch (const std::length_error& e) { Check(!std::strcmp(e.what(),"vector<T> too long")); }
    }
};
} // namespace wheelvec
int main(int argc,char** argv) { return wheelvec::Cases<wheelvec::Native>(argc,argv); }
