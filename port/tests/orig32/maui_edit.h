#pragma once
#include "maui_font.h"

namespace maui32 {
inline void PrepareEdit(bool bindings=false) {
    Prepare(bindings);
    PrepareFont();
    Call(0x1086130);
    Call(0xb661b0);
    U type=bvser32::Lookup(0x1569c34);
    Check(type==0x18eae88 && Word(type+8)==0x1ac);
    Check(!std::strcmp(reinterpret_cast<char*>(Call(0x98eb00)),"CMauiEdit"));
    Check(Call(0x98e860)==type && Call(0x98e880)==type && Call(0x995000)==type);
    U local[20]{};
    Check(Call(0x98eb10,{0,P(local)},{0})==P(local));
    Check(local[0]==0x131f4a4);
    local[0]=0;
    Call(0x98eb70,{0,0,0,0,P(local)});
    Check(local[0]==0x131f4a4);
}
inline void FinishEdit() {
    Call(0x10b9570);
    FinishFont();
    Finish();
}
struct Edit : State {
    U root[0x140/4]{},edit[0x1ac/4]{};
    U Self() { return P(edit); }
    U Field(U offset) { return Word(Self()+offset); }
    U Flag(U offset) { return Byte(Self()+offset); }
    void Build() {
        Run("root={} edit={}");
        Construct(P(root),"root",0,"root");
        Root(P(root));
        U value[5]{};
        Global(value,"edit");
        Check(Call(0x98ebc0,{},{Self(),P(value),P(root)})==Self());
        Release(value);
        U ref[2]{};
        Check(Call(0x98e8a0,{0,Self()},{P(ref)})==P(ref));
        Check(Call(0x996040,{},{P(ref)})==Self());
        Check(ref[0]==Self() && ref[1]==0x18eae88 && Field(0x138));
        Check(!std::strcmp(reinterpret_cast<char*>(Self()+0x118),"edit"));
    }
    void End() {
        Call(0x983dc0,{0,P(root)});
        Delete(Self());
        Delete(P(root));
    }
    void Set(const std::string& s) {
        stats32::Text text{};
        stats32::Init(text,s.c_str());
        Call(0x98efe0,{0,P(&text)},{Self()});
        stats32::Take(text);
    }
    void Insert(const std::string& s) {
        stats32::Text text{};
        stats32::Init(text,s.c_str());
        Call(0x990510,{},{Self(),P(&text)});
        stats32::Take(text);
    }
    void Clear() { Call(0x98f150,{0,0,0,0,Self()}); }
    void Maximum(U n) { Call(0x98f200,{},{Self(),n}); }
    void Caret(U n) { Call(0x990e30,{n,Self()}); }
    std::string Text() {
        stats32::Text text{};
        Check(Call(0x98e9c0,{Self(),0,0,0,P(&text)})==P(&text));
        return stats32::Take(text);
    }
    std::string Selected() {
        stats32::Text text{};
        Check(Call(0x9903d0,{0,Self()},{P(&text)})==P(&text));
        return stats32::Take(text);
    }
    void Trace() {
        auto text=Text();
        std::printf("%x %x %x %x %x %x %x %x %x %x %x %x ",
            Field(0x170),Field(0x190),Field(0x194),Field(0x198),Field(0x19c),Field(0x1a0),
            Field(0x17c),Field(0x18c),Field(0x1a8),Flag(0x174),Flag(0x151),Flag(0x1a4));
        std::printf("%x %x %x %x ",Word(0x18ec0c0)==Self()+4,Word(0x18ebfdc)==Self()+4,
            CallSSE(0x98e900,{Self()}),CallSSE(0x98e8e0,{Self()},{P(text.c_str())}));
        Check(bool(Call(0x98ea60,{Self()})&255)==(Field(0x198)!=Field(0x19c)));
        Check(Call(0x98e9f0,{Self()})==Field(0x170) && Call(0x98e8d0,{Self()})==Field(0x1a8));
        Check((Call(0x98ea40,{Self()})&255)==Flag(0x151) && (Call(0x98ea10,{Self()})&255)==Flag(0x174));
        std::printf("[%s|%s]\n",text.c_str(),Selected().c_str());
    }
};
} // namespace maui32
