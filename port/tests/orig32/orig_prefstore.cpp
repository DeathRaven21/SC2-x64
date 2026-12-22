#include "vfs.h"
#include "script_state.h"
#include "stream_fixture.h"
#include "../prefstore_fixture.h"
#include <shellapi.h>

namespace storetest {
using bvser32::Word;
using stats32::Text;
static Fixture* fixture;
static HRESULT WINAPI Local(HWND owner,int type,HANDLE user,DWORD flags,wchar_t* out) {
    Check(!owner && !user && !flags && type==28);
    std::wstring path;
    if (!fixture->Local(path)) return E_FAIL;
    Check(path.size()<MAX_PATH);
    std::memcpy(out,path.c_str(),(path.size()+1)*sizeof(wchar_t));
    return S_OK;
}
static BOOL WINAPI Create(const wchar_t* path,LPSECURITY_ATTRIBUTES security) {
    Check(!security);
    return fixture->Create(path);
}
static BOOL WINAPI Exists(const wchar_t* path) { return fixture->Exists(path); }
static BOOL WINAPI Move(const wchar_t* from,const wchar_t* to) {
    return fixture->Publish(from,to,false);
}
static BOOL WINAPI Replace(const wchar_t* to,const wchar_t* from,const wchar_t* backup,DWORD flags,
                           void* exclude,void* reserved) {
    Check(!backup && !flags && !exclude && !reserved);
    return fixture->Publish(from,to,true);
}
static wchar_t* WINAPI CommandText() { return fixture->command.data(); }
static wchar_t** args;
static wchar_t** WINAPI Split(const wchar_t* command,int* count) {
    if (args) LocalFree(args);
    return args=CommandLineToArgvW(command,count);
}
// Keep output in a memory stream. The EXE owns the choice of temporary
// file, serialization, and publish operation. All are scoped to this test.
static Result written{};
static Sink sink{nullptr,&written,false};
static U* output;
static U* __stdcall Open(U* stream,const wchar_t* path) {
    Check(!output);
    output=stream;
    std::memset(stream,0,0x88);
    reinterpret_cast<Stream*>(stream)->ios.sink=&sink;
    written.bytes.clear();
    stream[0x50/4]=fixture->Open(path);
    return stream;
}
static int __cdecl Close() {
    Check(output && output[0x50/4]);
    fixture->Closed(written.bytes);
    return 1;
}
static void __thiscall Destroy(U* ios) {
    Check(output && ios==output+0x54/4);
    output=nullptr;
}
static void __cdecl DestroyBase(void*) {}
struct Original {
    vfs32::Vfs disk{{},"."};
    explicit Original(Fixture& files) {
        fixture=&files;
        InitStreamOperators();
        (void)Sync;
        HookJump(0xacd2b0,(void*)Open);
        HookJump(0x4f9200,(void*)Close);
        HookJump(0x524170,(void*)Destroy);
        HookJump(0xefa491,(void*)DestroyBase);
        SetImport(0x10c5618,reinterpret_cast<void*>(Local));
        SetImport(0x10c5460,reinterpret_cast<void*>(Create));
        SetImport(0x10c5638,reinterpret_cast<void*>(Exists));
        SetImport(0x10c5450,reinterpret_cast<void*>(Move));
        SetImport(0x10c5454,reinterpret_cast<void*>(Replace));
        SetImport(0x10c553c,reinterpret_cast<void*>(CommandText));
        SetImport(0x10c5620,reinterpret_cast<void*>(Split));
        SetImport(0x10c5384,reinterpret_cast<void*>(GetFullPathNameA));
        stats32::Init(*reinterpret_cast<Text*>(0x152b00c),"Lab");
        stats32::Init(*reinterpret_cast<Text*>(0x152b044),"Project");
        Call(0x10654d0);
        Call(0x10654e0);
    }
    ~Original() {
        U store=Word(0x18f1c90);
        Word(0x18f1c90)=0;
        if (store) Call(0xac9ae0,{0,store},{1});
        for (U a:{0x152b00c,0x152b044}) Call(0x4034a0,{0,a});
        Call(0x109ad30);
        Call(0x109ace0);
        if (args) LocalFree(args);
    }
    void Before() {
        Check(!Word(0x18f1c90));
        Call(0xaca0c0);
        Call(0xacaa30);
        Call(0xacad00);
        U store=Call(0xaca9b0);
        Check(store && store==Word(0x18f1c90) && store==Call(0xaca9b0));
        Check(!(Call(0xaca0e0)&255));
        Call(0xaca0c0);
        Call(0xacaa30);
        Call(0xacad00);
    }
    int Read(U data,const char* key) {
        Text name{};
        stats32::Init(name,key);
        int result=int(Call(0xac81f0,{0,data},{P(&name),0}));
        stats32::Take(name);
        return result;
    }
    void Load() {
        Text name{};
        stats32::Init(name,fixture->Name());
        bool valid=Call(fixture->Rename()?0xaca790:0xaca0f0,{},{P(&name)})&255;
        stats32::Take(name);
        U data=Word(0x18f1c90);
        Check(data && !(Word(data+112)&255) && !(Call(0xaca0e0)&255));
        auto* a=reinterpret_cast<Text*>(Call(0xac80f0,{0,data}));
        auto* b=reinterpret_cast<Text*>(Call(0xac8100,{0,data}));
        std::printf("%d <%s> <%s> %d %d %d",valid,a->c_str(),
                    fixture->Trim(b->c_str()).c_str(),Read(data,"version.major"),
                    Read(data,"value"),Read(data,"partial"));
        Call(fixture->i%2?0xacad00:0xacaa30);
        Check(!output);
        Check(!Call(0x41f670,{},{Word(data+88)}));
    }
};
} // namespace storetest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    vfs32::Prepare(nullptr);
    int rc=storetest::Run<storetest::Original>(argc,argv);
    disk32::Finish();
    return rc;
}
