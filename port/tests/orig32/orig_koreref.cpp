#include "script_state.h"
#include "bvser.h"
#include <string>
namespace koreref {
using namespace bvser32;
static U objectType;
struct VM {
    script32::State state;
    U L=state.Get();
    U root[2]{P(state.wrapper),Lookup(0x1530854)};
    void Run(const std::string& code) {
        if (!state.Run(code.c_str()) && !state.Top()) return;
        auto* message=reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)}));
        std::fprintf(stderr,"LuaPlus object: %s\n",message?message:"top");
        std::abort();
    }
    void Save(FILE* f) {
        Writer a(f);
        Call(0xb67050,{P(root),0,0,0,0,P(&a)});
        U object[5]{};
        a.Write(objectType,object);
        for (auto* name:{"a","b","c","d","e","f"}) {
            Call(0x46f8c0,{},{L,P(name)});
            Call(0x46f450,{0,P(object)},{P(state.wrapper),U(-1)});
            Call(0x426690,{},{L,1});
            a.Write(objectType,object);
            Call(0x422870,{0,P(object)});
        }
        if (state.Top()) std::abort();
    }
    void Load(FILE* f) {
        Reader a(f);
        Call(0xb668c0,{0,0,0,0,0,P(&a)},{P(root)});
        U object[5]{};
        a.Read(objectType,object);
        if (object[0]) std::abort();
        for (auto* name:{"a","b","c","d","e","f"}) {
            a.Read(objectType,object);
            if (object[0]!=root[0]) std::abort();
            Call(0x46f8c0,{},{L,P("setloaded")});
            Call(0xecf870,{},{L,P(name)});
            Call(0x4267e0,{0,P(object)});
            if (Call(0xececf0,{},{L,2,0,0})) std::abort();
            Call(0x422870,{0,P(object)});
        }
        if (state.Top()) std::abort();
    }
};
} // namespace koreref
#include "../koreref_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    for (uint32_t fn:{0x10985e0,0x10657f0,0x1065810,0x1065850,0x1065870,0x10658a0,0x10658e0,
                      0x1065920,0x1065940,0x1065970,0x10659b0,0x1065c60,0x1065e00,0x1065e20,
                      0x1065e60,0x1065e90,0x1065ed0}) Call(fn);
    Call(0xb661b0);
    koreref::objectType=bvser32::Lookup(0x1530834);
    return koreref::Run(argc,argv,"koreref32.tmp");
}
