#include "vfs.h"
#include "script_state.h"
#include <shellapi.h>
#include <cwchar>
#include <cstdio>

namespace disk_boot {
using namespace disk32;
struct Wide {
    U proxy;
    union { wchar_t small[8]; wchar_t* heap; };
    U size,capacity;
    const wchar_t* data() const { return capacity<8 ? small : heap; }
};
static_assert(sizeof(Wide)==0x1c);
static wchar_t* WINAPI CommandText() {
    static wchar_t text[]=L"\"tmp_diskboot\\fake host.exe\" /test";
    return text;
}
static wchar_t** args;
static wchar_t** WINAPI Split(const wchar_t* command,int* count) {
    if (args) LocalFree(args);
    return args=CommandLineToArgvW(command,count);
}
static HRESULT WINAPI Folder(HWND wnd,int id,HANDLE user,DWORD flags,wchar_t* path) {
    if (wnd || user || flags) std::abort();
    std::printf("F%u",unsigned(id));
    auto result=std::wstring(L"mock\\")+std::to_wstring(id)+(id%2 ? L"\\" : L"");
    std::wcscpy(path,result.c_str());
    return S_OK;
}
static std::string Utf8(const wchar_t* text) {
    Text value{};
    Call(0xb803c0,{0,P(text)},{P(&value)});
    return stats32::Take(value);
}
static int WINAPI Operation(SHFILEOPSTRUCTW* request) {
    if (request->hwnd || request->pTo || request->pFrom[std::wcslen(request->pFrom)+1]) std::abort();
    std::printf("O%u:%u[%s]",request->wFunc,unsigned(request->fFlags),Utf8(request->pFrom).c_str());
    return 117;
}
static void Prepare() {
    SetImport(0x10c553c,reinterpret_cast<void*>(CommandText));
    SetImport(0x10c5620,reinterpret_cast<void*>(Split));
    SetImport(0x10c5384,reinterpret_cast<void*>(GetFullPathNameA));
    SetImport(0x10c561c,reinterpret_cast<void*>(Operation));
    SetImport(0x10c5618,reinterpret_cast<void*>(Folder));
    U binding=Call(0x50e3e0);
    if (binding!=Word(0x15282d0) || Word(binding+16) || Word(binding+24)) std::abort();
    std::printf("%s\n%s\n",reinterpret_cast<const char*>(Word(binding+4)),
                reinterpret_cast<const char*>(Word(binding+12)));
}
static int Delete(const char* path) { return int(Call(0x476190,{},{P(path)})); }
static std::string Launch() {
    Text base{};
    Call(0x476020,{},{P(&base)});
    return stats32::Take(base);
}
static bool Initialize(const char* script,int argc,const char** argv) {
    Word(0x16875a0)=U(argc);
    Word(0x16875a4)=P(argv);
    Text base{},file{};
    Call(0x476280,{},{P(&base),P("tmp_diskboot")});
    stats32::Init(file,script);
    U stack[8]{};
    std::memcpy(stack,&file,sizeof(file)); // original consumes its by-value string
    stack[7]=P(&base);
    Regs regs{};
    call_orig(0x475500,&regs,stack,8);
    bool result=bool(regs.eax&255);
    stats32::Take(base);
    if (*reinterpret_cast<unsigned char*>(0x15282d4)!=1) std::abort();
    return result;
}
static void Reload(const char* root) {
    U previous=Word(disk+0x58);
    Call(0x474870,{},{P(root)});
    if (!previous || previous!=Word(disk+0x58)) std::abort();
}
static std::string Resolve(const char* path) {
    Text out{};
    U fs=Word(disk+0x58);
    Call(Slot(fs,3),{0,fs},{P(&out),P(path),0});
    return stats32::Take(out);
}
static std::string Read(const char* path) {
    Buffer bytes(path);
    return std::string(bytes.mBegin,bytes.Size());
}
static void Describe() {
    using stats32::Vector;
    U fs=Word(disk+0x58);
    auto& paths=*reinterpret_cast<Vector<vfs32::Entry32>*>(fs+4);
    for (auto i=paths.begin;i!=paths.end;++i)
        std::printf("M[%s|%s|%u]",i->physical.c_str(),i->prefix.c_str(),unsigned(i->archive!=0));
    auto& hooks=*reinterpret_cast<Vector<Text>*>(0x18ce190);
    Vector<Wide> protocols{};
    Call(0x4754c0,{0,0,0,0,P(&protocols)});
    static int begin=0,first=0;
    int nh=int(hooks.end-hooks.begin),np=int(protocols.end-protocols.begin);
    std::printf("H%d",nh);
    for (;begin<nh;++begin) std::printf("[%s]",hooks.begin[begin].c_str());
    std::printf("P%d",np);
    for (;first<np;++first) std::printf("[%s]",Utf8(protocols.begin[first].data()).c_str());
    Call(0x4773f0,{0,0,0,0,P(&protocols)});
}
static void Execute(const char* path,bool local) {
    script32::State state;
    if (state.Run("prefix='outer:' box={prefix='inner:'}")) std::abort();
    U L=state.Get(),env[5]{};
    Call(0x46f8c0,{},{L,P("box")});
    Call(0x46f450,{0,P(env)},{P(state.wrapper),U(-1)});
    if (!(Call(0x502230,{},{P(state.wrapper),P(path),local ? P(env) : 0})&255) ||
        state.Top()!=1 || (Call(0x502230,{},{P(state.wrapper),P("tmp_diskboot/missing.lua"),0})&255) ||
        state.Top()!=1) std::abort();
    if (local) Call(0x46f880,{},{L,1,P("answer")});
    else Call(0x46f8c0,{},{L,P("answer")});
    std::printf("A[%s]",reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)})));
    Call(0x426690,{},{L,2});
    Call(0x41f710,{0,P(env)});
}
static void Finish() {
    if (args) LocalFree(args);
    Call(0x470e80,{disk,0,0});
    Call(0x4773f0,{0,0,0,0,0x18cce3c});
    Call(0x40f410,{0,0,0,0,0x18ce190});
}
} // namespace disk_boot
#include "../diskboot_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    vfs32::Prepare(nullptr);
    int result=disk_boot::Run(argc>1 ? std::atoi(argv[1]) : 128);
    disk32::Finish();
    return result;
}
