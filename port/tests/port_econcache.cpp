#include "../src/moho/EconomyTextCache.h"
#include "econcache_fixture.h"
#include <iterator>

namespace econcache {
using namespace Moho;
struct Native {
    draw::EconomyTextCache q;
    static UserUnit* Key(U k) { return reinterpret_cast<UserUnit*>(std::uintptr_t(k)); }
    static draw::EconomyTextEntry Decode(const Entry& v) {
        return {v.duration,v.elapsed,Key(v.unit),reinterpret_cast<CMauiFloatText*>(std::uintptr_t(v.label))};
    }
    static void Show(const draw::EconomyTextEntry& v) {
        Print({v.duration,v.elapsed,U(std::uintptr_t(v.unit)),U(std::uintptr_t(v.label))});
    }
    U Size() const { return U(q.entries.size()); }
    auto At(U index) { return std::next(q.entries.begin(),index); }
    void Get(U key,const Entry& v) {
        auto& ref=q.Get(Key(key));
        Show(ref);
        ref=Decode(v);
    }
    void Insert(U key,const Entry& v,U pos) {
        auto it=q.Insert(At(pos),{Key(key),Decode(v)});
        Check(it->first==Key(key));
        Show(it->second);
    }
    void Find(U key) {
        auto show=[&](auto it) {
            if (it==q.entries.end()) std::printf("*");
            else std::printf("%x:",U(std::uintptr_t(it->first)));
        };
        auto [first,last]=q.entries.equal_range(Key(key));
        Check(first==q.entries.lower_bound(Key(key)));
        show(first);show(last);show(q.Find(Key(key)));
    }
    U Remove(U k) { return U(q.Erase(Key(k))); }
    void Erase(U index) { auto it=q.Erase(At(index));Check(it==At(index)); }
    void Erase(U first,U last) { auto it=q.Erase(At(first),At(last));Check(it==At(first)); }
    void Trace() {
        std::printf(" %x:",Size());
        for (auto& [k,e]:q.entries) { std::printf("%x=",U(std::uintptr_t(k)));Show(e); }
    }
    void Clear() { q.Clear(); }
    static void Limits() {
        Native h;
        try { h.q.Erase(h.q.entries.end());std::abort(); }
        catch (const std::out_of_range& e) { std::puts(e.what()); }
        h.q.CheckSize(0x0cccccca);
        try { h.q.CheckSize(0x0ccccccb);std::abort(); }
        catch (const std::length_error& e) { std::puts(e.what()); }
        // The upper half of native unit addresses must survive map lookup.
        auto* a=reinterpret_cast<UserUnit*>(0x100001234ull);
        auto* b=reinterpret_cast<UserUnit*>(0x200001234ull);
        h.q.Get(a).unit=a;h.q.Get(b).unit=b;
        Check(h.Size()==2 && h.q.Get(a).unit==a && h.q.Get(b).unit==b);
    }
};
} // namespace econcache
int main(int argc,char** argv) { return econcache::Cases<econcache::Native>(argc,argv); }
