#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <fcntl.h>
#include <io.h>

namespace scriptobjser {
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void CheckText(const std::string& text,std::uintptr_t p) {
    if (!p) { Check(text=="NULL"); return; }
    const std::string prefix="[CScriptObject at 0x";
    Check(text.find(prefix)==0 && text.back()==']');
    Check(std::strtoull(text.c_str()+prefix.size(),nullptr,16)==p);
}

// Name the holder in both VM graphs. The destination binds that name to
// its own C++ instance, so pointer identity must be relative to each VM.
static const char* init=R"lua(
collectgarbage('stop')
local meta={}
current=setmetatable({},meta)
__serialize_name_for_object={[meta]='meta'}
__serialize_object_for_name={meta=meta}
function build(i)
    current[1]=i
    current[2]={current}
    current[3]='q\000z'..i
    current[4]=i%2==1
    if i%3==1 then current[2][2]=current[2] end
    if i%7==0 then setmetatable(current,nil) else setmetatable(current,meta) end
end
function check(i)
    assert(current[1]==i and current[2][1]==current and current[3]=='q\000z'..i)
    assert((current[2][2]==current[2])==(i%3==1) and current[4]==(i%2==1))
    assert((getmetatable(current)==meta)==(i%7~=0))
    assert(current._c_object==__serialize_object_for_name.holder and not IsDestroyed(current))
end
)lua";

template<class VM>
static int Run(unsigned count,const char* path) {
    _setmode(_fileno(stdout),_O_BINARY);
    auto* f=std::fopen(path,"w+b");
    if (!f) return 2;
    VM input,output;
    for (auto* vm:{&input,&output}) {
        vm->Run(init);
        vm->Attach();
        vm->Run("__serialize_name_for_object[current._c_object]='holder' "
                "__serialize_object_for_name.holder=current._c_object");
    }
    for (unsigned i=0;i<count;++i) {
        input.Pointer(i%2);
        std::rewind(f);
        input.Run("build("+std::to_string(i)+")");
        input.Save(f);
        auto n=std::ftell(f);
        Check(n>0 && n<65536);
        std::rewind(f);
        std::string bytes(n,0);
        Check(std::fread(bytes.data(),1,bytes.size(),f)==bytes.size());
        std::fwrite(bytes.data(),1,bytes.size(),stdout);
        std::rewind(f);
        output.Load(f);
        Check(std::ftell(f)==n);
        output.Run("check("+std::to_string(i)+")");
    }
    std::fclose(f);
    std::remove(path);
    return 0;
}
} // namespace scriptobjser
