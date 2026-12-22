#pragma once
#include "bvser.h"
#include <cstdarg>
#include <cstdint>

// One synthetic profile in this process. Supply every platform callback
// locally and clear the registration flag when the owner unregisters.
namespace profile32 {
using U=unsigned;
using Id=std::uint64_t;
using bvser32::Word;
inline unsigned char& B(U p) { return *reinterpret_cast<unsigned char*>(p); }
inline Id Wide(U p) { return Word(p)|(Id(Word(p+4))<<32); }
template<class F> inline U Func(F f) { return P(reinterpret_cast<void*>(f)); }
inline void __cdecl Discard(const char*,...) {}
inline int __cdecl Print(char* out,std::size_t length,const char* fmt,...) {
    std::va_list args;
    va_start(args,fmt);
    int result=std::vsnprintf(out,length,fmt,args);
    va_end(args);
    return result;
}

template<class Host> struct Services {
    static inline U callbacks[40]{},stats=P(callbacks);
    static inline U utilsTable[10]{},utils=P(utilsTable);
    static inline U userTable[3]{},user=P(userTable);
    static U __cdecl Stats() { return Host::HasStats()?P(&stats):0; }
    static U __cdecl User() { return Host::HasUser()?P(&user):0; }
    static U __cdecl Utils() { return P(&utils); }
    static U __thiscall App(U) { return Host::App(); }
    static bool __thiscall LoggedOn(U) { return Host::LoggedOn(); }
    static Id* __thiscall Identity(U,Id* out) { *out=Host::UserId();return out; }
    static Id __thiscall Request(U,Id id) { return Host::Request(id); }
    static void Watch(U cb,Id token,bool active) {
        Host::Watch(Word(cb+8),Call(bvser32::Slot(cb,2),{0,cb}),token,active);
    }
    static void __cdecl Bind(U cb,U id) {
        B(cb+4)|=1;
        Word(cb+8)=id;
        Watch(cb,0,true);
    }
    static void __cdecl Unbind(U cb) {
        B(cb+4)&=~1;
        Watch(cb,0,false);
    }
    static void __cdecl Start(U cb,Id id) { Watch(cb,id,true); }
    static void __cdecl Stop(U cb,Id id) { Watch(cb,id,false); }
    static void Prepare() {
        bvser32::Redirect();
        HookJump(0xb7d2b0,(void*)Discard);
        HookJump(0xf056e4,(void*)Print);
        SetImport(0x10c5b14,(void*)Stats);
        SetImport(0x10c5b18,(void*)Start);
        SetImport(0x10c5b1c,(void*)Stop);
        SetImport(0x10c5b30,(void*)User);
        SetImport(0x10c5b34,(void*)Bind);
        SetImport(0x10c5b38,(void*)Unbind);
        SetImport(0x10c5b4c,(void*)Utils);
        callbacks[14]=Func(Request);
        utilsTable[9]=Func(App);
        userTable[1]=Func(LoggedOn);
        userTable[2]=Func(Identity);
    }
};

inline void Deliver(U cb,U data) { Call(bvser32::Slot(cb,1),{0,cb},{data}); }
inline void Deliver(U cb,U data,bool failed,Id token) {
    Call(bvser32::Slot(cb,0),{0,cb},{data,U(failed),U(token),U(token>>32)});
}
} // namespace profile32
