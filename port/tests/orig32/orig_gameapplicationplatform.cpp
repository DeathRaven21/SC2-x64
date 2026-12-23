#include "classic_locale.h"
#include "../gameapplicationplatform_fixture.h"

namespace appplatform {
template<class T> static void* Fn(T fn) { return reinterpret_cast<void*>(fn); }
static U __stdcall ApplySettings(U action,U bytes,const U* data,U flags) {
    Check(!flags);
    Keys(action,bytes,data);
    return trial%2;
}
static int __stdcall Availability(int index) { return Metric(index); }
static U __stdcall Expansion(const wchar_t* src,wchar_t* path,U length) { return Expand(src,path,length); }
static U __stdcall Test(const wchar_t* path) { return Attributes(path); }
static std::int32_t __stdcall Action(U parent,const wchar_t* verb,const wchar_t* path,U args,U cwd,int show) {
    Check(!parent && !args && !cwd);
    return Open(verb,path,show);
}
struct Original {
    Original() {
        SetImport(0x10c5868,Fn(ApplySettings));
        SetImport(0x10c5850,Fn(Availability));
        SetImport(0x10c5340,Fn(Expansion));
        SetImport(0x10c533c,Fn(Test));
        SetImport(0x10c5614,Fn(Action));
    }
    void Apply(const U* saved,bool restore) {
        auto data=reinterpret_cast<U*>(0x151dc48);
        if (!restore) std::memcpy(data,saved,40);
        Call(0xca2430,{},{restore});
        Check(!std::memcmp(data,saved,40));
    }
    bool Return(int n,const char* const* args) {
        *reinterpret_cast<U*>(0x16875a0)=n;
        *reinterpret_cast<U*>(0x16875a4)=P(args);
        return Call(0xca2520)&255;
    }
};
} // namespace appplatform

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return appplatform::Run<appplatform::Original>(argc,argv);
}
