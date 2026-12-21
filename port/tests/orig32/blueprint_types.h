#pragma once
#include "blueprint.h"

namespace bptest {
using namespace blueprint32;
inline const char* Name(U type) {
    return reinterpret_cast<const char*>(Call(Slot(type,3),{0,type}));
}
inline U Describe(U descriptor,unsigned size) {
    auto t=Lookup(descriptor);
    Check(t && Word(t+8)==size && Name(t)==Name(t));
    Check(Call(0xb5c9c0,{},{P(Name(t))})==t);
    std::printf("%s %d %d%d%d ",Name(t),Word(t+12),bool(Call(Slot(t,6),{0,t})),bool(Word(t+28)),bool(Word(t+20)));
    for (U i=0;i<6;++i) std::printf("%d",bool(Word(t+0x48+i*4)));
    for (U p=Word(t+0x2c);p!=Word(t+0x30);p+=0x14) std::printf(" +%s",Name(Word(p+4)));
    for (U p=Word(t+0x3c);p!=Word(t+0x40);p+=0x14) {
        auto* f=reinterpret_cast<reftest::Type::Field*>(p);
        std::printf(" %s.%s.%d.%s",f->name,Name(P(f->type)),f->flags,f->desc ? f->desc : "-");
    }
    std::puts("");
    return t;
}
inline void CheckObject(U obj,U t) {
    U copy[2]{};
    Call(Slot(obj,1),{0,obj},{P(copy)});
    Check(copy[0]==obj && copy[1]==t && Call(Slot(obj,0),{0,obj})==t);
}
inline void Constructors(U t) {
    U ref[2]{};
    std::vector<U> buffer((Word(t+8)+3)/4);
    Call(Word(t+0x54),{},{P(ref),P(buffer.data())});
    Check(ref[0]==P(buffer.data()) && ref[1]==t);
    CheckObject(ref[0],t);
    Call(Word(t+0x5c),{},{ref[0]});
    Call(Word(t+0x48),{},{P(ref)});
    Check(ref[0] && ref[1]==t);
    CheckObject(ref[0],t);
    Call(Word(t+0x50),{},{ref[0]});
}
inline void Lexical(U type,U obj) {
    U ref[]{obj,type};
    reftest::Text result;
    Call(Slot(type,4),{0,type},{P(&result),P(ref)});
    std::string s(reftest::Data(result),result.size);
    std::printf("%s ",s.substr(s.rfind(", size=")).c_str());
}
inline void ReleaseType(U type) {
    U data[26]{};
    Call(0xb5cb00,{0,P(data)});
    data[0]=Word(type);
    Call(Slot(type,9),{0,P(data)});
    Check(data[2]==Word(type+8));
    Call(Slot(type,2),{0,P(data)},{0});
    Check(!data[15] && !data[16] && !data[17]);
}
} // namespace bptest
