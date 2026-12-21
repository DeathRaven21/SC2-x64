#pragma once
#include "classic_locale.h"
#include <cstdio>
#include <string>
#include <vector>

namespace reftest {
using U=uint32_t;
struct Type;
struct Ref { void* mObj; Type* mType; };
enum Token : int {};
inline Type* types[13];
inline void Register() {
    const U inits[]={0xb5d110,0xb5d330,0xb5d550,0xb5d770,0xb5d990,0xb5dbb0,0xb5ddd0,
                     0xb5dff0,0xb5e210,0xb5e520,0xb5e800,0xb5ea60,0xb65e60};
    for (int i=0;i<13;++i) types[i]=reinterpret_cast<Type*>(Call(inits[i]));
    if (Call(0xb5c4a0,{},{0x1574724})!=P(types[12])) std::abort();
    U base[30]{};
    Call(0x41f430,{},{P(base)});
    if (base[0]!=0x133b604 || Call(reinterpret_cast<U*>(base[0])[8],{0,P(base)})!=P(base)
        || Call((*reinterpret_cast<U**>(types[12]))[8],{0,P(types[12])})!=P(types[12])) std::abort();
    Call(0x41f110,{0,0,0,0,P(base)});
}

struct Text {
    U proxy;
    union { char small[16]; char* heap; };
    U size,capacity;
    Text() : proxy(0),small{},size(0),capacity(15) {}
    ~Text() { Call(0x4034a0,{0,P(this)}); }
    Text(const Text&)=delete;
    void assign(const char* s,size_t n) { Call(0x405770,{0,P(this)},{P(s),U(n)}); }
};
static_assert(sizeof(Text)==28);
inline const char* Data(const Text& s) { return s.capacity<16 ? s.small : s.heap; }

struct Type {
    U* slots;
    U words[14]{};
    struct Field { const char* name; Type* type; int offset,flags; const char* desc; };
    Field *first=nullptr,*end=nullptr,*cap=nullptr;
    U tail[7]{};
};
static_assert(sizeof(Type)==100);

struct Shape final : Type {
    unsigned kind;
    U* indexSlots;
    std::vector<Field> fields;

    explicit Shape(unsigned k) : kind(k) {
        static U vtable[]={0,0,0,P(reinterpret_cast<void*>(Name)),P(reinterpret_cast<void*>(Lexical)),
            P(reinterpret_cast<void*>(Set)),P(reinterpret_cast<void*>(Indexed)),
            P(reinterpret_cast<void*>(Pointer)),P(reinterpret_cast<void*>(Enum))};
        static U index[]={P(reinterpret_cast<void*>(Subscript)),P(reinterpret_cast<void*>(Count))};
        slots=vtable;
        indexSlots=index;
    }
    void Add(const char* name,Type* type,int offset,int flags,const char* desc) {
        fields.push_back({name,type,offset,flags,desc});
        first=fields.data();
        end=cap=first+fields.size();
    }
    static const char* __thiscall Name(Shape* s) {
        return s->kind==1 ? "array" : s->kind==2 ? "pointer" : "record";
    }
    static U __thiscall Lexical(Shape* s,U out,Ref*) {
        return Call(0x4058a0,{0,out},{P(Name(s))});
    }
    static bool __thiscall Set(Shape*,Ref*,const char*) { return false; }
    static void* __thiscall Indexed(Shape* s) { return s->kind ? &s->indexSlots : nullptr; }
    static void* __thiscall Pointer(Shape* s) { return s->kind==2 ? &s->indexSlots : nullptr; }
    static U __thiscall Enum(Shape*) { return 0; }
    static Ref* __thiscall Subscript(void*,Ref* out,std::vector<Ref>* entries,int index) {
        *out=entries->at(index);
        return out;
    }
    static int __thiscall Count(void*,std::vector<Ref>* entries) { return int(entries->size()); }
};
} // namespace reftest
