#pragma once
#include "blueprint_types.h"
#include "statvalues.h"
#include "../specialdirs_fixture.h"

namespace specialdirs {
using bvser32::Word;
static const Trial* sample;
static U finish;
static int __cdecl AtExit(U callback) { finish=callback; return 0; }
static int __stdcall Documents(U owner,int index,U token,U flags,wchar_t* out) {
    Check(!owner && index==5 && !token && !flags);
    std::wstring path;
    if (!sample->Documents(path)) return -1;
    std::memcpy(out,path.c_str(),(path.size()+1)*2);
    return 0;
}
static int __stdcall Create(const wchar_t* path,U security) {
    Check(!security);
    return sample->Create(path);
}
static U __stdcall LastError() { return 183; }
struct Environment {
    script32::State state;
    U callbacks[16]{};
    U count=0,type=0;
    U methods[16]{};
    U options[2]{P(methods),P(state.wrapper)};
    static U* __thiscall Option(U* self,U* out,stats32::Text* key) {
        Check(key->size==10 && !std::strcmp(key->small,"DLCEnabled"));
        std::putchar('q');
        blueprint32::Get(self[1],out,"enabled");
        return out;
    }
    Environment() {
        bvser32::Redirect();
        HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
        Call(0xb5d550);
        SetImport(0x10c5618,reinterpret_cast<void*>(Documents));
        SetImport(0x10c5460,reinterpret_cast<void*>(Create));
        SetImport(0x10c552c,reinterpret_cast<void*>(LastError));
        HookJump(0xefdfec,reinterpret_cast<void*>(AtExit));
        for (U ctor:{0x108e740,0x108e760,0x108e780,0x108e7a0,0x108e830,0x108e850,
                     0x108e870,0x108e890,0x108e8b0,0x108e8d0,0x108e8f0,0x108e910,0x108e930}) {
            finish=0;
            Call(ctor);
            Check(finish);
            callbacks[count++]=finish;
        }
        HookJump(0xefdfec,reinterpret_cast<void*>(bvser32::AtExit));
        Check(callbacks[3]==0x10bea00 && callbacks[4]==0x10bea30);
        for (U i=5;i<count;++i) Check(callbacks[i]==0x10bea40+0x30*(i-5));
        type=bptest::Describe(0x156ea08,4);
        Check(type==0x18f1e18 && Call(0xa4aa00)==type && Call(0xa4aa00)==type);
        Check(Call(bvser32::Slot(type,8),{0,type})==type);
        std::printf("%s",reinterpret_cast<char*>(Word(type+0x64)));
        for (U p=Word(type+0x6c);p<Word(type+0x70);p+=8)
            std::printf(" %d=%s",int(Word(p)),reinterpret_cast<char*>(Word(p+4)));
        std::putchar('\n');
        U empty[2]{};
        Check(Call(0xa4a540,{},{P(empty),0})==P(empty) && !empty[0] && empty[1]==type);
        methods[15]=P(reinterpret_cast<void*>(Option));
        Word(0x18f1c90)=P(options);
        Word(0x18ca654)=P(state.wrapper);
    }
    ~Environment() {
        Word(0x18ca654)=Word(0x18f1c90)=0;
        for (U f:{0xacbc90,0xacbcb0}) {
            U tmp[30]{};
            Call(0x41f430,{},{P(tmp)});
            tmp[0]=Word(type);
            Call(f,{0,P(tmp),0,0,P(tmp)},{0});
            Check(tmp[0]==0x131f4a4);
        }
        while (count) Call(callbacks[--count]);
        Check(Word(type)==0x131f4a4);
    }
    void Setup(const Trial& t) {
        sample=&t;
        *reinterpret_cast<unsigned char*>(0x18f2341)=t.Available();
        Check(!state.Run(t.Setup().c_str()));
    }
};
} // namespace specialdirs