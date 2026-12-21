#pragma once
#include "scm_resource.h"
#include "../animcontrol_fixture.h"

namespace anim32 {
using scm32::Word;
using scmtest::Check;
using U=uint32_t;

struct Clip {
    U data[13]{},p=P(data);
    explicit Clip(const std::string& path) {
        anires::input=&scatest::file;
        Check(Call(0x5d9dd0,{p})==p);
        Check(Call(0x5d9e90,{0,0,0,0,0,p},{P(path.c_str())})&255);
        anires::input=&scmtest::file;
        Check(data[11] && data[12]==data[11]+Word(data[11]+28));
    }
    ~Clip() { Call(0x5d9e00,{},{p}); }
};
struct Mesh : scm32::Resource {
    explicit Mesh(const std::string& path) { Check(Load(path)); }
    ~Mesh() { Drop(); }
};
inline void Init(U p,const Clip& clip,Mesh& mesh,U mode) {
    ++mesh.handle.control->strong;
    Check(Call(0xb31420,{},{p,mode,clip.p,0,mesh.mesh,P(mesh.handle.control)})==p);
    Check(Word(p+0x1c)==clip.p && Word(p+0x24)==mesh.mesh);
}
struct Control {
    U data[32]{},p=P(data);
    Control(const Clip& clip,Mesh& mesh,U mode) { Init(p,clip,mesh,mode); }
    ~Control() { Call(0xb31870,{},{p}); }
};

inline void Finish() {
    U cache=Call(0xb31a60);
    Check(cache==Word(P(OrigTlsBlock())+0xdb0));
    U root=Word(cache+4),result=0;
    U value[6]{0,0};
    value[3]=Call(0xefe00e,{},{8});
    value[4]=value[5]=value[3]+8;
    Word(value[3])=33;
    Word(value[3]+4)=76;
    for (U key:{9u,4u,15u,12u,13u,0u}) {
        value[1]=key;
        U it[2]{};
        Check(Call(0xb32bd0,{P(value),0,0,0,P(it)},{cache})==P(it) && (it[1]&255));
        Check(Word(it[0]+0x10)==key && Word(Word(it[0]+0x18))==33);
        Call(0xb32bd0,{P(value),0,0,0,P(it)},{cache});
        Check(!(it[1]&255));
    }
    Call(0xb32470,{0,0,0,0,P(value)});
    Check(!value[3] && !value[4] && !value[5]);
    Check(Call(0xb33650,{Word(root+4)})==Word(root+8));
    Check(Call(0xb33670,{Word(root+4)})==Word(root));
    while (Word(cache+8)>1) {
        U pos=Word(root);
        U next=Word(pos+4);
        if (Word(pos+8)!=root) next=Call(0xb33670,{Word(pos+8)});
        Check(next!=root);
        U iter=pos;
        Call(0xb332d0,{0,0,P(&iter)});
        Check(iter==next);
        Call(0xb33270,{0,0,P(&iter)});
        Check(iter==pos);
        Call(0xb32fd0,{0,0,0,0,cache,P(&result)},{pos,next});
        Check(result==next && Word(root)==next);
    }
    Call(0xb33620,{cache});
    Check(!Word(cache+8) && Word(root)==root);
    Call(0xb325a0,{cache});
    Call(0xbbc8a0,{},{cache});
    Word(P(OrigTlsBlock())+0xdb0)=0;
}
} // namespace anim32
