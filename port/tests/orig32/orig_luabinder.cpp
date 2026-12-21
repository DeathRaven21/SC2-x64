#include "script_state.h"
#include "../luabinder_fixture.h"

namespace luabinder {
using namespace script32;
static U& Word(U addr) { return *reinterpret_cast<U*>(addr); }
static int __cdecl Echo(U L) { return Call(0x41f670,{},{L}) ? 1 : 0; }
static int __cdecl Wrong(U) { std::abort(); }
struct Original {
    State vm;
    U group[4]{};
    U parent[2]{0x13462dc,1},derived[2]{0x13462dc,2};
    U echo[7]{},duplicate[7]{},method[7]{},p[6]{},d[6]{},alias[6]{},base[7]{},path[6]{};
    explicit Original(const std::string& s) {
        Call(0x500e50,{P(group),P("test")});
        U fn=P(reinterpret_cast<void*>(Echo)),bad=P(reinterpret_cast<void*>(Wrong));
        Call(0x41b130,{P(echo),P(group)},{P("echo"),fn,0,P("<global>"),P("first")});
        Call(0x41b130,{P(duplicate),P(group)},{P("echo"),bad,0,P("<global>"),P("second")});
        Call(0x41b130,{P(method),P(group)},{P("test"),fn,P(derived),P("class"),P("method")});
        Call(0x4d5860,{P(p),P(group)},{P("Parent"),P(parent),P("class")});
        Call(0x4d5860,{P(d),P(group)},{P("Derived"),P(derived),P("class")});
        Call(0x4d5860,{P(alias),P(group)},{P("Alias"),P(derived),P("class")});
        Call(0x63d610,{P(base),P(group)},{P(derived),P(parent),P("derived"),P("parent")});
        Call(0x4d5860,{P(path),P(group)},{P(s.c_str()),P(derived),P("class")});
        Check(!group[2] && group[1]==P(path) && path[4]==P(base) && base[4]==P(alias));
        Check(std::string(reinterpret_cast<const char*>(base[1]))=="base" && !*reinterpret_cast<char*>(path[3]) && !echo[4]);
    }
    ~Original() { Word(0x18ca4c8)=group[3]; }
    void Apply() {
        Call(0x500e80,{P(group),0,0,0,0,P(vm.wrapper)});
        Check(group[2]==1 && !Word(0x152829c) && Call(0x500ab0,{},{vm.Get(),1})==0);
    }
    int Top() { return vm.Top(); }
    bool Try(const std::string& s) { return (Call(0x501e00,{},{P(vm.wrapper),P(s.c_str())})&255)!=0; }
};

static void Setup() {
    for (U init:{0x1066540,0x1066560,0x10668e0,0x107fdf0}) Call(init);
    Check(Call(0x50e1f0)==0x1529338 && Word(0x1529344)==0x15282cc);
    Check(Word(0x15282d8)==0x1528294 && Word(0x15282a0)==0x1528284 && !Word(0x1528290));
    U group[4]{},item[5]{},other[5]{};
    Call(0x501420,{P(item),P(group)},{P("name"),P("class"),P("help")});
    Call(0x500e70,{P(other),P(group)});
    Check(group[1]==P(other) && other[4]==P(item) && !item[4] && item[0]==0x13496f4);
}
} // namespace luabinder

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    luabinder::Setup();
    return luabinder::Run<luabinder::Original>(argc>1 ? std::atoi(argv[1]) : 128);
}
