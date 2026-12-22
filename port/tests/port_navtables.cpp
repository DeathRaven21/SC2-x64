#include "navtables_fixture.h"
#include "../src/moho/NavigationPathSlots.h"
#include <string>

namespace navtables {
using namespace Moho;
using Route=std::shared_ptr<U>;
struct Native {
    Route routes[types];
    U waves[types]{};
    Native() {
        for (U i=0;i<types;++i) {
            waves[i]=i+1;
            routes[i]=std::make_shared<U>(i+1);
        }
    }
    void Table(const Trial& d) {
        std::vector<U> slots;
        std::deque<unsigned> freed;
        std::vector<unsigned> order;
        auto reset=[&] { detail::ResetPathSlots(slots,freed);order.clear(); };
        auto dump=[&] {
            Out(order.size());Out(order.empty());Out(slots.capacity());
            for (auto id:order) { Out(id);Out(slots[id]); }
            Out(0);
        };
        reset();dump();
        U n=d.n+4;
        for (U j=0;j<n+3;++j) {
            if (j==n) {
                for (U id:{3u,1u,2u}) detail::RetireNavigationEntry(order,freed,id);
                dump();
            }
            U id=j==n ? 1u:freed.empty()?U(slots.size()):freed.front();
            Check(detail::ClaimPathSlot(slots,freed,id));
            slots[id]=j+11;
            order.push_back(id);
            Out(id);
            Out(detail::ClaimPathSlot(slots,freed,id));
        }
        dump();reset();dump();
    }
    void Counts() const { for (auto& r:routes) Out(r.use_count()); }
    template<class T> void Fill(const Trial& d,T* objects) {
        constexpr bool shared=std::is_same_v<T,Route>;
        struct Record { T object; U next,prev; };
        std::vector<Record> v;
        Check(detail::InitializeNavigationStorage(v));
        Check(v.size()==1 && !v.front().next && !v.front().prev);
        std::vector<Record>().swap(v);
        for (U j=0;j<d.n;++j) {
            auto token=d.data[j],offset=d.alias[j];
            detail::InsertNavigationRecord(v,d.at[j],offset==j?
                Record{token?objects[token-1]:T{},j+1,~j}:v[offset]);
            Out(v.capacity());
            if (shared) Counts();
        }
        {
            auto copy=v;
            if (shared) Counts();
            for (const auto& e:copy) {
                Out(e.object?*e.object:0);
                Out(e.next);Check(e.prev==~(e.next-1));
            }
        }
        if (shared) Counts();
        if (d.n>=4) v.erase(v.begin()+1,v.begin()+3);
        for (const auto& e:v) { Out(e.object?*e.object:0);Out(e.next); }
        Counts();
        v.clear();
        Counts();
    }
    void Buffer(const Trial& d,bool shared) {
        U* pointers[types]{};
        for (U j=0;j<types;++j) pointers[j]=waves+j;
        if (shared) Fill(d,routes);
        else Fill(d,pointers);
    }
    static void Limits() {
        Check(SimVectorCount<12>(0x15555555)==0x15555555);
        try {
            (void)SimVectorAppendCapacity<12>(0x15555555);
            std::abort();
        } catch (const std::length_error& e) { Check(std::string(e.what())=="vector<T> too long"); }
    }
};
} // namespace navtables
int main(int argc,char** argv) { return navtables::Run<navtables::Native>(argc,argv); }
