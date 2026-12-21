#include "bvser.h"
#include "statvalues.h"
#include "../simenum_fixture.h"

namespace simenum {
using bvser32::Word;
using bvser32::Slot;
struct Slots { U start,exit,lookup,descriptor,helper,base,unlink1,unlink2,load; };
static constexpr Slots slots[]={
    {0x1067a50,0x109d000,0x540bd0,0x1534180,0x5403b0,0x5407f0,0x53df90,0x53dfc0,0x5407b0},
    {0x1067ab0,0x109d040,0x540bf0,0x15341a0,0x540410,0x540860,0x53e560,0x53e590,0x540820},
    {0x1067b10,0x109d080,0x540c10,0x15341c0,0x540470,0x5408d0,0x53e8f0,0x53e920,0x540890},
    {0x1067b70,0x109d0c0,0x540c30,0x15341e8,0x5404d0,0x540940,0x53eb60,0x53eb90,0x540900},
    {0x1067bd0,0x109d100,0x540c50,0x153420c,0x540530,0x5409b0,0x53ec80,0x53ecb0,0x540970},
    {0x1067c30,0x109d140,0x540c70,0x153422c,0x540590,0x540a20,0x53f310,0x53f340,0x5409e0},
    {0x1067c90,0x109d180,0x540c90,0x1534248,0x5405f0,0x540a90,0x53f880,0x53f8b0,0x540a50},
    {0x1067cf0,0x109d1c0,0x540cb0,0x1534268,0x540650,0x540b00,0x53fcd0,0x53fd00,0x540ac0},
    {0x1067d50,0x109d200,0x540cd0,0x153428c,0x5406b0,0x540b70,0x540000,0x540030,0x540b30},
    {0x1067e10,0x109d2d0,0x543620,0x1534628,0x543370,0x5435f0,0x5428b0,0x5428e0,0x5435b0}
};
static U types[10];
struct Original {
    static void Setup() {
        bvser32::Redirect();
        HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
        Call(0xb5d550);
        Call(0x53ec70);
        for (U i=0;i<10;++i) {
            const auto& s=slots[i];
            for (U fn:{s.helper,s.unlink1,s.base,s.unlink2,s.start,s.start+32}) Call(fn);
            U t=types[i]=Call(s.lookup);
            Check(t && t==bvser32::Lookup(s.descriptor) && Call(Slot(t,8),{0,t})==t);
            Check(!Word(t+0x1c) && !Word(t+0x14));
            Describe(i,reinterpret_cast<const char*>(Call(Slot(t,3),{0,t})),
                     reinterpret_cast<const char*>(Word(t+0x64)),Word(t+8),Word(t+12));
            for (U p=Word(t+0x6c);p<Word(t+0x70);p+=8)
                Token(i,reinterpret_cast<const char*>(Word(p+4)),int(Word(p)));
        }
        Call(0xb661b0);
        for (U i=0;i<10;++i) {
            auto t=types[i];
            Check(Word(t+0x1c)==slots[i].load && Word(t+0x14)==slots[i].load+32);
        }
    }
    static void Finish() {
        for (U i=10;i--;) {
            auto t=types[i];
            for (U fn:{Slot(t,2),Slot(t,2)+32}) {
                U tmp[30]{};
                Call(0x41f430,{},{P(tmp)});
                tmp[0]=Word(t);
                Call(fn,{0,P(tmp),0,0,P(tmp)},{0});
                Check(tmp[0]==0x131f4a4);
            }
            Call(slots[i].exit+16);
            Call(slots[i].exit);
            Check(Word(t)==0x131f4a4 && !Word(t+0x6c));
        }
    }
    static const char* Move(int type) { return reinterpret_cast<const char*>(Call(0x53fd30,{U(type)})); }
    static const char* Layer(int layer) { return reinterpret_cast<const char*>(Call(0x541930,{U(layer)})); }
    static int ParseLayer(const char* s) { return int(Call(0x5419a0,{},{P(s)})); }
    static bool Parse(U k,const std::string& text,int& result) {
        U t=types[k],ref[]{P(&result),t};
        return Call(Slot(t,5),{0,t},{P(ref),P(text.c_str())})&255;
    }
    static std::string Lexical(U k,int value) {
        U t=types[k],ref[]{P(&value),t};
        stats32::Text str{};
        Call(Slot(t,4),{0,t},{P(&str),P(ref)});
        return stats32::Take(str);
    }
    static void Serialize(FILE* f,const std::vector<int>& values) {
        {
            bvser32::Writer a(f);
            for (U i=0;i<values.size();++i) {
                int v=values[i];
                a.Write(types[i%10],&v);
            }
        }
        std::rewind(f);
        bvser32::Reader a(f);
        for (U i=0;i<values.size();++i) {
            int v=0;
            a.Read(types[i%10],&v);
            Check(v==values[i]);
        }
    }
};
} // namespace simenum

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return simenum::Run<simenum::Original>(argc,argv,"simenum32.tmp");
}
