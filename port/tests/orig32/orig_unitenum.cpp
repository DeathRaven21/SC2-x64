#include "bvser.h"
#include "statvalues.h"
#include "../unitenum_fixture.h"

namespace unitenum {
using namespace bvser32;
static U types[count];
static void Init() {
    Redirect();
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    Call(0xb5d550);
    for (auto a:{0x10699c0u,0x10699e0u,0x106b940u,0x106b960u,0x1069960u,0x1069980u,
                 0x106b8e0u,0x106b900u,0x1069a20u,0x1069a40u,0x1069a80u,0x1069aa0u,0x1069ac0u,0x1069ae0u}) Call(a);
    types[0]=Lookup(0x15354f8);
    types[1]=Lookup(0x1535298);
    types[2]=Lookup(0x1539c84);
    types[3]=Lookup(0x1539cb0);
    types[4]=Lookup(0x153a3bc);
    types[5]=Lookup(0x1539cdc);
    types[6]=Lookup(0x1539d0c);
    types[7]=Lookup(0x1539d3c);
    types[8]=Lookup(0x1539d6c);
    for (U k=0;k<count;++k) {
        U t=types[k];
        Check(t && Call(Slot(t,8),{0,t})==t && !Word(t+0x14) && !Word(t+0x1c));
        Type(k,reinterpret_cast<const char*>(Call(Slot(t,3),{0,t})),
             reinterpret_cast<const char*>(Word(t+0x64)),Word(t+8),Word(t+12));
        for (U p=Word(t+0x6c);p<Word(t+0x70);p+=8)
            Token(k,int(Word(p)),reinterpret_cast<const char*>(Word(p+4)));
    }
    Call(0xb661b0);
    Check(Word(types[0]+0x1c)==0x59a500 && Word(types[0]+0x14)==0x59a520);
    Check(Word(types[1]+0x1c)==0x616b40 && Word(types[1]+0x14)==0x616b60);
    Check(Word(types[2]+0x1c)==0x59a490 && Word(types[2]+0x14)==0x59a4b0);
    Check(Word(types[3]+0x1c)==0x59a570 && Word(types[3]+0x14)==0x59a590);
    Check(Word(types[4]+0x1c)==0x616ad0 && Word(types[4]+0x14)==0x616af0);
    for (U k=stored;k<count;++k) Check(!Word(types[k]+0x1c) && !Word(types[k]+0x14));
}
static void Finish() {
    for (U t:types) {
        U temp[30]{};
        Call(0x41f430,{},{P(temp)});
        temp[0]=Word(t);
        Check(Call(Slot(t,2),{0,P(temp)},{0})==P(temp) && temp[0]==0x131f4a4);
    }
    for (auto a:{0x10a3bb0u,0x10a3ba0u,0x10a09a0u,0x10a0990u,0x10a0980u,0x10a0970u,0x10a0940u,
                 0x10a0930u,0x10a08c0u,0x10a08b0u,0x10a3bf0u,0x10a3be0u,0x10a0900u,0x10a08f0u}) Call(a);
    for (U t:types) Check(!Word(t+0x6c) && Word(t)==0x131f4a4);
}
static std::string Lexical(U k,int value) {
    U t=types[k],ref[]={P(&value),t};
    stats32::Text text{};
    Call(Slot(t,4),{0,t},{P(&text),P(ref)});
    return stats32::Take(text);
}
static bool Parse(U k,const std::string& text,int& out) {
    U t=types[k],ref[]={P(&out),t};
    return Call(Slot(t,5),{0,t},{P(ref),P(text.c_str())})&255;
}
static void Serialize(FILE* file,const std::vector<int>& sequence) {
    {
        Writer a(file);
        for (U i=0;i<sequence.size();++i) {
            int value=sequence[i];
            a.Write(types[i%stored],&value);
        }
    }
    std::rewind(file);
    Reader a(file);
    for (U i=0;i<sequence.size();++i) {
        int value=0;
        a.Read(types[i%stored],&value);
        Check(value==sequence[i]);
    }
}
} // namespace unitenum

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return unitenum::Run(argc>1?unsigned(std::atoi(argv[1])):8192,"unitenum32.tmp");
}
