#pragma once
#include "aniresource.h"
#include "../scm_fixture.h"

namespace scm32 {
using ani32::Word;
using ani32::Ref;
using scmtest::Check;
using scmtest::file;
using U=uint32_t;

inline void Prepare() {
    ani32::Setup();
    anires::input=&file;
    Call(0x10671c0);
    Call(0x10671e0);
    Call(0x1064720);
}

struct Resource {
    Ref handle{};
    U mesh=0,skeleton=0,header=0;
    bool Load(const std::string& path) {
        Check(Call(0x5d8840,{},{P(&handle),P(path.c_str())})==P(&handle));
        if (!handle.ptr) return false;
        mesh=P(handle.ptr);
        skeleton=Word(mesh+0x2c);
        header=Word(mesh+0x24);
        Check(mesh==Word(mesh) && Word(mesh+4)==P(handle.control));
        Check(handle.control->strong==1 && handle.control->weak==2);
        Check(Word(skeleton)==0x135ec04 && Word(skeleton+4)==mesh);
        Check(path==reinterpret_cast<stats32::Text*>(mesh+8)->c_str());
        Check(path==reinterpret_cast<stats32::Text*>(skeleton+0x28)->c_str());
        Check(!std::memcmp(reinterpret_cast<void*>(header),file.data(),file.size()));
        return true;
    }
    int Find(const char* name) { return int(Call(0x5ed6a0,{skeleton},{P(name)})); }
    std::vector<int> Children(int i) {
        stats32::Vector<int> v{};
        Check(Call(0x5ed730,{},{skeleton,P(&v),U(i)})==P(&v));
        std::vector<int> out;
        if (v.begin) {
            out.assign(v.begin,v.end);
            Call(0xbbc8a0,{},{P(v.begin)});
        }
        return out;
    }
    void Drop() {
        Call(0x5d74e0,{P(&handle)});
        handle={};
        mesh=skeleton=header=0;
    }
};
} // namespace scm32
