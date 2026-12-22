#include "army_variable.h"
#include "vector_length.h"
#include "vector_unwind.h"
#include "../armyframevec_fixture.h"

namespace armyframevec {
using bvser32::Word;
struct Original {
    U control[3]{0,1,1};
    army32::Constants c;
    army32::Variable v{};
    U constants[4]{},variables[4]{};
    U C(U i) const { return constants[1]+0x80*i; }
    U V(U i) const { return variables[1]+0x1e0*i; }
    explicit Original(const Sample& s):c(s.name.c_str(),"player") {
        c.index=s.i;c.flag=s.Flag(0);
        for (U i=0;i<8;++i)
            if (s.Flag(i)) { c.grids[i].control=P(control);++control[1]; }
        U copies[2][0x80/4]{};
        Call(0x88ae20,{0,P(&c)},{P(copies)});
        Call(0x88d360,{0,P(&c)},{P(copies+1)});
        for (auto& copy:copies) {
            Show(control[1]);Show(copy[0]);Name(Text(P(copy)+4));Name(Text(P(copy)+0x20));
            Call(0x81d960,{},{P(copy)});
        }
        v.Init();
        s.Economy(v.words);
        v.SetName(s.name);
        v.words[0x108/4]=s.Value(33);
        v.Add(0x78,s.Value(23)%242);
        v.Add(0x118,s.Value(29)%511);
        v.words[0x164/4]=s.Signals()?Sample::signal:Bits(s.Number(40));
        v.words[0x180/4]=s.Signals()?Sample::signal:Bits(s.Number(47));
        v.SetCount(s.Count());
        for (U i=0;i<s.Count();++i) {
            auto& a=v.Ability(i);
            stats32::Init(a.name,s.name.c_str());
            a.activation=int(s.Value(i));a.uses=int(s.i+i);
        }
    }
    ~Original() {
        Call(0x873090,{P(constants)});
        Call(0x872f60,{P(variables)});
        v.Destroy();
        U held=1;
        for (auto& grid:c.grids) held+=bool(grid.control);
        Check(control[1]==held);
    }
    void Resize(U n) {
        Call(0x87f690,{},{P(constants),n});
        Call(0x87f6d0,{0,0,0,0,0,P(variables)},{n});
        Check(C(n)==constants[2] && V(n)==variables[2]);
    }
    void Assign(U i) {
        Call(0x80e9e0,{P(&c),0,0,0,C(i)});
        Call(0x80ec20,{},{V(i),P(&v)});
    }
    void Insert(U index,U count,U source) {
        Call(0x882880,{},{P(constants),C(index),count,source==~0u ? P(&c):C(source)});
        Call(0x882bf0,{},{P(variables),V(index),count,source==~0u ? P(&v):V(source)});
    }
    void Erase(U first,U last) {
        U next=0;
        Check(Call(0x882820,{},{P(constants),P(&next),C(first),C(last)})==P(&next));
        Check(next==C(first));
        Check(Call(0x882b90,{},{P(variables),P(&next),V(first),V(last)})==P(&next));
        Check(next==V(first));
    }
    static const char* Text(U p) { return reinterpret_cast<stats32::Text*>(p)->c_str(); }
    void Trace() const {
        U n=(constants[2]-constants[1])/0x80;
        Check(V(n)==variables[2]);
        Show(n);Show((constants[3]-constants[1])/0x80);Show((variables[3]-variables[1])/0x1e0);
        Show(control[1]);
        for (U i=0;i<n;++i) {
            U p=C(i);
            Show(Word(p));Name(Text(p+4));Name(Text(p+0x20));Show(Word(p+0x3c)&255);
        }
        for (U i=0;i<n;++i) {
            U p=V(i);
            Name(Text(p+0xec));Show(Word(p+0x108));
            Show(Word(p+0x18));Show(Word(p+0x164));Show(Word(p+0x180));
            for (U set:{p+0x78,p+0x118}) {
                Show(Word(set));Show((Word(set+12)-Word(set+8))/4);
                for (U q=Word(set+8);q!=Word(set+12);q+=4) Show(Word(q));
            }
            U first=Word(p+0x190),last=Word(p+0x194);
            Show((last-first)/0x3c);
            for (U q=first;q!=last;q+=0x3c) {
                auto& a=*reinterpret_cast<army32::AbilityInfo*>(q);
                Name(a.name.c_str());Show(U(a.activation));Show(U(a.uses));
            }
        }
    }
    static void Limits() {
        vector32::Cleanup(0x882880,{0x882a0f,0x882ae2});
        vector32::Cleanup(0x882bf0,{0x882dd2,0x882ece});
        vector32::Cleanup(0x88a290,{0x88a2e7});
        vector32::Cleanup(0x88a320,{0x88a37b});
        vector32::Cleanup(0x88f500,{0x88f559});
        vector32::Cleanup(0x88f590,{0x88f5ee});
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        Call(0x8910a0);
        Check(vector32::captured);
        vector32::CheckLengthError(0x6217c0);
    }
};
} // namespace armyframevec

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    ability32::RegisterAbility();
    army32::RegisterVariables();
    Call(0xb661b0);
    int result=armyframevec::Run<armyframevec::Original>(argc,argv);
    for (auto f:{0x10a2e60,0x10a2e00,0x10a2dd0,0x10a2d70}) Call(f);
    army32::ReleaseConstants();
    army32::ReleaseAbilities();
    for (auto f:{0x10a45a0,0x10a4570,0x10a4510,0x10a44e0,0x10a4480,0x10a4450,0x10a4440,
                0x109dcb0,0x109dc80,0x109dc20,0x10a1950}) Call(f);
    ability32::EndTypes();
    return result;
}
