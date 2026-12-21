#include "gpg/RType.h"
#include "../src/moho/IdPoolReflect.h"
#include "../src/moho/LuaConsole.h"
#include "../src/moho/RandomStream.h"
#include "../src/moho/SMinMax.h"
#include "../src/moho/StatReflect.h"
#include "../src/moho/Task.h"
#include <cstdio>
#include <cstdlib>

using Type=gpg::RType*;
static void Register() {
    Moho::IDPOOL_RegisterReflection();
    Moho::TASK_RegisterReflection();
    Moho::MINMAX_RegisterReflection();
    Moho::RANDOM_RegisterReflection();
    Moho::STATS_RegisterReflection();
    Moho::LuaConsole::RegisterReflection();
}
static void Initialize() { gpg::RTYPE_InitAll(); }
static unsigned Count() { return unsigned(gpg::RTYPE_GetList().size()); }
static Type At(unsigned i) { return gpg::RTYPE_At(int(i)); }
static const char* Name(Type t) { return t->GetName(); }
static Type Find(const char* s) { return gpg::RTYPE_FindNamed(s); }
static unsigned Flags(Type t) {
    return t->mInitStarted | (unsigned(t->mInitFinished)<<1) | (unsigned(t->mVersion)<<2);
}
static bool IsClass(Type t, Type b) { return t->IsA(b); }
struct Object final:gpg::RObject {
    Type type;
    explicit Object(Type t):type(t) {}
    Type GetClass() const override { return type; }
    gpg::RRef GetDerivedObjectRef() override { return {this,type}; }
};
static bool InstanceOf(Type t, Type b) { return Object(t).IsA(b); }

struct Bare final:gpg::RType {
    const char* GetName() const override { return "bare"; }
};
static void ExerciseBase(Type t,Type b,unsigned n) {
    auto apply=[&](Bare& x) {
        x.mVersion=int(n);
        x.Init();
        if (x.mVersion!=int(n) || x.mInitStarted || x.mInitFinished) std::abort();
        x.mFields.push_back({"test",t,0});
        x.AddBase({"base",b,8});
    };
    if (n%2) {
        auto* x=new Bare;
        apply(*x);
        delete static_cast<Type>(x);
    } else {
        Bare x;
        apply(x);
    }
}
#include "rtstartup_script.inc"
template<unsigned I> struct Extra final:gpg::RType {
    const char* GetName() const override { return extraNames[I]; }
    void Init() override { OnInit(I); }
};
template<unsigned I> static void AddOne() {
    static Extra<I> type;
    gpg::RTYPE_Register(I==0 ? nullptr : &typeid(Extra<I>),&type,extraKeys[I]);
}
static void Add(unsigned i) {
    void (*const add[])()={AddOne<0>,AddOne<1>,AddOne<2>,AddOne<3>,AddOne<4>};
    add[i]();
}
int main(int argc,char** argv) {
    return Run(argc>1 ? unsigned(std::atoi(argv[1])) : 2048);
}
