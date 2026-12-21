#include "classic_locale.h"
#include <cstdio>
#include <cstring>

using U=uint32_t;
using Type=U;
static U Word(U p) { return *reinterpret_cast<const U*>(p); }
static void Register() {
    // Invoke only the original type constructors. Serializer helpers run
    // separately at first archive construction, after this startup pass.
    for (U init : {
        0x401020,0x4022f0,0x4034e0,0x403660,0x406610,0x406860,0x4079c0,
        0x407fc0,0x4083b0,0x408bb0,0x40a1e0,0x410810,0x410970,0x411680,
        0x411a70,0x41bfa0,0x41c270,0x41c4e0,0x41e320,0x422910,
        0xb5ad30,0xb5ae60,0xb5cff0,0xb5d110,0xb5d330,0xb5d550,0xb5d770,
        0xb5d990,0xb5dbb0,0xb5ddd0,0xb5dff0,0xb5e210,0xb5e520,0xb5e800,
        0xb5ea60,0xb5ec70,0xb5edb0,0xb65e60,0xb6fe20,0xb700d0
    }) Call(init);
}
static void Initialize() { Call(0xb5c500); }
static unsigned Count() { U v=Call(0xb5c960); return (Word(v+8)-Word(v+4))/4; }
static Type At(unsigned i) { return Call(0xb5ca10,{},{i}); }
static const char* Name(Type t) { return reinterpret_cast<const char*>(Call(Word(Word(t)+12),{0,t})); }
static Type Find(const char* s) { return Call(0xb5c9c0,{},{P(s)}); }
static unsigned Flags(Type t) {
    U f=Word(t+4);
    return (f&1) | ((f>>7)&2) | (Word(t+12)<<2);
}
static bool IsClass(Type t,Type b) { return (Call(0xb5cc50,{b,t})&255)!=0; }
struct Object { U* table; Type type; };
static Type __thiscall ClassOf(Object* self) { return self->type; }
static bool InstanceOf(Type t,Type b) {
    U getClass=P(reinterpret_cast<void*>(ClassOf));
    Object obj{&getClass,t};
    return IsClass(P(&obj),b);
}
static void ExerciseBase(Type t,Type b,unsigned n) {
    U local[25]{};
    auto* x=n%2 ? static_cast<U*>(std::malloc(sizeof local)) : local;
    Call(0xb5cb00,{0,P(x)});
    x[3]=n;
    Call(0xb5c690,{0,P(x)});
    if (x[3]!=n || (x[1]&0xffff)) std::abort();
    U field[]{P("test"),t,0,0,0},base[]{P("base"),b,8,0,0};
    Call(0x410bb0,{P(x+14)},{P(field)});
    Call(0xb5c720,{0,0,0,0,P(base)},{P(x)});
    if (!x[11] || !x[15]) std::abort();
    Call(0xb5cb80,{0,P(x)},{n%2});
    if (!(n%2) && (x[11] || x[12] || x[13] || x[15] || x[16] || x[17])) std::abort();
}
#include "../rtstartup_script.inc"
struct Extra { U words[25]; U id; };
struct Descriptor { U vt, spare; char name[32]; };
static void __thiscall Init(Extra* self) { OnInit(self->id); }
static const char* __thiscall ExtraName(Extra* self) { return extraNames[self->id]; }
static void Add(unsigned i) {
    static Extra types[5]{};
    static Descriptor descriptors[5]{};
    static U table[11]{};
    if (!table[0]) {
        std::memcpy(table,reinterpret_cast<const void*>(0x13a5f90),sizeof table);
        table[3]=P(reinterpret_cast<void*>(ExtraName));
        table[9]=P(reinterpret_cast<void*>(Init));
    }
    if (extraKeys[i]) std::strcpy(descriptors[i].name,extraKeys[i]);
    auto* p=types+i;
    Call(0xb5cb00,{0,P(p)});
    p->words[0]=P(table);
    p->id=i;
    Call(0xb5c470,{},{i ? P(descriptors+i) : 0,P(p)});
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return Run(argc>1 ? unsigned(std::atoi(argv[1])) : 2048);
}
