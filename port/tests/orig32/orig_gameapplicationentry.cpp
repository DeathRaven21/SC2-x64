#include "classic_locale.h"
#include "../gameapplicationentry_fixture.h"

namespace appentry {
namespace {
template<class T> void* Fn(T p) { return reinterpret_cast<void*>(p); }
Word& Field(Word a) { return *reinterpret_cast<Word*>(a); }
auto& Names() { return *reinterpret_cast<unsigned char*>(0x151ffa6); }
void Texture() { Text("texture"); }
void Batch() { Text("batch"); }
void Model() { Text("model"); }
void Animation() { Text("animation"); }
int __stdcall Prompt(Word window,const wchar_t* body,const wchar_t* title,Word flags) {
    Check(!window && !flags);
    Message(body,title);
    return 1;
}
void __attribute__((regparm(1))) CaptureTrace(const char* name) { Trace(name); }
Word __stdcall Process() { return 13; }
Word __stdcall Mask(Word process,Word* allowed,Word* machine) {
    Check(process==13);
    *allowed=Available();
    *machine=~Word{};
    return 1;
}
Word __stdcall Affinity(Word process,Word mask) {
    Check(process==13);
    Pin(mask);
    return 1;
}
Word __stdcall Keys(Word id,Word size,Word* data,Word flags) {
    Check(!flags);
    if (id%2) Apply(id,size,data);
    else Read(id,size,data);
    return 1;
}
Word __stdcall Construct(Word object) {
    Text("construct");
    Field(object+0x3c)=0;
    return object;
}
void __cdecl Play(Word object) {
    Check(!Field(object+0x3c));
    Loop(Names()!=0);
    Field(object+0x3c)=Word(Result());
}
void __stdcall Destroy(Word object) {
    Check(Field(object+0x3c)==Word(Result()));
    Field(object+0x3c)=0;
    Text("destroy");
}
double Duration() { return Seconds(); }
void __cdecl Runtime(const char* format,int h,int m,int s) {
    Check(!std::strcmp(format,"Run time: %dh%02dm%02ds"));
    char line[128]{};
    std::snprintf(line,sizeof(line),format,h,m,s);
    Text(line);
}
int __stdcall SystemMetric(int id) { return Metric(id); }
}

struct Original {
    Original() {
        // The helper, its command lookup, settings dispatch, time conversion
        // and report formatting run in this process. All external actions
        // and the actual game loop are replaced by transcript callbacks.
        HookJump(0xb81330,Fn(Ticks));
        HookJump(0x447530,Fn(Texture));
        HookJump(0x44ed20,Fn(Batch));
        HookJump(0x5d89c0,Fn(Model));
        HookJump(0x5da590,Fn(Animation));
        SetImport(0x10c58d0,Fn(Prompt));
        HookJump(0xc9ee10,Fn(CaptureTrace));
        SetImport(0x10c559c,Fn(Process));
        SetImport(0x10c557c,Fn(Mask));
        SetImport(0x10c5338,Fn(Affinity));
        HookJump(0xacbab0,Fn(Cache));
        SetImport(0x10c5868,Fn(Keys));
        HookJump(0xc9a1b0,Fn(Construct));
        HookJump(0x523150,Fn(Play));
        HookJump(0x4cfbb0,Fn(Duration));
        HookJump(0xb7d2b0,Fn(Runtime));
        SetImport(0x10c5850,Fn(SystemMetric));
        HookJump(0xc9e9c0,Fn(Destroy));
        SetImport(0x10c5b44,Fn(Text));
        SetImport(0x10c5b48,Fn(Dump));
    }
    int Start(int n,const char* const* args) {
        Field(0x16875a0)=n;
        Field(0x16875a4)=P(args);
        Names()=1;
        return int(Call(0xca2600));
    }
    void Report() { Call(0xca2880,{},{FaultCode(),P(&trial)}); }
};
} // namespace appentry

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return appentry::Exercise<appentry::Original>(argc,argv);
}
