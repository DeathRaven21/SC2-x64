#include "blueprint.h"
#include "../uibrowser_fixture.h"
#include <cwchar>

namespace uibrowser {
using bvser32::Word;
struct Wide {
    U proxy;
    union { wchar_t local[8]; const wchar_t* heap; };
    U length,capacity;
};
static_assert(sizeof(Wide)==28);
static Trial current;
static struct {
    U refs,length,capacity;
    wchar_t text[32];
} protocol;
static U info[4];
static U* __thiscall Parse(U* parsed,const wchar_t** url) {
    Print(*url);
    protocol.refs=1;
    protocol.capacity=31;
    std::wcscpy(protocol.text,current.Protocol());
    protocol.length=U(std::wcslen(protocol.text));
    info[3]=P(protocol.text);
    parsed[3]=P(info);
    parsed[5]=current.Invalid()?1:0;
    return parsed;
}
static void __thiscall Release(U* parsed) {
    Check(parsed[3]==P(info) && protocol.refs==1);
}
static U WINAPI Open(U owner,const wchar_t* operation,const wchar_t* target,U args,U folder,int show) {
    Check(!owner && !args && !folder);
    Print(operation);
    Print(target);
    std::printf("%d",show);
    return 7;
}
struct Original {
    script32::State vm;
    Original() {
        HookJump(0xd1c7b0,reinterpret_cast<void*>(Parse));
        HookJump(0xd1b480,reinterpret_cast<void*>(Release));
        // Only the local transcript sink receives the request.
        SetImport(0x10c5614,reinterpret_cast<void*>(Open));
        Call(0x1066560);
        Call(0x108b520);
        U p=Word(0x1528298);
        std::printf("%s %s %s\n",reinterpret_cast<char*>(Word(p+4)),reinterpret_cast<char*>(Word(p+8)),
                                 reinterpret_cast<char*>(Word(p+12)));
        Call(0x500e80,{0x1528294,0,0,0,0,P(vm.wrapper)});
    }
    void Run(Trial t) {
        current=t;
        auto configured=t.Configured();
        Wide entries[6]{};
        U count=0;
        for (auto& text:configured) {
            auto& entry=entries[count++];
            entry.length=U(text.size());
            if (entry.length<8) {
                std::wcscpy(entry.local,text.c_str());
                entry.capacity=7;
            } else {
                entry.heap=text.c_str();
                entry.capacity=entry.length;
            }
        }
        auto& names=*reinterpret_cast<stats32::Vector<Wide>*>(0x18cce3c);
        names={0,entries,entries+count,entries+count};
        blueprint32::Run(vm,t.Script());
        names={};
    }
};
} // namespace uibrowser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return uibrowser::Run<uibrowser::Original>(argc,argv);
}
