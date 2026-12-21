#include "statvalues.h"
#include "../appwindow_fixture.h"

namespace appwin {
static U vt[94],window[1];
static U __thiscall Handle(U self) { Check(self==P(window));return Window(); }
static U __stdcall Alloc(U f,U bytes) { return Allocate(f,bytes); }
static U __stdcall Free(U h) { return Release(h); }
static wchar_t* __stdcall GetLock(U h) { return Lock(h); }
static U __stdcall Drop(U h) { return Unlock(h); }
static U __stdcall Has(U f) { return Available(f); }
static U __stdcall Begin(U h) { return Open(h); }
static U __stdcall End() { return Close(); }
static U __stdcall Data(U f) { return Get(f); }
static U __stdcall Empty() { return Clear(); }
static U __stdcall Set(U f,U h) { return Publish(f,h); }
static int __stdcall Dialog(U h,const wchar_t* t,const wchar_t* c,U f) { return Message(h,t,c,f); }
template<class T> static void* Fn(T p) { return reinterpret_cast<void*>(p); }
static void Start() {
    vt[0x174/4]=P(Fn(Handle));
    window[0]=P(vt);
    SetImport(0x10c54ec,Fn(Alloc));
    SetImport(0x10c54dc,Fn(Free));
    SetImport(0x10c54f8,Fn(GetLock));
    SetImport(0x10c54e0,Fn(Drop));
    SetImport(0x10c58b4,Fn(Has));
    SetImport(0x10c58c8,Fn(Begin));
    SetImport(0x10c58b0,Fn(End));
    SetImport(0x10c58bc,Fn(Data));
    SetImport(0x10c58c0,Fn(Empty));
    SetImport(0x10c58d4,Fn(Set));
    SetImport(0x10c58d0,Fn(Dialog));
}
static void Bind(bool on) {
    Call(0x523630,{on?P(window):0});
    Check(Call(0x523620)==(on?P(window):0));
}
static std::string Read() {
    stats32::Text result{};
    Call(0x523640,{},{P(&result)});
    return stats32::Take(result);
}
static bool Write(const wchar_t* text) { return (Call(0x5237a0,{},{P(text)})&255)!=0; }
static bool Show(const char* title,const char* text,bool confirm) {
    auto answer=Call(confirm?0x523960:0x523860,{},{P(title),P(text)});
    return confirm && (answer&255);
}
} // namespace appwin
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return appwin::Run(argc>1?unsigned(std::atoi(argv[1])):2048);
}
