#include "blueprint_types.h"
#include "statvalues.h"
#include "../ailuaenum_fixture.h"

namespace aienum {
using bvser32::Word;
using bvser32::Slot;
struct Original {
    inline static U type[count]{};
    static void Setup() {
        bvser32::Redirect();
        HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
        Call(0xb5d550);
        for (U f:{0x1067a50,0x1067a70,0x1067c90,0x1067cb0,0x106be30,0x106be50,0x106ca10,
                  0x8259c0,0x821af0,0x826db0,0x821b20,0x107dea0,0x107dec0,
                  0x8494e0,0x83fce0,0x849a30,0x83fd10,0x107eb90,0x107ebb0,
                  0x1084240,0x1084260,0x10845a0,0x10845c0,
                  0x664080,0x65fbc0,0x664730,0x65fbf0,0x6640e0,0x65fe30,0x6647a0,0x65fe60,
                  0x106de20,0x106de40,0x106de80,0x106dea0,0xb661b0}) Call(f);
        constexpr U descriptors[]{0x15419b8,0x153edcc,0x15419e0,0x1534180,
                                  0x153fa64,0x1541a00,0x1538ffc,0x1534248,0x1542f3c,0x1542f64};
        constexpr U adapters[]{0x64e260,0x64e400,0x64e990,0x64eb30,
                               0x64ecd0,0x64ee70,0x64f010,0x64f1b0,0,0};
        constexpr U lookups[]{0x64f860,0,0x64f880,0,0x64f8a0,0x64f8c0,0,0,0x664a30,0x664a50};
        for (U i=0;i<count;++i) {
            U t=type[i]=bptest::Describe(descriptors[i],4);
            Check(Call(Slot(t,8),{0,t})==t);
            if (lookups[i]) Check(Call(lookups[i])==t);
            if (adapters[i]) {
                U ref[2]{},value=3;
                for (U obj:{P(&value),0u}) {
                    Check(Call(adapters[i],{},{P(ref),obj})==P(ref));
                    Check(ref[0]==obj && ref[1]==t);
                    if (i==2) {
                        U copy[2]{0x1234,0x1234};
                        Check(Call(0x817ad0,{obj,0,0,0,P(copy)})==P(copy));
                        Check(copy[0]==obj && copy[1]==t);
                    }
                }
            }
            Prefix(i,reinterpret_cast<char*>(Word(t+0x64)));
            for (U v=Word(t+0x6c);v<Word(t+0x70);v+=8)
                Token(i,int(Word(v)),reinterpret_cast<char*>(Word(v+4)));
        }
        // Both apparent pointers in the index are relative call displacements.
        Check(0x4d09e0+Word(0x4d09dc)==0xce4c50 && 0x6e6fec+Word(0x6e6fe8)==0xefe5ac);
        Check(Call(0x814270,{0x1234})==0x1234 && Call(0x8175c0,{0x5678},{0,0})==0x5678);
        U raw[26]{};
        Call(0xb5cb00,{0,P(raw)});
        for (U base:{11u,15u}) {
            U mem=Call(0xefe00e,{},{20});
            raw[base]=raw[base+1]=mem;raw[base+2]=mem+20;
        }
        Call(0x818900,{0,0,0,0,P(raw)});
        Check(raw[0]==0x131f4a4);
        for (U k:{11u,12u,13u,15u,16u,17u}) Check(!raw[k]);
        Check(Word(type[0]+28)==0x826d70 && Word(type[2]+28)==0x8499f0);
        Check(Word(type[8]+28)==0x6646f0 && Word(type[9]+28)==0x664760);
        Check(!Word(type[4]+28) && !Word(type[4]+20));
    }
    static void Finish() {
        for (U i:{0,2,4,8,9}) {
            U t=type[i];
            for (U f:{Slot(t,2),Slot(t,2)+32}) {
                U temp[30]{};
                Call(0x41f430,{},{P(temp)});
                temp[0]=Word(t);
                Call(f,{0,P(temp),0,0,P(temp)},{0});
                Check(temp[0]==0x131f4a4);
            }
        }
        for (U f:{0x10b7220,0x10b7210,0x10b6fe0,0x10b6fd0,
                  0x10b0f70,0x10b0f60,0x10aff10,0x10aff00,0x10a5b90,0x10a5b80,
                  0x10a5b50,0x10a5b40,0x10a4e40,
                  0x10a4450,0x10a4440,0x109d190,0x109d180,0x109d010,0x109d000}) Call(f);
        for (U t:type) Check(Word(t)==0x131f4a4);
    }
    static bool Parse(U k,const std::string& text,int& value) {
        U t=type[k],ref[]{P(&value),t};
        return Call(Slot(t,5),{0,t},{P(ref),P(text.c_str())})&255;
    }
    static std::string Lexical(U k,int value) {
        U t=type[k],ref[]{P(&value),t};
        stats32::Text text{};
        Call(Slot(t,4),{0,t},{P(&text),P(ref)});
        return stats32::Take(text);
    }
    static void Archives(FILE* file,std::vector<int>& values) {
        {
            bvser32::Writer a(file);
            for (U i=0;i<values.size();++i) a.Write(type[SlotFor(i)],&values[i]);
        }
        std::rewind(file);
        bvser32::Reader a(file);
        for (U i=0;i<values.size();++i) {
            int v=0;
            a.Read(type[SlotFor(i)],&v);
            Check(v==values[i]);
        }
    }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return aienum::Run<aienum::Original>(argc,argv,"ailuaenum32.tmp");
}
