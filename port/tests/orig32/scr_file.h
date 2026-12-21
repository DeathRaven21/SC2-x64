#pragma once
#include "scr_window.h"

namespace scrfile32 {
using namespace scrwx;
using Text=stats32::Text;
static U disk[23]{},fs[1]{},fsTable[5]{};
static U file[10]{};
static std::string bytes;
static void __cdecl Once() {}
static Text* __thiscall Resolve(U self,Text* out,const char* name,U info) {
    if (self!=P(fs) || info) std::abort();
    stats32::Init(*out,std::string(name)=="missing"?"":name);
    return out;
}
static U __cdecl Open(const char* name,U mode,U share) {
    if (mode!=1 || share!=0x40) std::abort();
    if (std::string(name)=="cannot-open") return 0;
    file[0]=file[2]=P(bytes.data());
    file[1]=U(bytes.size());
    return P(file);
}
static int __cdecl Get(U handle) {
    if (handle!=P(file) || file[1]) std::abort();
    return -1;
}
static int __cdecl Close(U handle) {
    if (handle!=P(file)) std::abort();
    return 0;
}
static void PrepareFile() {
    Prepare();
    W(0x18ca488)=P(disk);
    disk[22]=P(fs);
    fs[0]=P(fsTable);
    fsTable[3]=P(Fn(Resolve));
    HookJump(0x47b920,Fn(Once));
    HookJump(0xefad1b,Fn(Open));
    HookJump(0xf02421,Fn(Get));
    HookJump(0xf00d0b,Fn(Close));
}
struct Line { U vt; int image; Text number,source; };
struct List {
    U vt=0x13480dc;
    U rest[83]{};
    int current=0;
    U pad=0;
    Text name{};
    U proxy=0;
    Line *first=nullptr,*last=nullptr,*limit=nullptr;
    List() { name.capacity=15; }
    ~List() {
        Call(0x4f6870,{0,P(this)},{0});
    }
    bool Load(const std::string& path) {
        Text text{};
        stats32::Init(text,path.c_str());
        bool ok=Call(0x4f6920,{},{P(this),P(&text)})&255;
        Call(0x4034a0,{0,P(&text)});
        return ok;
    }
    int Size() const { return int((P(last)-P(first))/64); }
};
static_assert(sizeof(Line)==64 && sizeof(List)==0x184);
} // namespace scrfile32
