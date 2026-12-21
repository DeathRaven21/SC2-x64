#include "orig32.h"
#include "../binaryvalues_fixture.h"
using namespace binary;

struct Archive {
    U obj[0x44/4]{};
    Archive(U ctor,FILE* f) {
        U handle[]{P(f),0};
        Call(ctor,{0,0,0,0,P(obj),P(handle)});
    }
    U Invoke(U i,std::initializer_list<U> args={}) {
        return Call(reinterpret_cast<const U*>(*obj)[i],{0,P(obj)},args);
    }
    ~Archive() { Invoke(0,{0}); }
};
struct Writer:Archive {
    explicit Writer(FILE* stream):Archive(0xb5b980,stream) {}
    void Write(const Record& r) {
        auto wide=[&](U slot,uint64_t v){ Invoke(slot,{U(v),U(v>>32)}); };
        Invoke(14,{U(r.vBool)});
        Invoke(13,{U(r.vChar)});
        Invoke(12,{U(r.vUChar)});
        Invoke(11,{U(r.vShort)});
        Invoke(10,{U(r.vUShort)});
        Invoke(9,{U(r.vInt)});
        Invoke(8,{U(r.vUInt)});
        Invoke(7,{U(r.vLong)});
        Invoke(6,{U(r.vULong)});
        wide(5,r.vInt64);
        wide(4,r.vUInt64);
        Invoke(3,{floats::Bits(r.vFloat)});
        Invoke(1,{P(r.data),r.used});
    }
};
struct Reader:Archive {
    explicit Reader(FILE* stream):Archive(0xb5b340,stream) { Check((Invoke(1)&255)==1); }
    void Read(Record& r) {
        Invoke(15,{P(&r.vBool)});
        Invoke(14,{P(&r.vChar)});
        Invoke(13,{P(&r.vUChar)});
        Invoke(12,{P(&r.vShort)});
        Invoke(11,{P(&r.vUShort)});
        Invoke(10,{P(&r.vInt)});
        Invoke(9,{P(&r.vUInt)});
        Invoke(8,{P(&r.vLong)});
        Invoke(7,{P(&r.vULong)});
        Invoke(6,{P(&r.vInt64)});
        Invoke(5,{P(&r.vUInt64)});
        Invoke(4,{P(&r.vFloat)});
        Invoke(2,{P(r.data),r.used});
    }
    void Short(unsigned long long& x) { Invoke(5,{P(&x)}); }
};
static void Construct(U index,U flags) {
    struct Info { void *obj,*type,*shared,*control; int state; bool load; } s{};
    s.load=(index&1)!=0;
    U type=P(objects+2);
    U ref[]{index&2 ? P(objects) : 0,index&4 ? type : 0};
    U first[]{0,1,1},second[]{0,1,1};
    U a[]{P(objects),P(first)},b[]{P(objects+1),P(second)},empty[2]{};
    auto dump=[&]() { Trace(s.obj,s.type,s.shared,s.state,s.load,first[1],second[1]); };
    Call(0xb66a30,{P(&s),P(ref)},{flags}); dump();
    Call(0xb66a50,{P(&s),P(ref)},{~flags}); dump();
    Call(0xb66a70,{P(&s),P(ref)},{flags}); dump();
    Regs st{0,0,0,0,P(&s)};
    Call(0xb66a90,st,{P(a),type}); dump();
    Call(0xb66a90,st,{P(a),0}); dump();
    Call(0xb66a90,st,{P(b),type}); dump();
    Call(0xb66a30,{P(&s),P(ref)},{0}); dump();
    Call(0xb66a90,st,{P(empty),0}); dump();
}
#include "../binaryvalues_script.inc"

static size_t __cdecl Read(void* p,size_t size,size_t count,FILE* f) { return std::fread(p,size,count,f); }
static size_t __cdecl Write(const void* p,size_t size,size_t count,FILE* f) { return std::fwrite(p,size,count,f); }
static int __cdecl NoExit(void*) { return 0; }
static int __cdecl End(FILE* f) { return std::feof(f); }
static int __cdecl Error(FILE* f) { return std::ferror(f); }
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    HookJump(0xefdfec,reinterpret_cast<void*>(NoExit));
    HookJump(0xf04eea,reinterpret_cast<void*>(Read));
    HookJump(0xf01469,reinterpret_cast<void*>(Write));
    HookJump(0xf058f5,reinterpret_cast<void*>(End));
    HookJump(0xf05929,reinterpret_cast<void*>(Error));
    return Run(argc>1 ? U(std::atoi(argv[1])) : 4096,"binaryvalues_orig.tmp");
}
