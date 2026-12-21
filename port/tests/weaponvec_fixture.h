#pragma once
#include "abilityvec_fixture.h"
#include <vector>

namespace weaponvec {
using namespace abilityvec;

inline std::string Id(U i) { return "W\\"+Label(0,i); }

inline U LookupId(const std::string& name) {
    std::printf("find %s\n",name.c_str());
    for (U i=1;i<=4;++i)
        if (name=="w/"+Label(0,i)) return i==3 ? 0 : i==4 ? 1 : i;
    std::abort();
}

inline U Source(U i) { return Code(i)%5; }
inline U Expected(U i,bool loaded) {
    U id=Source(i);
    if (!loaded) return id;
    return id==3 ? 0 : id==4 ? 1 : id;
}

inline void PointerText(const std::string& text,const void* p) {
    if (!p) {
        Check(text=="NULL");
        std::puts("NULL");
        return;
    }
    std::string prefix="[RWeaponBlueprint at 0x";
    Check(text.compare(0,prefix.size(),prefix)==0);
    char* after;
    Check(std::strtoull(text.c_str()+prefix.size(),&after,16)==reinterpret_cast<std::uintptr_t>(p));
    Check(std::string(after)=="]");
    std::puts("[RWeaponBlueprint at <ptr>]");
}

// Arrange a mix of resize, append, insert and in-place range moves. Restore
// the requested order before serializing. The catalog drops ID 3 and
// resolves ID 4 to ID 1, including repeated references across vectors.
template<class D> void Fill(D& d) {
    const U n=Count();
    d.Resize(n);
    for (U i=0;i<n;++i) d.Set(i,Source(i));
    if (n) {
        if (trial%3==0) d.Reserve(n+8);
        U pos=trial%n;
        d.Insert(pos,Source(n));
        for (U i=0;i<=n;++i) d.Expect(i,i==pos ? Source(n) : Source(i-(i>pos)));
        d.Erase(pos);
        d.Append(Source(n));
        d.Expect(n,Source(n));
        d.Resize(n);
    }
    for (U i=0;i<n;++i) d.Expect(i,Source(i));
}
} // namespace weaponvec
