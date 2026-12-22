#include "bvser.h"
#include "script_state.h"
#include "prim_batch.h"
#include "../selectionpaint_fixture.h"

namespace paint {
using bvser32::Word;
using floats::Bits;
static U missing,cleanup;
static int __cdecl Catch(U callback) { cleanup=callback;return 0; }
static U __cdecl Texture(U out,const char* path,U border) {
    Word(out)=Load(path,border,missing) ? P(path):0;
    Word(out+4)=0;
    return out;
}
static void __stdcall Select(U,const char* name) { Technique(name); }
static void __stdcall SetTexture(U ref) { Bind(Word(ref)!=0); }
static void __stdcall Flush(prim32::Geometry* batch) {
    if (!batch->vertices.size()) return;
    Print(batch->view);
    Print(batch->projection);
    Result(batch->topology,batch->vertices.start,batch->vertices.size(),batch->indices.start,
           batch->indices.size(),0);
    batch->Clear();
}

struct Host {
    script32::State vm;
    prim32::Geometry batch;
    U view[0x600/4]{},camera[0x564/4]{};
    static constexpr U additional=0x18ed4a0,marker=0x18ed4ac;
    Host() {
        Word(0x18ca654)=P(vm.wrapper);
        Word(0x18ca63c)=P(view);
        view[0x4c0/4]=~0u;
        Word(0x152a4a0)=Word(0x152a4a4)=0x152a4a0;
        *reinterpret_cast<bool*>(0x1526871)=true;
        Call(0x10671e0);
        Call(0x10647a0);
        Call(0x1089d50);
        HookJump(0xefdfec,reinterpret_cast<void*>(Catch));
        Call(0x1089fc0);
        Require(cleanup==0x10bbcf0);
        HookJump(0x44e090,reinterpret_cast<void*>(Texture));
        HookJump(0x43a590,reinterpret_cast<void*>(Select));
        HookJump(0x43a9d0,reinterpret_cast<void*>(SetTexture));
        HookJump(0x43c680,reinterpret_cast<void*>(Flush));
        batch.Reserve();
    }
    ~Host() {
        batch.Cleanup();
        Call(0x10bbad0);
        Word(0x18ca654)=Word(0x18ca63c)=0;
    }
    void Paint(const Sample& t,U i,const std::string& script) {
        Require(!vm.Run(script.c_str(),"@paint"));
        alignas(16) U raw[0x700/4]{},bp[0x444/4]{},render[0xb0/4]{},
                      mesh[0x40/4]{},lod[0x30/4]{},scm[0x54/4]{};
        U e=P(raw),first=P(lod);
        Word(e)=t.unit ? 0x13a094c:0x139f18c;
        Word(e+0x1c0)=0x13a09e4;
        Word(e+0x1ac)=P(bp);
        Word(e+0x2c)=P(render);
        Word(P(render)+0x20)=P(mesh);
        Word(P(mesh)+0x30)=P(&first);
        Word(P(mesh)+0x34)=P(&first)+4;
        Word(P(lod)+0x24)=P(scm);
        std::memcpy(scm+0x34/4,&t.mesh,24);
        std::memcpy(render+0x38/4,&t.scale,12);
        std::memcpy(bp+0x10c/4,&t.dimensions,12);
        std::memcpy(bp+0x118/4,&t.offset,12);
        bp[0x144/4]=Bits(t.thickness);
        std::memcpy(raw+0x70/4,&t.current,28);
        std::memcpy(raw+0x8c/4,&t.previous,28);
        Word(e+0xa8)=Bits(t.rate);
        Word(e+0x1a0)=Bits(-1.f);
        std::memcpy(camera+0x544/4,&t.pixel,16);
        camera[0x1c/4]=Bits(t.scale.x);
        camera[0x5c/4]=Bits(t.scale.z);
        Print(CallSSE(0xa09ad0,{P(camera),e+0x80}));
        Word(0x18c98b0)=Bits(t.fraction);
        missing=i%4;
        U sets[]{P(view)+0x4cc,additional,P(view)+0x4e4};
        for (U set:sets) Call(0x9c5d40,{0,0,0,0,set});
        for (int round=0;round<2;++round) {
            U selected[3]{},highlight[3]{};
            if (round || i%3) Call(0x9c5d70,{0,0,0,0,P(selected)},{sets[i%2],e});
            Call(0x9c5d70,{0,0,0,0,P(highlight)},{sets[2],e});
            Call(0xa07f90,{},{P(view),P(camera),P(&batch)});
            Print(U(Call(0xa097b0)!=0));
        }
        Require(!vm.Run("assert(calls==1)","@paint") && !vm.Top());
        for (U set:sets) Call(0x9c2560,{set});
        Require(!Word(e+8));
        if (i%3==0) {
            Call(0x10bbcf0);
            Word(marker)=0;
        } else if (i%3==1) {
            U old=0;
            Call(0xa099b0,{P(&old)});
            Require(old && !Word(marker));
            Call(0xa09780,{P(&old)});
        } else Call(0xa09790,{0,0});
        Require(!Word(marker));
    }
};
} // namespace paint

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return paint::Cases<paint::Host>(argc,argv);
}
