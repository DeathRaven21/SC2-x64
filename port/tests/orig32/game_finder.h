#pragma once
#include "async_network.h"
#include "classic_locale.h"
#include "../gamefinder_fixture.h"
#include <cstdarg>

// Fixture-local matchmaking table. Nothing is registered outside this process.
namespace gamefinder32 {
using namespace gamefinder;
using asyncnetwork32::Word;
using asyncnetwork32::B;
inline Trial* trial=nullptr;
inline U self=0,tick=0,matchSlots[28]{},userSlots[3]{},match=0,user=0;
template<class F> U Func(F f) { return P(reinterpret_cast<void*>(f)); }
inline Id WideAt(U address) {
    return (Id(Word(address+4))<<32)|Word(address);
}
inline void __cdecl Log(const char* format,...) {
    va_list args;
    va_start(args,format);
    std::printf(" [");
    std::vprintf(format,args);
    std::printf("]");
    va_end(args);
}
inline int __cdecl Print(char* out,size_t n,const char* format,va_list args) {
    return _vsnprintf(out,n,format,args);
}
inline void __cdecl WatchData(U cb,U type) {
    Check(cb==self+0x98 && type==505);
    Check(Call(Word(Word(cb)+8),{0,cb})==16);
    B(cb+4)|=1;
    Data(true);
}
inline void __cdecl RemoveData(U cb) {
    Check(cb==self+0x98);
    B(cb+4)&=~1;
    Data(false);
}
inline void __cdecl WatchList(U cb,Id id) {
    Check(cb==self+0x78 && Word(cb+8)==510);
    Check(Call(Word(Word(cb)+8),{0,cb})==4);
    List(id,true);
}
inline void __cdecl RemoveList(U cb,Id id) { Check(cb==self+0x78);List(id,false); }
inline U __cdecl Match() { return P(&match); }
inline U __cdecl User() { return trial->user()?P(&user):0; }
inline Id* __thiscall UserId(void*,Id* out) { *out=trial->user();return out; }
inline Id __thiscall Request(void*) { return trial->ticket(); }
inline Id* __thiscall At(void*,Id* out,U index) { *out=trial->at(index);return out; }
inline void __thiscall Max(void*,U count) { Limit(count); }
inline void __thiscall Range(void*,U distance) { Distance(distance); }
inline void __thiscall String(void*,const char* key,const char* value,int cmp) { Filter(key,value,cmp); }
inline void __thiscall NumberFilter(void*,const char* key,int value,int cmp) { Numeric(key,value,cmp); }
inline void __thiscall NearFilter(void*,const char* key,int value) { Near(key,value); }
inline const char* __thiscall Value(void*,Id id,const char* key) {
    static std::string output;
    output=trial->data(id,key);
    return output.c_str();
}
inline bool __thiscall NeedData(void*,Id lobby) { RequestData(lobby);return true; }
inline bool __cdecl Option(const char* key,U count) {
    Check(!count && std::strcmp(key,"/findmismatchedbuilds")==0);
    return trial->mismatch();
}
inline void __cdecl Step() {
    std::printf(" step");
    Check(++tick<20);
    U cb=self+0x78;
    U n=trial->count();
    Id id=trial->ticket();
    auto event=[&](Id request,bool failed) {
        Call(Word(Word(cb)),{0,cb},{P(&n),U(failed),U(request),U(request>>32)});
    };
    if (tick==1) event(id+1,true);
    if (tick==1+trial->i%3) {
        if (trial->failed() || trial->i%2) event(id,trial->failed());
        else Call(Word(Word(cb)+4),{0,cb},{P(&n)});
    }
}
inline void __cdecl Result(U ok) { Done((ok&255)!=0); }
inline float Rating(U address) {
    float result;
    std::memcpy(&result,reinterpret_cast<void*>(address),4);
    return result;
}
inline void __cdecl Found(U g) {
    using sti32::strings::Text;
    Listing{WideAt(g),WideAt(g+8),WideAt(g+0x38),Text(g+0x84),
            Text(g+0x48),Text(g+0x64),Text(g+0xa0),Text(g+0x100),Text(g+0x11c),
            Text(g+0x138),Text(g+0x180),int(Word(g+0xfc)),int(Word(g+0xd4)),
            B(g+0x24),B(g+0x25),Word(g+0x1a0),bool(B(g+0xd0)),bool(B(g+0x154)),
            bool(B(g+0x17c)),bool(B(g+0x19c)),bool(B(g+0x1a5)),bool(B(g+0x1b7)),
            Rating(g+0x1a8),Rating(g+0x1ac),Rating(g+0x1b0)}.Print();
}
inline U NameKey(const char* key) {
    U p=0;
    Call(0xb92960,{0,0,0,0,0,P(&p)},{P(key)});
    return p;
}
inline void Prepare() {
    asyncnetwork32::Prepare();
    HookJump(0xb7d2b0,reinterpret_cast<void*>(Log));
    HookJump(0xf21edc,reinterpret_cast<void*>(Print));
    HookJump(0x41f790,reinterpret_cast<void*>(Option));
    SetImport(0x10c5b18,reinterpret_cast<void*>(WatchList));
    SetImport(0x10c5b1c,reinterpret_cast<void*>(RemoveList));
    SetImport(0x10c5b28,reinterpret_cast<void*>(Match));
    SetImport(0x10c5b30,reinterpret_cast<void*>(User));
    SetImport(0x10c5b34,reinterpret_cast<void*>(WatchData));
    SetImport(0x10c5b38,reinterpret_cast<void*>(RemoveData));
    SetImport(0x10c5b40,reinterpret_cast<void*>(Step));
    matchSlots[4]=Func(Request);
    matchSlots[5]=Func(String);
    matchSlots[6]=Func(NumberFilter);
    matchSlots[7]=Func(NearFilter);
    matchSlots[9]=Func(Range);
    matchSlots[10]=Func(Max);
    matchSlots[11]=Func(At);
    matchSlots[18]=Func(Value);
    matchSlots[27]=Func(NeedData);
    userSlots[2]=Func(UserId);
    match=P(matchSlots);
    user=P(userSlots);
}
struct Original {
    alignas(8) U finder[0xb0/4]{};
    explicit Original(Trial& t) {
        trial=&t;
        tick=0;
        self=P(finder);
        B(0x18f2340)=t.enabled();
        Check(Call(0xaf8f50,{},{self})==self);
        Check(Word(self)==0x13a27f0 && Word(self+0x44) && Word(self+0x58) && Word(self+0x70));
        Call(0xafa640,{0,0,0,0,self},{Func(Result)});
    }
    ~Original() {
        Call(0xaf9070,{0,self},{0});
        Check(!asyncnetwork32::liveEvents);
    }
    bool Valid(Id id) { return bool(Call(0xaf8ea0,{0,0,0,0,P(&id)})&255); }
    void Show() { State(Word(self+0x20),B(self+8),Word(self+0x4c),Word(self+0x50),WideAt(self+0x88)); }
    void Terms(const std::vector<std::string>& terms) {
        U raw=P(std::calloc(terms.size(),28)),end=raw;
        for (const auto& s:terms) {
            Word(end+24)=15;
            Call(0x405770,{0,end},{P(s.data()),U(s.size())});
            end+=28;
        }
        // This entry consumes its by-value vector including all strings.
        Call(0xafa080,{0,self},{0,raw,end,end});
        U p=Word(self+0x34);
        for (const auto& s:terms) {
            Check(sti32::strings::Text(p)==s);
            p+=28;
        }
        Check(p==Word(self+0x38));
    }
    void FilterSet() {
        Call(0xafa1d0,{},{self,NameKey("Unused"),NameKey("drop")});
        for (auto key:{"A","Z","B","C","D","E","Y","X","W","V"})
            Call(0xafa1d0,{},{self,NameKey(key),NameKey("drop")});
        Call(0xafa120,{0,self});
        Check(Word(self+0x34)==Word(self+0x38));
        Call(0xafa1d0,{},{self,NameKey("Name"),NameKey("first")});
        Call(0xafa3a0,{0,self},{NameKey("SlotsInUse"),trial->i%5,~1u});
        Call(0xafa4c0,{0,self},{NameKey("Avg"),trial->i+19});
        Call(0xafa1d0,{},{self,NameKey("Name"),NameKey("second")});
    }
    void Listen() { Call(0xafa5d0,{0,self},{Func(Found)}); }
    void Search() { Call(0xaf9f30,{0,self},{trial->flags(),trial->distance()}); }
    void Pump() { asyncnetwork32::Pump(); }
    void Cancel() { Call(0xae47b0,{0,0,0,0,self}); }
    void Update(Id id,Id member) {
        Id data[2]={id,member};
        U cb=self+0x98;
        if (member==id) Call(Word(Word(cb)+4),{0,cb},{P(data)});
        else Call(Word(Word(cb)),{0,cb},{P(data),0,0,0});
    }
    void Lookup(Id id) {
        Id out=17;
        U ok=Call(0xafa680,{0,P(&id),self},{P(&out)});
        std::printf(" lookup%u.%llx",ok&255,Wide(out));
    }
    void Clear() { Call(0xaf9eb0,{0,self}); }
};
} // namespace gamefinder32
