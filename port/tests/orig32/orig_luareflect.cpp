#include "script_state.h"
#include "ref_view.h"
#include "../luareflect_fixture.h"
#include <cstdarg>

namespace luareflect {
struct Array : Type {
    U* index;
    static void* __thiscall Indexed(Array* self) { return &self->index; }
    static Ref* __thiscall Subscript(void*,Ref* out,Ints* p,int i) {
        Check(i>=0 && i<p->count);
        *out={p->data+i,types[2]};
        return out;
    }
    static int __thiscall Count(void*,Ints* p) { return p->count; }
    static void __thiscall Resize(void*,Ints* p,unsigned n) { p->Resize(n); }
    Array() {
        static U vt[]{0,0,0,0,0,0,P(reinterpret_cast<void*>(Indexed)),0,P(reinterpret_cast<void*>(Shape::Enum))};
        static U idx[]{P(reinterpret_cast<void*>(Subscript)),P(reinterpret_cast<void*>(Count)),
                       P(reinterpret_cast<void*>(Resize))};
        slots=vt;
        index=idx;
    }
};
static void __cdecl Once(void*,void*) {}
static int __cdecl Format(char* out,U n,const char* fmt,va_list args) { return _vsnprintf(out,n,fmt,args); }
struct Original {
    script32::State vm;
    U L=vm.Get();
    void Run(const std::string& source) {
        if (!vm.Run(source.c_str()) && !vm.Top()) return;
        std::fprintf(stderr,"Lua error %s\n",reinterpret_cast<char*>(Call(0x41b060,{},{L,U(-1)})));
        std::abort();
    }
    void Pop() { Call(0x426690,{},{L,1}); }
    void Get(U* out,const char* key) {
        Call(0x46f8c0,{},{L,P(key)});
        Call(0x46f450,{0,P(out)},{P(vm.wrapper),U(-1)});
        Pop();
    }
    std::string Result() {
        Call(0x46f8c0,{},{L,P("result")});
        std::string text=reinterpret_cast<char*>(Call(0x41b060,{},{L,U(-1)}));
        Pop();
        return text;
    }
    void Write(const Ref& ref,bool reuse) {
        float sample=-1.25f;
        Ref scalar{&sample,types[10]};
        Check(!Call(0x50b950,{},{P(&ref)}) && Call(0x50b950,{},{P(&scalar)})==P(&sample));
        U obj[5]{};
        if (reuse) {
            Get(obj,"output");
            Call(0x503e00,{},{P(&ref),P(obj)});
        } else Check(Call(0x5041b0,{},{P(obj),P(&ref),P(vm.wrapper)})==P(obj));
        Call(0xecf870,{},{L,P("output")});
        Call(0x4267e0,{0,P(obj)});
        Call(0x4709a0,{},{L,U(-10002)});
        Call(0x41f710,{0,P(obj)});
        Check(!vm.Top());
    }
    bool Read(const Ref& ref,bool ignore) {
        U obj[5]{};
        Get(obj,"input");
        // The original routine destroys its by-value LuaObject on return.
        auto ok=Call(0x504220,{},{obj[0],obj[1],obj[2],obj[3],obj[4],P(&ref),U(ignore)});
        Check(!vm.Top());
        return (ok&255)!=0;
    }
};
} // namespace luareflect

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    HookJump(0x47b920,reinterpret_cast<void*>(luareflect::Once));
    HookJump(0xf21edc,reinterpret_cast<void*>(luareflect::Format));
    return luareflect::Run<luareflect::Original,luareflect::Array>(argc>1 ? std::atoi(argv[1]) : 128);
}
