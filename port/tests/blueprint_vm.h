#pragma once
#include "bpdata_fixture.h"
#if defined(_WIN64) || defined(SC2_PORT_RUNTIME)
#include "blueprint_types.h"
#include "../src/moho/LuaReflect.h"
#include "../src/moho/ScriptState.h"
#else
#include "orig32/blueprint_types.h"
#endif

namespace bptest {
struct Environment {
#if defined(_WIN64) || defined(SC2_PORT_RUNTIME)
    Moho::ScriptState vm;
#else
    script32::State vm;
#endif
    bpdata::State L=vm.Get();

    // Only embedded, synthetic fixtures use this method. Archive inputs
    // below are literal tables pushed by the bounded data reader.
    void Synthetic(const std::string& table) {
#if defined(_WIN64) || defined(SC2_PORT_RUNTIME)
        Check(vm.Run("input="+table,"@fixture")==0);
        lua_getglobal(L,"input");
#else
        blueprint32::Run(vm,"input="+table);
        Call(0x46f8c0,{},{L,P("input")});
#endif
        Check(bpdata::Stack{L}.Top()==1);
    }
    bool Next(std::string& path,std::string& kind) { return bpdata::Read(stdin,L,path,kind); }
#if defined(_WIN64) || defined(SC2_PORT_RUNTIME)
    bool Apply(gpg::RRef ref) {
        Moho::LuaObject input(L,-1);
        lua_pop(L,1);
        auto result=Moho::REF_FromLua(input,ref,true);
        Check(!lua_gettop(L));
        return result;
    }
    std::string Snapshot(gpg::RRef ref) {
        auto output=Moho::REF_ToLua(ref,L);
        Check(output.Push());
        auto result=bpdata::Export(L,-1);
        lua_pop(L,1);
        Check(!lua_gettop(L));
        return result;
    }
#else
    bool Apply(U obj,U type) {
        U tmp[5]{},ref[]{obj,type};
        Call(0x46f450,{0,P(tmp)},{P(vm.wrapper),U(-1)});
        Call(0x426690,{},{L,1});
        auto ok=Call(0x504220,{},{tmp[0],tmp[1],tmp[2],tmp[3],tmp[4],P(ref),1});
        Check(!vm.Top());
        return (ok&255)!=0;
    }
    std::string Snapshot(U obj,U type) {
        U tmp[5]{},ref[]{obj,type};
        Call(0x5041b0,{},{P(tmp),P(ref),P(vm.wrapper)});
        Call(0x4267e0,{0,P(tmp)});
        auto result=bpdata::Export(L,-1);
        Call(0x426690,{},{L,1});
        Release(tmp);
        Check(!vm.Top());
        return result;
    }
#endif
};

inline bool InputMode(int argc,char** argv) {
    if (argc<2 || std::string_view(argv[1])!="--input") return false;
    _setmode(_fileno(stdin),_O_BINARY);
    _setmode(_fileno(stdout),_O_BINARY);
    return true;
}
inline void Print(const std::string& record,bool binary) {
    if (binary) {
        auto size=bpdata::U32(uint32_t(record.size()));
        Check(std::fwrite(size.data(),1,4,stdout)==4);
        Check(std::fwrite(record.data(),1,record.size(),stdout)==record.size());
        std::fflush(stdout);
    } else {
        std::string text;
        text.reserve(record.size()*2);
        for (unsigned char c:record) {
            static constexpr char hex[]="0123456789abcdef";
            text+=hex[c>>4];
            text+=hex[c&15];
        }
        std::puts(text.c_str());
    }
}
} // namespace bptest
