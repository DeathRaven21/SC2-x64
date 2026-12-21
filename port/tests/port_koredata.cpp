#include "kore_runtime.h"
#include "../src/moho/KoreArchiveInternal.h"
#include "../src/moho/LuaFactory.h"
#include "../src/moho/RandomStream.h"
#include "gpg/Archive.h"
#include <cstring>
namespace koredata {
using namespace Moho;
static void NativeReferences() {
    using namespace Moho::Kore::detail;
    unsigned raw[8]{};
    auto* f=std::fopen("koredata64.tmp","w+b");
    if (!f) std::abort();
    {
        gpg::BinaryWriteArchive a(std::shared_ptr<FILE>(f,[](FILE*){}));
        auto nil=NativeClosureRef(nullptr);
        if (nil.mObj || nil.mType) std::abort();
        WriteNativeClosure(a,nullptr,nullptr);
        auto ref=NativeClosureRef(raw);
        if (ref.mObj!=raw || ref.mType) std::abort();
        try {
            WriteNativeClosure(a,raw,nullptr);
            std::abort();
        } catch (const std::runtime_error&) {}
        a.PreRegisterOwned(ref);
        WriteNativeClosure(a,raw,nullptr);
    }
    std::rewind(f);
    for (int c;(c=std::fgetc(f))!=EOF;) std::printf("%02x",c);
    std::puts("");
    std::fclose(f);
    std::remove("koredata64.tmp");
}

struct VM : korelua::VM {
    gpg::RType* type=gpg::RTYPE_Of<CRandomStream>();
    void Seed(unsigned i,unsigned seed) {
        auto storage=LuaPushDefault(L,type);
        auto* s=static_cast<CRandomStream*>(storage.object);
        s->mTwister.Seed(seed);
        for (unsigned j=0;j<(i*41)%625;++j) s->mTwister.Next();
        s->mSpare=float(i%23)*0.25f;
        s->mHasSpare=i%2;
        lua_setglobal(L,"stream");
    }
    void Metatable(const char* name) {
        lua_getglobal(L,"stream");
        lua_getglobal(L,name);
        lua_setmetatable(L,-2);
        lua_pop(L,1);
    }
    void Verify() {
        lua_getglobal(L,"restored");
        auto** header=static_cast<gpg::RType**>(lua_touserdata(L,-1));
        if (!header || *header!=type || lua_gettop(L)!=1) std::abort();
        auto* s=reinterpret_cast<CRandomStream*>(header+1);
        for (unsigned j=0;j<9;++j) std::printf("%08x ",s->mTwister.Next());
        unsigned bits;
        std::memcpy(&bits,&s->mSpare,sizeof(bits));
        std::printf("%08x %d\n",bits,int(s->mHasSpare));
        lua_pop(L,1);
    }
};
} // namespace koredata
#include "koredata_script.inc"
int main(int argc,char** argv) {
    Moho::RANDOM_RegisterReflection();
    gpg::RTYPE_Of<Moho::CMersenneTwister>();
    gpg::RTYPE_Of<Moho::CRandomStream>();
    gpg::SER_RunHelpers();
    koredata::NativeReferences();
    {
        koredata::VM input,output;
        input.Seed(1,2);
        input.Run("data=serialize.tostring(stream)");
        lua_getglobal(input.L,"data");
        size_t n=0;
        auto* bytes=lua_tolstring(input.L,-1,&n);
        lua_pushlstring(output.L,bytes,n);
        lua_setglobal(output.L,"data");
        lua_pop(input.L,1);
        output.Run("assert(not pcall(serialize.fromstring,data))");
        Moho::LuaRegisterUserDataType(output.L,output.type);
        output.Run(R"lua(
            local load=serialize.fromstring
            local function reject(pattern,sub)
                local bad,n=string.gsub(data,pattern,sub,1)
                assert(n==1 and not pcall(load,bad))
            end
            reject('CMersenneTwister','KoreObject')
            reject('CRandomStream','lua_State')
            reject('UserData','CRandomStream')
            assert(not pcall(load,string.sub(data,1,200)))
            collectgarbage('collect')
            assert(type(load(data))=='userdata')
        )lua");
    }
    return koredata::Run(argc,argv);
}
