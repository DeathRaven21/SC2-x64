#pragma once
#include "custom_ai_options.h"
#include "../customaiowners_fixture.h"

namespace customaiowners {
using customaioptions::Tree;
using customaioptions::StringCall;
using bvser32::Slot;
inline U& Field(U p) { return bvser32::Word(p); }
using S=stats32::Text;

inline void Set(U p,const std::string& s) { Call(0x405770,{0,p},{P(s.data()),U(s.size())}); }
inline std::string Read(U p) {
    const auto& s=*reinterpret_cast<S*>(p);
    return std::string(s.c_str(),s.size);
}
inline void SetValue(U option,const std::string& text) {
    S value{};
    value.capacity=15;
    Set(P(&value),text);
    U words[7]{};
    std::memcpy(words,&value,sizeof(words));
    Call(0xc3ca60,{0,option},{words[0],words[1],words[2],words[3],words[4],words[5],words[6]});
}
inline Tree Strings(U p) { return {p,0xc3d150,0xc3ead0,0xc423a0,0xc42400,0xc3ee40,0xc3ee20}; }
inline void Release(U kind,U p) {
    switch (kind) {
    case 0:Call(0xc3c570,{},{p});break;
    case 1:
        Call(0xc3cc80,{},{p+0xcc});
        Call(0x4034a0,{0,p+0xa8});
        Call(0x4034a0,{0,p+0x8c});
        Call(0xc31f90,{},{p+0x44});
        Call(0xc37960,{},{p});
        break;
    case 2:Call(0xc3c840,{},{p});break;
    case 3:Call(0xc3c980,{},{p});break;
    }
}

struct Option {
    static constexpr U init[]={0xc3c4e0,0xc3c710,0xc3c7c0,0xc3c8f0};
    static constexpr U copy[]={0xc37630,0,0xc37710,0xc377e0};
    static constexpr U name[]={0x5c,0x8c,0x48,0x60};
    U words[0xd8/4]{};
    U kind;
    U Address() { return P(words); }
    explicit Option(U type) : kind(type) {
        U p=Address();
        Check(Call(init[type],{},{p})==p);
        Check(Field(p)==0x13b1290+type*12);
        Check(Read(p+12).empty() && Read(p+40).empty());
        Check(Read(p+name[type]).empty() && Read(p+name[type]+28).empty());
        Check(!Field(p+name[type]+72));
    }
    Option(const Option& other) : kind(other.kind) {
        Check(kind!=1);
        Check(Call(copy[kind],{0,P(other.words)},{Address()})==Address());
    }
    Option& operator=(const Option&)=delete;
    ~Option() { Release(kind,Address()); }
};
} // namespace customaiowners