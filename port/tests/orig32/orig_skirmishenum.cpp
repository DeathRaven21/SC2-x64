#include "bvser.h"
#include "statvalues.h"
#include "../skirmishenum_fixture.h"

namespace skirmishenum {
using bvser32::Word;
using bvser32::Slot;
struct Slots { U start,exit,descriptor,helper,base,unlink,load; };
static constexpr Slots slots[]={
    {0x1084120,0x10b6f10,0x1538fd0,0x933af0,0x934010,0x9306f0,0x933fd0},
    {0x1084180,0x10b6f50,0x1539088,0x933b50,0x934080,0x930960,0x934040},
    {0x10841e0,0x10b6f90,0x1539058,0x933bb0,0x9340f0,0x930c90,0x9340b0},
    {0x1084240,0x10b6fd0,0x1538ffc,0x933c10,0x934160,0x9311a0,0x934120},
    {0x10842a0,0x10b7010,0x15390e8,0x933c70,0x9341d0,0x931710,0x934190},
    {0x1084300,0x10b7050,0x1539110,0x933cd0,0x934240,0x931980,0x934200},
    {0x1084360,0x10b7090,0x1539140,0x933d30,0x9342b0,0x931d10,0x934270},
    {0x10843c0,0x10b70d0,0x153916c,0x933d90,0x934320,0x931f80,0x9342e0},
    {0x1084420,0x10b7110,0x1539028,0x933df0,0x934390,0x932f10,0x934350},
    {0x1084480,0x10b7150,0x1562e78,0x933e50,0x934400,0x933450,0x9343c0},
    {0x10844e0,0x10b7190,0x1565334,0x933eb0,0x934470,0x933660,0x934430},
    {0x1084540,0x10b71d0,0x15390b8,0x933f10,0x9344e0,0x933870,0x9344a0},
    {0x10845a0,0x10b7210,0x1541a00,0x933f70,0x934550,0x933a80,0x934510}
};
static U types[13];
struct Original {
    static void Setup() {
        bvser32::Redirect();
        HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
        Call(0xb5d550);
        Call(0x933ae0);
        for (U i=0;i<13;++i) {
            const auto& s=slots[i];
            for (U fn:{s.helper,s.unlink,s.base,s.unlink+48,s.start,s.start+32}) Call(fn);
            U t=types[i]=bvser32::Lookup(s.descriptor);
            Check(t && (i!=10 || Call(0x934580)==t) && Call(Slot(t,8),{0,t})==t);
            Check(!Word(t+0x1c) && !Word(t+0x14));
            Describe(i,reinterpret_cast<const char*>(Call(Slot(t,3),{0,t})),
                     reinterpret_cast<const char*>(Word(t+0x64)),Word(t+8),Word(t+12));
            for (U p=Word(t+0x6c);p<Word(t+0x70);p+=8)
                Token(i,reinterpret_cast<const char*>(Word(p+4)),int(Word(p)));
        }
        Call(0xb661b0);
        for (U i=0;i<13;++i) {
            auto t=types[i];
            Check(Word(t+0x1c)==slots[i].load && Word(t+0x14)==slots[i].load+32);
        }
    }
    static void Finish() {
        for (U i=13;i--;) {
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
    static std::string Task(int i) {
        stats32::Text name{};
        Check(Call(0x932f70,{U(i),0,0,0,P(&name)})==P(&name));
        return stats32::Take(name);
    }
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
                a.Write(types[i%13],&v);
            }
        }
        std::rewind(f);
        bvser32::Reader a(f);
        for (U i=0;i<values.size();++i) {
            int v=0;
            a.Read(types[i%13],&v);
            Check(v==values[i]);
        }
    }
};
} // namespace skirmishenum

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return skirmishenum::Run<skirmishenum::Original>(argc,argv,"skirmishenum32.tmp");
}
