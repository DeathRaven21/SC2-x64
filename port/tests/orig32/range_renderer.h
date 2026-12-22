#pragma once
#include "bvser.h"
#include "statvalues.h"
#include <vector>

namespace range32 {
using bvser32::Word;
using U=unsigned;

inline void __stdcall Construct(U base,U stride,U n,U init,U) {
    for (U i=0;i<n;++i) Call(init,{0,base+stride*i});
}
inline void __stdcall Destroy(U base,U stride,U n,U destroy) {
    while (n) Call(destroy,{0,base+stride*(--n)});
}
inline void Prepare() {
    HookJump(0xeffe61,reinterpret_cast<void*>(Construct));
    HookJump(0xeff91a,reinterpret_cast<void*>(Destroy));
}
struct Renderer {
    alignas(16) U storage[0x174/4]{};
    U address=P(storage);
    Renderer() {
        if (Call(0x9f0370,{},{address})!=address || Word(address)!=0x1394f40) std::abort();
    }
    ~Renderer() { if (address) Call(0x9f04a0,{0,address}); }
    U Head() const { return Word(address+8); }
    U Size() const { return (Word(address+0x18)-Word(address+0x14))/0x90; }
    U At(U at) const { return Word(address+0x14)+at*0x90; }
    U Filter(U index) const {
        U p=Word(Head());
        while (index--) Call(0x9f5040,{0,0,P(&p)});
        return p;
    }
    static std::string Name(U p) {
        auto& text=*reinterpret_cast<const stats32::Text*>(p);
        return {text.c_str(),text.size};
    }
    static void Init(stats32::Text& value,const std::string& name) {
        value.capacity=15;
        Call(0x405770,{0,P(&value)},{P(name.data()),U(name.size())});
    }
    void Select(const std::vector<std::string>& names) {
        std::vector<stats32::Text> records(names.size());
        for (U j=0;j<names.size();++j) Init(records[j],names[j]);
        U first=P(records.data()),last=first+28*names.size();
        U vector[]{0,first,last,last};
        Call(0x9f17e0,{},{address,P(vector)});
        for (auto& text:records) Call(0x4034a0,{0,P(&text)});
    }
};
} // namespace range32
