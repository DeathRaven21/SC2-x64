#include "navregistry_fixture.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/NavigationRegistry.h"
#include <string>

namespace navregistry {
using namespace Moho;
using Group=std::shared_ptr<NavigationGroup>;
struct Native {
    Group groups[types];
    U agents[types]{};
    Native() {
        for (U i=0;i<types;++i) {
            groups[i]=std::make_shared<NavigationGroup>();
            groups[i]->mState.mId=agents[i]=i+1;
        }
    }
    void Release() {
        for (auto& g:groups) {
            Check(g.use_count()==1);
            std::weak_ptr<NavigationGroup> borrowed=g;
            g.reset();
            Out(bool(g));Out(!borrowed.expired());
        }
    }
    void Table(const Trial& d) {
        std::vector<U> entries;
        std::vector<unsigned> order;
        std::deque<unsigned> freed;
        Check(detail::InitializeNavigationStorage(entries));
        Out(detail::InitializeNavigationStorage(entries,1u));
        Out(entries.front());
        U n=d.n+4;
        for (U j=0;j<n+2;++j) {
            if (j==n) {
                detail::RetireNavigationEntry(order,freed,3);
                detail::RetireNavigationEntry(order,freed,1);
            }
            U id=detail::RegisterNavigationEntry(entries,freed,order,27u+j);
            Out(id);Check(entries[id]==27+j);
        }
        for (auto id:order) Out(id);
        Out(0);
    }
    void List(const Trial& d) {
        std::vector<NavigationAgent*> list;
        for (U n:{d.n,17u,0u,3u,d.n+1}) { list.reserve(n);Out(list.capacity()); }
    }
    void Counts() const { for (auto& g:groups) Out(g.use_count()); }
    template<class T> void Fill(const Trial& d,T* objects) {
        constexpr bool shared=std::is_same_v<T,Group>;
        using Record=std::pair<T,U>;
        std::vector<Record> v;
        Check(detail::InitializeNavigationStorage(v));
        Check(v.size()==1 && !v.front().second);
        std::vector<Record>().swap(v);
        for (U j=0;j<d.n;++j) {
            auto token=d.data[j],offset=d.alias[j];
            detail::InsertNavigationRecord(v,d.at[j],offset==j?
                Record{token?objects[token-1]:T{},j+1}:v[offset]);
            Out(v.capacity());
            if (shared) Counts();
        }
        {
            auto copy=v;
            if (shared) Counts();
            for (const auto& e:copy) {
                if constexpr (shared) Out(e.first?e.first->mState.mId:0);
                else Out(e.first?*e.first:0);
                Out(e.second);
            }
        }
        if (shared) Counts();
        v.clear();
        Counts();
    }
    void Buffer(const Trial& d,bool shared) {
        U* pointers[types]{};
        for (U j=0;j<types;++j) pointers[j]=agents+j;
        if (shared) Fill(d,groups);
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
} // namespace navregistry
int main(int argc,char** argv) { return navregistry::Run<navregistry::Native>(argc,argv); }
