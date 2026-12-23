#pragma once
#include "bvser.h"
#include "statvalues.h"
#include "../saveloadfiles_fixture.h"
#include <ctime>
#include <cwchar>

namespace saveloadfiles {
using bvser32::Word;
using Text=stats32::Text;
constexpr U menu=0x18f73b0;

static void __cdecl Enumerate(U kind,Text* dir,Text* suffix,U tree) {
    Check(kind==(Campaign()?3u:0u) && !dir->size && !suffix->size);
    stats32::Init(*dir,root);
    stats32::Init(*suffix,Suffix());
    for (auto& pair:rows) {
        Text owner{};
        stats32::Init(owner,pair.first.c_str());
        U bucket=Call(0xacd400,{0,P(&owner)},{tree});
        for (auto& name:pair.second) {
            Text file{};
            stats32::Init(file,name.c_str());
            Call(0x414940,{bucket},{P(&file)});
            stats32::Take(file);
        }
        stats32::Take(owner);
    }
}
static U __cdecl Current(Text* out) { stats32::Init(*out,Profile());return P(out); }
static U __thiscall Root(Text* out) { stats32::Init(*out,root);return P(out); }
extern "C" __attribute__((used)) inline U __cdecl SaveExtension(Text* out,U campaign) {
    Check(campaign==Campaign());
    stats32::Init(*out,Suffix());
    return P(out);
}
static __attribute__((naked)) void Extension() {
    asm volatile("pushl 4(%esp);pushl %eax;call _SaveExtension;addl $8,%esp;ret");
}
static U __thiscall Owner(U* out,U self) {
    Check(SignedIn() && self==Word(0x18f207c));
    Text value{};
    stats32::Init(value,Account());
    Check(value.capacity>=16);
    *out=P(value.c_str());
    return P(out);
}
static int __stdcall Info(const wchar_t* name,U kind,WIN32_FILE_ATTRIBUTE_DATA* out) {
    Check(!kind);
    Stamp value{};
    if (!Attributes(std::string(name,name+std::wcslen(name)),value)) return 0;
    *out={};
    out->ftLastWriteTime={U(value),U(value>>32)};
    return 1;
}
static int __stdcall Adjust(const FILETIME* time,FILETIME* result) { *result=*time;return 1; }
static int __stdcall Convert(const FILETIME* time,SYSTEMTIME* result) {
    auto d=Local((Stamp(time->dwHighDateTime)<<32)|time->dwLowDateTime);
    *result={WORD(d[0]),WORD(d[1]),WORD(d[3]),WORD(d[2]),WORD(d[4]),WORD(d[5]),WORD(d[6]),0};
    return 1;
}
static std::int64_t __cdecl Clock(void*) { return Now(); }
static void __cdecl Fill(void* data) {
    Stamp s;
    U ms;
    Sample(s,ms);
    std::memcpy(data,&s,8);
    std::memcpy(static_cast<char*>(data)+8,&ms,2);
}
struct OriginalServices {
    U account[0x360/4]{};
    OriginalServices() {
        bvser32::Redirect();
        HookJump(0xacc2c0,reinterpret_cast<void*>(Enumerate));
        HookJump(0xacbf30,reinterpret_cast<void*>(Root));
        HookJump(0xacbfe0,reinterpret_cast<void*>(Extension));
        HookJump(0xac7a30,reinterpret_cast<void*>(Current));
        HookJump(0xb03040,reinterpret_cast<void*>(Owner));
        HookJump(0xf012b6,reinterpret_cast<void*>(Clock));
        HookJump(0xf02e5c,reinterpret_cast<void*>(Fill));
        HookJump(0xf0311f,reinterpret_cast<void*>(_localtime64));
        SetImport(0x10c554c,reinterpret_cast<void*>(Info));
        SetImport(0x10c556c,reinterpret_cast<void*>(Adjust));
        SetImport(0x10c5568,reinterpret_cast<void*>(Convert));
    }
    void Begin() {
        Word(0x18f207c)=i%5?P(account):0;
        reinterpret_cast<unsigned char*>(account)[0x359]=SignedIn();
        *reinterpret_cast<unsigned char*>(menu+0x52)=Campaign();
    }
    ~OriginalServices() { Word(0x18f207c)=0; }
};
} // namespace saveloadfiles
