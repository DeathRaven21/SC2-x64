#include "blueprint.h"
#include "../rulescript_fixture.h"

namespace rulescript {
using namespace blueprint32;
static void __stdcall Log(void*,int kind,const char* text) { std::printf("%d %s\n",kind,text); }
static void __cdecl Line(const char* text,...) { Log(nullptr,1,text); }
struct Driver {
    U raw[0x1f8/4]{0x135e86c},p=P(raw),state[32]{},control=P(state);
    U& Wrapper() { return Word(p+0x3c); }
    U L() { return Word(Wrapper()+0x1c); }
    Driver() {
        HookJump(0xb7cc40,reinterpret_cast<void*>(Log));
        HookJump(0xb7d2b0,reinterpret_cast<void*>(Line));
        Word(0x18ca788)=1;
        Call(0x1066540);
        for (U init:{0x5b2f50,0x5b2fe0}) {
            auto* binder=reinterpret_cast<const char* const*>(Call(init));
            std::printf("%s:%s\n",binder[1],binder[3]);
        }
        Wrapper()=Call(0x5d6130,{},{P(std::calloc(1,32))});
        Run("dofile=nil loadfile=nil");
    }
    ~Driver() {
        Call(0x46f760,{},{Wrapper()});
        std::free(reinterpret_cast<void*>(Wrapper()));
        Word(0x18ca788)=0;
    }
    void Run(const std::string& code) {
        if (!script32::Run(L(),code.c_str(),"@fixture") && !Call(0x41f670,{},{L()})) return;
        std::fprintf(stderr,"rules: %s\n",reinterpret_cast<char*>(Call(0x41b060,{},{L(),U(-1)})));
        std::abort();
    }
    void Begin(bool use) {
        state[0x48/4]=2;
        state[0x4c/4]=0x3f800000;
        U guard=0;
        Require(Call(0x5b3100,{0,p,use ? P(&control) : 0},{P(&guard)})==P(&guard));
        Require(Word(P(OrigTlsBlock())+4)==p);
        Call(0x500e80,{0x1528284,0,0,0,0,Wrapper()});
    }
    void End() {
        std::printf("progress %d\n",int(state[0x4c/4]==0x3f800000));
        Call(0x5b3120);
        Require(!Word(P(OrigTlsBlock())+4) && !Word(P(OrigTlsBlock())+0x14));
    }
    void Defaults() {
        U obj[5]{};
        Call(0xecf870,{},{L(),P("marker")});
        Require(Call(0x5b7a50,{},{P(obj),Wrapper()})==P(obj));
        Require(Call(0x41f670,{},{L()})==1);
        Set(L(),obj,"opts");
        Release(obj);
        Call(0x426690,{},{L(),1});
    }
    void Collect() { Call(0x5b4600,{0,p}); Require(!Word(p+0x34)); }
    void Reset() {
        Call(0x5b4570,{0,p});
        Run("dofile=nil loadfile=nil");
    }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv)) || !OrigTlsBlock()) return 2;
    script32::Runtime runtime;
    blueprint32::Register();
    return rulescript::Run<rulescript::Driver>(argc>1 ? std::atoi(argv[1]) : 128);
}
