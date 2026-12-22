#include "blueprint.h"
#include "statvalues.h"
#include "../gsmoptions_fixture.h"

namespace gsmoptions {
static int __cdecl Format(char* dest,size_t n,const char* format,va_list args) {
    return _vsnprintf(dest,n,format,args);
}
struct Original {
    script32::State vm;
    Original() { *reinterpret_cast<U*>(0x18ca654)=P(vm.wrapper); }
    ~Original() { *reinterpret_cast<U*>(0x18ca654)=0; }
    std::string Path(const std::string& id) {
        stats32::Text input{};
        stats32::Init(input,id.c_str());
        U v[7]{},out=0;
        static_assert(sizeof(input)==sizeof(v));
        std::memcpy(v,&input,sizeof(v));
        // The by-value string is consumed by the callee.
        Check(Call(0xad69e0,{0,0,0,0,P(&out)},{v[0],v[1],v[2],v[3],v[4],v[5],v[6]})==P(&out));
        Check(out);
        std::string result(reinterpret_cast<const char*>(out));
        std::free(reinterpret_cast<void*>(out));
        return result;
    }
    std::string Options(bool empty) {
        U out[5]{};
        Check(Call(empty?0xad6b70:0xad6a50,{},{P(out)})==P(out));
        Check(!vm.Top());
        blueprint32::Set(vm.Get(),out,"probe");
        blueprint32::Release(out);
        blueprint32::Run(vm,inspect);
        return blueprint32::Result(vm);
    }
};
} // namespace gsmoptions
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    HookJump(0xf21edc,reinterpret_cast<void*>(gsmoptions::Format));
    return gsmoptions::Run<gsmoptions::Original>(argc,argv);
}
