#pragma once
#include "bvser.h"
#include "statvalues.h"
#include "../ingamechat_fixture.h"

namespace ingamechat {
using Str=stats32::Text;
using bvser32::Word;
constexpr U self=0x18f3348;
inline auto& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
inline Str& String(U p) { return *reinterpret_cast<Str*>(p); }
inline U scene[24]{},layers[count]{},nodes[count][80]{};
inline U Node(int i) { return P(nodes[i]); }
inline Str& Label(int i) { return String(Node(i)+0x7c); }
inline void __cdecl Hide(U p) { Check(p==P(scene));std::printf(" hide"); }
inline void __cdecl Show(U p) { Check(p==P(scene));std::printf(" show"); }
inline void __stdcall SetText(U item,Str* value,U a,U b) {
    Check(!a && !b);
    Call(0x405770,{0,item+0x7c},{P(value->c_str()),value->size});
}
struct ChatScene {
    ChatScene() {
        scene[2]=P(layers);scene[4]=P(layers+count);
        for (int i=0;i<count;++i) stats32::Init(String(Node(i)+0x58),names[i]);
        Word(0x18ca66c)=P(reinterpret_cast<void*>(Hide));
        Word(0x18ca770)=P(reinterpret_cast<void*>(Show));
        HookJump(0xb1b3d0,reinterpret_cast<void*>(SetText));
    }
    ~ChatScene() {
        for (int i=0;i<count;++i) stats32::Take(String(Node(i)+0x58));
    }
    void Prepare(Trial t) {
        Byte(self+4)=0;
        scene[3]=scene[2];
        for (int i=0;i<count;++i) {
            Byte(Node(i)+0x78)=1;
            if (t.Has(i)) { Word(scene[3])=Node(i);scene[3]+=4; }
        }
        for (int i:{2,4,6}) stats32::Init(Label(i),"");
        Byte(P(scene)+0x24)=t.Visible();
        Byte(P(scene)+0x25)=t.Active();
    }
    void Cleanup() {
        for (int i:{2,4,6}) stats32::Take(Label(i));
    }
};
} // namespace ingamechat
