#include "../src/moho/UIEventQueues.h"
#include "uievectors_fixture.h"

namespace eventtest {
struct Native {
    using Queues=Moho::ui::EventQueues;
    using Handler=Moho::UIWindow::Handler;
    Queues q;
    Queues::List sample;
    void Begin(U cap,U n) {
        q.Reserve(cap);
        for (U j=0;j<n;++j) Queues::InsertHandler(sample,j,{Handler::Kind(j%3)});
    }
    U Size(U j) const { return U(q.heads[j].size()); }
    void Assign(U a,U b) { Queues::Assign(q.heads[a],q.heads[b]); }
    void Add(U j,U at,U tag) { Queues::InsertHandler(q.heads[j],at,{Handler::Kind(tag)}); }
    void Resize(U n) { q.Resize(n,sample); }
    void Insert(U at,U n,U j) { q.Insert(at,n,j<q.heads.size()?q.heads[j]:sample); }
    void Erase(U a,U b) { q.Erase(a,b); }
    void Trace() const {
        std::printf("%u[",U(q.heads.capacity()));
        for (auto& list:q.heads) {
            std::printf("%u:",U(list.capacity()));
            for (auto h:list) std::putchar('0'+int(h.kind));
            std::putchar(',');
        }
        std::putchar(']');
    }
    static void Limits() {
        for (int i:{0,1}) {
            try {
                if (i) Moho::SimVectorAppendCapacity<4>(0x3fffffff);
                else Queues().Reserve(0x10000000);
                std::abort();
            } catch (const std::length_error& e) { std::puts(e.what()); }
        }
    }
};
} // namespace eventtest
int main(int argc,char** argv) { return eventtest::Run<eventtest::Native>(argc,argv); }