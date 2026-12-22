#include "statvalues.h"
#include "bvser.h"
#include "../localdirs_fixture.h"
#include <windows.h>
#include <shellapi.h>
namespace localdirs {
static const Trial* sample;
static HRESULT WINAPI Folder(HWND owner,int id,HANDLE user,DWORD flags,wchar_t* out) {
    Check(!owner && id==28 && !user && !flags);
    std::wstring path;
    if (!sample->Folder(path)) return E_FAIL;
    Check(path.size()<MAX_PATH);
    std::memcpy(out,path.c_str(),(path.size()+1)*sizeof(wchar_t));
    return S_OK;
}
static BOOL WINAPI Create(const char* path,LPSECURITY_ATTRIBUTES security) {
    Check(!security);
    return sample->Create(path);
}
static int WINAPI Request(SHFILEOPSTRUCTA* operation) {
    Check(!operation->hwnd && !operation->pTo && !operation->fAnyOperationsAborted);
    return sample->Action(operation->wFunc,operation->pFrom,operation->fFlags);
}
struct Original {
    static stats32::Text& Name(U address) { return *reinterpret_cast<stats32::Text*>(address); }
    Original() {
        bvser32::Redirect();
        for (U a:{0x152b00c,0x152b044,0x152b060}) stats32::Init(Name(a),"");
        SetImport(0x10c5618,reinterpret_cast<void*>(Folder));
        SetImport(0x10c54ac,reinterpret_cast<void*>(Create));
        SetImport(0x10c5610,reinterpret_cast<void*>(localdirs::Request));
    }
    ~Original() {
        for (U a:{0x152b00c,0x152b044,0x152b060}) Call(0x4034a0,{0,a});
    }
    void Set(const Trial& trial) {
        sample=&trial;
        Call(0xac9b00,{},{P(trial.Publisher().c_str())});
        Call(0xac9b30,{},{P(trial.Product().c_str())});
        Call(0xac9b60,{},{P(trial.Prefix().c_str())});
        Check(Name(0x152b060).c_str()==trial.Prefix());
    }
    static std::string Read(U fn) {
        stats32::Text out{};
        Check(Call(fn,{},{P(&out)})==P(&out));
        return stats32::Take(out);
    }
    std::string Game() { return Read(0xacb710); }
    std::string Cache() { return Read(0xacb9c0); }
    void Request() { Call(0xacbab0); }
};
} // namespace localdirs
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return localdirs::Run<localdirs::Original>(argc,argv);
}
