#include "special_directories.h"
#include "../specialfiles_fixture.h"
#include <shellapi.h>

namespace specialfiles {
using bvser32::Word;
static SearchData search;
static void Load(U handle,WIN32_FIND_DATAW* data) {
    auto& match=search.Current(handle);
    data->dwFileAttributes=match.directory?FILE_ATTRIBUTE_DIRECTORY:0;
    std::wcscpy(data->cFileName,match.name.c_str());
}
static U __stdcall First(const wchar_t* pattern,WIN32_FIND_DATAW* data) {
    U handle=search.Begin(pattern);
    if (handle!=~0u) Load(handle,data);
    return handle;
}
static int __stdcall Next(U handle,WIN32_FIND_DATAW* data) {
    if (!search.Advance(handle)) return 0;
    Load(handle,data);
    return 1;
}
static int __stdcall Close(U h) { search.End(h);return 1; }
static U __stdcall LastError() {
    return search.opened?search.Error():183;
}
static int __stdcall Info(const wchar_t* name,U how,WIN32_FILE_ATTRIBUTE_DATA* out) {
    Check(!how);
    std::putchar('I');
    Wide(name);
    if (run%5==0) return 0;
    out->dwFileAttributes=(run&1?FILE_ATTRIBUTE_DIRECTORY:0)|(run&2?FILE_ATTRIBUTE_READONLY:0);
    out->nFileSizeHigh=run;
    out->nFileSizeLow=Size();
    out->ftLastWriteTime={U(Time()),U(Time()>>32)};
    return 1;
}
static int __stdcall Local(const FILETIME* stamp,FILETIME* result) {
    Check(stamp->dwHighDateTime==U(Time()>>32) && stamp->dwLowDateTime==U(Time()));
    *result={19,42};
    return 1;
}
static int __stdcall System(const FILETIME* stamp,SYSTEMTIME* result) {
    Check(stamp->dwHighDateTime==42 && stamp->dwLowDateTime==19);
    auto d=Date();
    *result={WORD(d[0]),WORD(d[1]),WORD(d[3]),WORD(d[2]),WORD(d[4]),WORD(d[5]),WORD(d[6]),0};
    return 1;
}
static int __stdcall Shell(SHFILEOPSTRUCTW* request) {
    Check(!request->hwnd && !request->pTo);
    return Remove(request->wFunc,request->pFrom,request->fFlags);
}
static int __stdcall Duplicate(const wchar_t* from,const wchar_t* to,int fail) {
    return Copy(from,to,fail!=0);
}
static stats32::Text* __cdecl ErrorText(stats32::Text* result) {
    stats32::Init(*result,error);
    return result;
}
static void __cdecl Log(const char* format,const char* value) {
    char text[256];
    std::snprintf(text,sizeof(text),format,value);
    std::printf("L[%s]",text);
}
struct Original : specialdirs::Environment {
    Original() {
        SetImport(0x10c537c,reinterpret_cast<void*>(First));
        SetImport(0x10c5378,reinterpret_cast<void*>(Next));
        SetImport(0x10c5374,reinterpret_cast<void*>(Close));
        SetImport(0x10c552c,reinterpret_cast<void*>(LastError));
        SetImport(0x10c554c,reinterpret_cast<void*>(Info));
        SetImport(0x10c556c,reinterpret_cast<void*>(Local));
        SetImport(0x10c5568,reinterpret_cast<void*>(System));
        SetImport(0x10c561c,reinterpret_cast<void*>(Shell));
        SetImport(0x10c54a4,reinterpret_cast<void*>(Duplicate));
        HookJump(0x523a70,reinterpret_cast<void*>(ErrorText));
        HookJump(0xb7d2b0,reinterpret_cast<void*>(Log));
        for (U f:{0x1066560,0x108b3e0,0x108b3f0,0x108b400,0x108b410,0x108b420,0x108b430,0x108b440}) Call(f);
        for (U p=Word(0x1528298);p;p=Word(p+16))
            std::printf("%s %s %s\n",reinterpret_cast<char*>(Word(p+4)),reinterpret_cast<char*>(Word(p+8)),
                                     reinterpret_cast<char*>(Word(p+12)));
        Call(0x500e80,{0x1528294,0,0,0,0,P(state.wrapper)});
    }
    std::string Run(const std::string& code) {
        blueprint32::Run(state,code);
        Check(!search.opened && !state.Top());
        return blueprint32::Result(state);
    }
};
} // namespace specialfiles
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return specialfiles::Cases<specialfiles::Original>(argc,argv);
}