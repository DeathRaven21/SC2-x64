#pragma once
#include "statvalues.h"
#include "classic_locale.h"
#include <cwchar>
#include <deque>
#include <vector>

// Minimal immutable wxString storage for original game functions. The
// synthetic backend never constructs wx application or native window objects.
namespace scrwx {
using U=uint32_t;
struct Point { int x,y; };
struct Size { int width,height; };
struct String { const wchar_t* text; };
inline U& W(U p) { return *reinterpret_cast<U*>(p); }
template<class T> inline void* Fn(T p) { return reinterpret_cast<void*>(p); }
inline void Set(U address,void* p) { W(address)=P(p); }
inline std::string Read(const stats32::Text& t) { return std::string(t.c_str(),t.size); }
inline std::deque<std::vector<U>> storage;
inline const wchar_t* Keep(const wchar_t* s) {
    if (!s) s=L"";
    U n=U(std::wcslen(s));
    auto& mem=storage.emplace_back(3+(n+2)/2);
    mem[0]=~0u;
    mem[1]=mem[2]=n;
    auto* text=reinterpret_cast<wchar_t*>(mem.data()+3);
    std::memcpy(text,s,(n+1)*sizeof(wchar_t));
    return text;
}
inline String* __thiscall MakeString(String* self,const wchar_t* s,U first,U count) {
    if (first || count!=U(-101)) std::abort();
    self->text=Keep(s);
    return self;
}
inline void Prepare() {
    stats32::PrepareValues();
    HookJump(0xcbef10,Fn(MakeString));
}
inline void __thiscall Empty(U) {}
} // namespace scrwx
