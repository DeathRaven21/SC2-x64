#pragma once
#include "../src/moho/AnimBlueprint.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/ScriptState.h"
#include "animbp_fixture.h"
#include <memory>

namespace animtest {
using namespace Moho;
struct Fixture {
    ScriptState vm;
    lua_State* L=vm.Get();
    template<class T> static void Metadata() {
        auto* t=gpg::RTYPE_Of<T>();
        Check(t && t->mSize==sizeof(T));
        std::printf("%s %d %d %d\n",t->GetName(),t->mVersion,!!t->mSerSaveConstructArgs,!!t->mSerLoadConstruct);
        for (const auto& f:t->mFields) {
            unsigned rank=0;
            for (const auto& g:t->mFields) rank+=g.mOffset<f.mOffset;
            Check(f.mOffset>=0 && f.mOffset+f.mType->mSize<=t->mSize);
            std::printf("%s %s %u %u %s\n",f.mName,f.mType->GetName(),rank,unsigned(f.mV),f.mDesc ? f.mDesc : "");
        }
    }
    template<class T> static void Enum() {
        auto* t=static_cast<gpg::REnumType*>(gpg::RTYPE_Of<T>());
        Check(t && t->mSize==4 && !t->mSerLoad && !t->mSerSave);
        std::printf("%s %s",t->GetName(),t->mPrefix);
        for (auto& e:t->mEnums) std::printf(" %d=%s",e.mValue,e.mName);
        std::puts("");
    }
    void Run(const std::string& s) { Check(!vm.Run(s,"@animtest") && !lua_gettop(L)); }
    bool Read(std::string& path,std::string& kind) {
        if (!bpdata::Read(stdin,L,path,kind)) return false;
        lua_setglobal(L,"input");
        return true;
    }
    void Load(RBlueprint& bp) {
        auto ref=bp.GetDerivedObjectRef();
        Check(ref.mObj==&bp && ref.mType==bp.GetClass());
        lua_getglobal(L,"input");
        LuaObject arg(L,-1);
        lua_pop(L,1);
        bp.Load(arg);
        Check(!lua_gettop(L));
    }
    void Print() {
        Run("result=encode(input)");
        lua_getglobal(L,"result");
        std::printf(" %s\n",lua_tostring(L,-1));
        lua_pop(L,1);
    }
};
struct Spec : RRuleGameRules {
    int serial=0;
    int NextBlueprintOrdinal() override { return ++serial; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
} // namespace animtest
