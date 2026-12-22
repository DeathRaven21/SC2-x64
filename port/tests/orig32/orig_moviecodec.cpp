#include "bvser.h"
#include "../moviecodec_fixture.h"

namespace moviecodec {
using bvser32::Word;
static U sink;
static U __stdcall Increment(U* v) { return ++*v; }
static U __stdcall Decrement(U* v) { return --*v; }
static void __cdecl ErrorSink(U fn) { sink=fn; Trace('e'); }
static void __cdecl Init() { Trace('i'); }
static U __cdecl Size(U slots,U e) { Check(e==0x1689270); Trace('W',slots); return WorkSize(); }
static void __cdecl Begin(U slots,U work,U n,U e) {
    Check(slots==4 && work && n==WorkSize() && e==0x1689270);
    Trace('A',n);
}
static void __cdecl Start(U e) { Check(e==0x1689270); Trace('+'); }
static void __cdecl Stop(U e) { Check(e==0x1689270); Trace('-'); }
static void __cdecl Shutdown() { Trace('s'); }
static U timer[14],sound[12];
static U __cdecl Reader() { return 0x224; }
static U __cdecl Allocate(U bytes,U heap,const char*,U align) {
    Check(heap==0x18c98f0 && align==4 && (bytes==0x38 || bytes==0x30));
    return bytes==0x38 ? P(timer) : P(sound);
}
static void __cdecl Free(U p,U n) { Check((p==P(timer) && n==56) || (p==P(sound) && n==48)); }
static U __cdecl Create(U heap,U reader,U clock,U audio,U error) {
    Check(heap==0x18c98f0 && reader==0x224 && clock==P(timer) && audio==P(sound) && error==0x1689270);
    Check(timer[0]==0x139c7bc && sound[0]==0x139c738);
    Trace('C');
    return 0x135;
}
static void Valid(U p,U err) { Check(p==0x135 && err==0x1689270); }
static void __thiscall Mode(U p,U mode,U e) { Valid(p,e);Trace('M',mode); }
static void __thiscall File(U p,const char* path,U e) {
    Valid(p,e);Check(!std::strcmp(path,"clip.usm"));Trace('F');
}
static void __thiscall Memory(U p,const char* path,U bytes,U e) {
    Valid(p,e);Check(path==source);Trace('B',bytes);
}
static void __thiscall Open(U p,U e) { Valid(p,e);Trace('H'); }
static void __thiscall Pump(U p,U e) { Valid(p,e);Trace('P',++step); }
static int __thiscall Decode(U p,U e) { Valid(p,e);Trace('D');return 0; }
static int __thiscall Info(U p,U out,U e) { Valid(p,e);Check(out!=0);return Header(); }
static U __thiscall Query(U p,U e) { Valid(p,e);return Status(); }
static void __thiscall Destroy(U p,U e) { Valid(p,e);Trace('X'); }
struct Original {
    U reader=0,clock=0,audio=0,decoder=0;
    void CheckMemory(U bytes,int align) {
        auto p=Call(0xa71800,{},{0,bytes,0,U(align)});
        Check(p%(align<=1?4:align)==0);
        std::memset(reinterpret_cast<void*>(p),0xd5,bytes);
        Check(!Call(0xa71860,{},{0,p}));
    }
    void Initialize() {
        Call(0xa73180);
        Check(Word(0x18f0324)!=0 && Word(0x18ca774)==1);
    }
    bool Open(bool memory) {
        U runtime=Word(0x18f0324);
        if (memory)
            decoder=Call(0xa71b10,{0,P(&clock),P(&reader)},{runtime,P(&audio),0,0,P(source),P(source)+trial%256});
        else {
            U name[7]={};
            std::strcpy(reinterpret_cast<char*>(name+1),"clip.usm");
            name[5]=8;
            name[6]=15;
            decoder=Call(0xa71ab0,{P(&audio),P(&clock)},{runtime,P(name),P(&reader)});
        }
        Check(reader==0x224 && clock==P(timer) && audio==P(sound));
        return decoder!=0;
    }
    void Close() {
        if (decoder) Call(0xf4f450,{0,decoder},{0x1689270});
        Call(0xa70680,{0,clock});
        Call(0xa702c0,{0,audio});
    }
    void Notification(const char* text,U a,U b) { Check(sink==0xa717b0);Call(sink,{},{P(text),a,b}); }
    void Release() { Call(0xa73200); Check(!Word(0x18f0324) && !Word(0x18ca774)); }
};
static void Prepare() {
    SetImport(0x10c5470,reinterpret_cast<void*>(Increment));
    SetImport(0x10c546c,reinterpret_cast<void*>(Decrement));
    HookJump(0xf4157e,reinterpret_cast<void*>(ErrorSink));
    HookJump(0xf414b0,reinterpret_cast<void*>(Init));
    HookJump(0xf52cc0,reinterpret_cast<void*>(Size));
    HookJump(0xf52ce0,reinterpret_cast<void*>(Begin));
    HookJump(0xf52c60,reinterpret_cast<void*>(Start));
    HookJump(0xf52c90,reinterpret_cast<void*>(Stop));
    HookJump(0xf411b5,reinterpret_cast<void*>(Shutdown));
    HookJump(0xf4155a,reinterpret_cast<void*>(Error));
    HookJump(0xa6f4f0,reinterpret_cast<void*>(Reader));
    HookJump(0xf40736,reinterpret_cast<void*>(Allocate));
    HookJump(0xf4067c,reinterpret_cast<void*>(Free));
    HookJump(0xf525f0,reinterpret_cast<void*>(Create));
    HookJump(0xf50030,reinterpret_cast<void*>(Mode));
    HookJump(0xf51e20,reinterpret_cast<void*>(File));
    HookJump(0xf4fe70,reinterpret_cast<void*>(Memory));
    HookJump(0xf52980,reinterpret_cast<void*>(Open));
    HookJump(0xf52a20,reinterpret_cast<void*>(Pump));
    HookJump(0xf4fe20,reinterpret_cast<void*>(Decode));
    HookJump(0xf502a0,reinterpret_cast<void*>(Info));
    HookJump(0xf4f4b0,reinterpret_cast<void*>(Query));
    HookJump(0xf4f450,reinterpret_cast<void*>(Destroy));
}
} // namespace moviecodec
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    moviecodec::Prepare();
    return moviecodec::Run<moviecodec::Original>(argc,argv);
}
