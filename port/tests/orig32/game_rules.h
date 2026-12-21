#pragma once
#include "blueprint.h"
#include <string>

namespace rules32 {
using namespace blueprint32;
inline U RegisterRules() {
    Call(0x106a310);
    auto t=Lookup(0x1535524);
    Check(t==0x18d32a8 && Word(t+8)==4);
    return t;
}

// Keep the original CompleteObjectLocator before the mock vtable. The
// reference helper at 0x54e250 reads it via the original typeid operator.
struct Rules : Spec {
    U methods[65]{};
    U ref[2]{};
    U reply=0;
    std::string resolved,lookup,replacement;
    int finds=0,resolves=0;
    static U __thiscall Find(Rules* self,stats32::Text* text) {
        self->lookup.assign(text->c_str(),text->size);
        ++self->finds;
        return self->reply;
    }
    static bool __thiscall Resolve(Rules* self,stats32::Text* text) {
        self->resolved.assign(text->c_str(),text->size);
        ++self->resolves;
        if (!self->replacement.empty())
            Call(0x405770,{0,P(text)},{P(self->replacement.data()),U(self->replacement.size())});
        return !self->replacement.empty();
    }
    explicit Rules(unsigned offset) {
        methods[0]=Word(0x135eaf0);
        vt=methods+1;
        vt[6]=P(reinterpret_cast<void*>(Next));
        vt[54]=P(reinterpret_cast<void*>(Fetch));
        vt[53]=P(reinterpret_cast<void*>(Resolve));
        Check(offset<256 && !(offset%4));
        vt[offset/4]=P(reinterpret_cast<void*>(Find));
        ref[0]=P(this);
        ref[1]=Lookup(0x1535524);
        Check(ref[1] && Call(0xefe5ac,{},{P(this)})==0x1535524);
    }
    Rules(const Rules&)=delete;
    void Bind(bvser32::Writer& out) { Call(0xb67050,{P(ref),0,0,0,0,P(&out)}); }
    void Bind(bvser32::Reader& in) { Call(0xb668c0,{0,0,0,0,0,P(&in)},{P(ref)}); }
};
} // namespace rules32
