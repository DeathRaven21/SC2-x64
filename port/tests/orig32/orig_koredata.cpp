#include "kore_runtime.h"
namespace koredata {
using namespace bvser32;
static U type;
static void NativeReferences() {
    U raw[8]{},ref[2]{1,1};
    auto* f=std::fopen("koredata32.tmp","w+b");
    if (!f) std::abort();
    {
        Writer a(f);
        if (Call(0x4e3930,{},{P(ref),0})!=P(ref) || ref[0] || ref[1]) std::abort();
        Call(0x4e2aa0,{0,P(&a)},{0});
        if (Call(0x4e3930,{},{P(ref),P(raw)})!=P(ref) || ref[0]!=P(raw) || ref[1]) std::abort();
        Call(0xb67050,{P(ref),0,0,0,0,P(&a)});
        Call(0x4e2aa0,{P(raw),P(&a)},{0});
    }
    std::rewind(f);
    for (int c;(c=std::fgetc(f))!=EOF;) std::printf("%02x",c);
    std::puts("");
    std::fclose(f);
    std::remove("koredata32.tmp");
}

struct VM : korelua::VM {
    U Stream() const {
        U top=Word(L+0x20);
        if (Word(top-8)!=7 || Word(Word(top-4)+8)!=type) std::abort();
        return Word(top-4)+12;
    }
    void Seed(U i,U seed) {
        Call(0xecf870,{},{L,P("stream")});
        Call(0x509240,{0,type},{L});
        auto s=Stream();
        Call(0x411580,{seed,0,s});
        for (U j=0;j<(i*41)%625;++j) Call(0x4114a0,{0,0,s});
        *reinterpret_cast<float*>(s+0x9c4)=float(i%23)*0.25f;
        *reinterpret_cast<bool*>(s+0x9c8)=i%2;
        Call(0x4709a0,{},{L,U(-10002)});
    }
    void Metatable(const char* name) {
        U obj[5]{},meta[5]{};
        Call(0x46f8c0,{},{L,P("stream")});
        Call(0x46f450,{0,P(obj)},{P(state.wrapper),U(-1)});
        Call(0x46f8c0,{},{L,P(name)});
        Call(0x46f450,{0,P(meta)},{P(state.wrapper),U(-1)});
        Call(0xecc510,{0,P(obj)},{P(meta)});
        Call(0x41f710,{0,P(meta)});
        Call(0x41f710,{0,P(obj)});
        Call(0x426690,{},{L,2});
    }
    void Verify() {
        Call(0x46f8c0,{},{L,P("restored")});
        auto s=Stream();
        for (U j=0;j<9;++j) std::printf("%08x ",Call(0x4114a0,{0,0,s}));
        std::printf("%08x %d\n",Word(s+0x9c4),int(*reinterpret_cast<bool*>(s+0x9c8)));
        Call(0x426690,{},{L,1});
        if (state.Top()) std::abort();
    }
};
} // namespace koredata
#include "../koredata_script.inc"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    RegisterArchive();
    for (uint32_t fn:{0x411680,0x411a70,0x4117f0,0x411bf0,0x1065d30,0x1065d50,0x1065d80,
                      0x1065dc0,0xb661b0}) Call(fn);
    Call(0x411d80);
    koredata::type=Call(0x411da0);
    koredata::NativeReferences();
    return koredata::Run(argc,argv);
}
