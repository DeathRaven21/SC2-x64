#include "scm_resource.h"
#include "vector_unwind.h"
#include <windows.h>
#include "../meshbatch_fixture.h"

namespace meshbatch {
using scm32::Word;
using scm32::Ref;
static U table[17],*device=table,platform[16],methods[4];
static U* __thiscall Context(U** p) {
    Check(p==&device);
    static U context[12]{};
    context[1]=api;
    context[4]=U(supported)<<8;
    context[7]=limit;
    return context;
}
static Ref* __thiscall Format(U**,Ref* out,U) { *out={}; return out; }
struct Buffer {
    U* table=methods;
    Data bytes;
};
static Buffer buffers[4];
static Ref* BufferRef(Ref* out,U size) {
    Check(uploaded<4);
    auto& buffer=buffers[uploaded++];
    buffer.bytes.resize(size);
    *out={&buffer,nullptr};
    return out;
}
static Ref* __thiscall Vertex(U**,Ref* out,U* c) { return BufferRef(out,c[3]*c[4]); }
static Ref* __thiscall Index(U**,Ref* out,U* c) { return BufferRef(out,c[2]*2); }
static void* __thiscall Map(Buffer* b,U offset,U size,U flags) {
    Check(!offset && !size && !flags);
    return b->bytes.data();
}
static void __thiscall Unmap(Buffer*) {}
static U __thiscall Services(void*) { return P(platform); }
static U __cdecl Platform() { static U* services=platform; return P(&services); }
static void __cdecl Log(const char* format,const char* name,int influences) {
    Check(!std::strcmp(format,"SCM resource %s has a max weighted bone count of %d"));
    std::printf(" [SCM resource %s has a max weighted bone count of %d]",name,influences);
}
struct Original {
    scm32::Resource models[3];
    static void Setup() {
        scm32::Prepare();
        table[2]=P(reinterpret_cast<void*>(Context));
        table[14]=P(reinterpret_cast<void*>(Format));
        table[15]=P(reinterpret_cast<void*>(Vertex));
        table[16]=P(reinterpret_cast<void*>(Index));
        methods[2]=P(reinterpret_cast<void*>(Map));
        methods[3]=P(reinterpret_cast<void*>(Unmap));
        platform[14]=P(reinterpret_cast<void*>(Services));
        HookJump(0x4332a0,reinterpret_cast<void*>(Platform));
        Word(0x18f3238)=P(&device);
        Call(0xba90c0);
        Call(0xba92a0);
        Call(0xbb7510);
        HookJump(0xb7d2b0,reinterpret_cast<void*>(Log));
        vector32::Cleanup(0x9e9690,{0x9e96fe});
    }
    static void Finish() {}
    Original() {
        *reinterpret_cast<unsigned char*>(0x151ffa5)=enabled;
        *reinterpret_cast<unsigned char*>(0x18ca564)=(trial&2)!=0;
        for (U i=0;i<2;++i) {
            GenerateModel(i);
            Check(models[i].Load(paths[i]));
        }
    }
    ~Original() {
        for (U i=0;i<2;++i) {
            Check(models[i].handle.control->strong==1);
            models[i].Drop();
        }
    }
    void Create(bool present,U primary,U geometry) {
        auto& a=models[primary];
        auto& b=models[geometry];
        auto* ca=a.handle.control;
        auto* cb=b.handle.control;
        if (ca) ++ca->strong;
        if (cb) ++cb->strong;
        U raw[16]{};
        U batch=Call(0x9ee120,{},{present?P(raw):0,a.mesh,P(ca),b.mesh,P(cb)});
        if (!batch) { std::printf(" -"); return; }
        Check(Word(batch+0x44)==b.mesh && (Word(b.mesh+0x6c)&255)==1);
        Check(!a.mesh || (Word(a.mesh+0x6c)&255)==1);
        U first=Word(batch+0x30),last=Word(batch+0x34);
        Status(reinterpret_cast<U*>(batch),reinterpret_cast<U*>(first),(last-first)/4);
        Call(0x9ecac0,{},{batch});
        Check(!Word(batch+0x1c) && !Word(batch+0x20));
        if (trial&1) Call(0x9ea850,{0,0,0,0,batch});
        else {
            U slot[2]{};
            Call(0x9e6e10,{batch,0,0,0,0,P(slot)});
            Check(slot[0]==batch && slot[1]);
            Check(!Call(0x9ea2c0,{0,slot[1]},{0x153b4b4}));
            Call(0x9e3e20,{P(slot)});
            Check(!slot[0] && !slot[1]);
        }
    }
};
} // namespace meshbatch

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    HMODULE dll=LoadLibraryExW(L"d3dx9_42.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    auto half=GetProcAddress(dll,"D3DXFloat32To16Array");
    if (!half) return 3;
    SetImport(0x10c5a84,reinterpret_cast<void*>(half));
    int result=meshbatch::Run<meshbatch::Original>(argc,argv);
    FreeLibrary(dll);
    return result;
}
