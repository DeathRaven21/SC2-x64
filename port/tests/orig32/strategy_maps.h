#pragma once
#include "blueprint_types.h"
#include "../strategymaps_fixture.h"

namespace strategy32 {
using namespace bvser32;
using simarmy::Require;
inline void RegisterMaps() {
    for (U f:{0x1083fe0,0x1085720,0xb661b0}) Call(f);
}
inline void FinishMaps() {
    Call(0x10b8e40);
    Call(0x10b6b70);
}

struct Tree {
    U words[3]{};
    U type,clear,next;
    U Address() { return P(words); }
    void Init(U descriptor,U cleanup,U advance) {
        type=Lookup(descriptor);
        clear=cleanup;
        next=advance;
        Require(type!=0);
        U root=words[1]=Call(0x5167b0);
        *reinterpret_cast<unsigned char*>(root+0x2d)=1;
        Word(root)=Word(root+4)=Word(root+8)=root;
    }
    void Destroy() {
        Call(clear,{0,Address()},{Word(words[1]+4)});
        Call(0xbbc8a0,{},{words[1]});
    }
    template<class T> void Check(const std::map<std::string,T>& expected) {
        Require(words[2]==expected.size());
        U node=Word(words[1]);
        for (const auto& pair:expected) {
            const auto& key=*reinterpret_cast<const reftest::Text*>(node+12);
            Require(std::string(reftest::Data(key),key.size)==pair.first);
            Require(*reinterpret_cast<const T*>(node+40)==pair.second);
            Call(next,{0,0,P(&node)});
        }
        Require(node==words[1]);
        bptest::Lexical(type,Address());
    }
};
} // namespace strategy32
