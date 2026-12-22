#pragma once
#include "custom_ai_owners.h"

namespace customaimenu {
using namespace customaiowners;
constexpr U self=0x18f5af8;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Label {
    std::string text;
    static void __stdcall Update(Label* out,U value,U a,U b) {
        Check(!a && !b);
        out->text=Read(value);
    }
};
inline void Setup() {
    bvser32::Redirect();
    HookJump(0xb1b3d0,reinterpret_cast<void*>(Label::Update));
}
struct Menu {
    Menu() {
        std::memset(reinterpret_cast<void*>(self),0,0x98);
        Check(Call(0xc326a0)==self);
    }
    ~Menu() { Call(0xc32480); }
    void Element(U key,U value) { Field(Call(0xc3c0e0,{self+0x38,P(&key)}))=value; }
    void Request(const char* name,U value) {
        S text{};
        stats32::Init(text,name);
        Field(Call(0xc3c290,{0,P(&text)},{self+0x7c}))=value;
        stats32::Take(text);
    }
    void Category(std::initializer_list<U> options) {
        U row[12]{};
        Call(0xc32420,{},{P(row)});
        for (U id:options) Call(0xc3bf10,{0,0,P(row+7),0,0,P(&id)});
        Call(0xc3bfe0,{self,P(row)});
        Call(0xc37530,{},{P(row)});
    }
};
} // namespace customaimenu