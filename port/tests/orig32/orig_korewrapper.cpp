#include "kore_runtime.h"

namespace korewrapper {
using namespace bvser32;
static U objectType;
struct VM : korelua::VM {
    U root[2]{P(state.wrapper),Lookup(0x1530854)};
    void Save(FILE* f,bool first) {
        Writer a(f);
        Call(0xb67050,{P(root),0,0,0,0,P(&a)});
        U obj[5]{},wrapper[8]{},handle[]{P(wrapper),root[1]};
        Call(0x46f8c0,{},{L,P("t")});
        wrapper[7]=Call(0x5008a0,{},{L,U(-1)});
        if (!wrapper[7]) std::abort();
        Call(0x46f450,{0,P(obj)},{P(state.wrapper),U(-1)});
        Call(0x426690,{},{L,1});
        if (first) a.Write(objectType,obj);
        Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(handle),2,0});
        if (!first) a.Write(objectType,obj);
        Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(handle),1,0});
        Call(0x422870,{0,P(obj)});
        if (state.Top()) std::abort();
    }
    void Load(FILE* f,bool first,bool owned) {
        Reader a(f);
        Call(0xb668c0,{0,0,0,0,0,P(&a)},{P(root)});
        U obj[5]{};
        if (first) a.Read(objectType,obj);
        U entry=Call(0xb66610,{},{P(&a),0});
        U wrapper=Word(entry);
        if (!wrapper || Word(entry+4)!=root[1] || Word(entry+16)!=1) std::abort();
        if (owned) Word(entry+16)=2;
        if (!first) a.Read(objectType,obj);
        if (Word(Call(0xb66610,{},{P(&a),0}))!=wrapper) std::abort();
        Call(0xecf870,{},{L,P("t")});
        Call(0x4267e0,{0,P(obj)});
        if (Call(0x5008a0,{},{L,U(-1)})!=Word(wrapper+28)) std::abort();
        Call(0x4709a0,{},{L,U(-10002)});
        Call(0x422870,{0,P(obj)});
        if (owned) Call(0x4e4430,{0,0,0,0,wrapper});
        if (state.Top()) std::abort();
    }
};
} // namespace korewrapper
#include "../korewrapper_script.inc"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    RegisterArchive();
    for (uint32_t fn:{0x10985e0,0x1065e00,0x1065e20,0x1065e60,0x1065e90,0x1065ed0,0xb661b0}) Call(fn);
    korewrapper::objectType=bvser32::Lookup(0x1530834);
    return korewrapper::Run(argc,argv,"korewrapper32.tmp");
}
