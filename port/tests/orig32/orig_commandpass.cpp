#include "world_view.h"
#include "unit_command.h"
#include "spatialtree.h"
#include "prim_batch.h"
#include "../commandpass_fixture.h"

namespace worldselect {
namespace {
U services[16]{},resources[11]{},*resource=resources,font[0x58/4]{};
U __thiscall Resources(U) { return P(&resource); }
U* __thiscall Line(U,U* out,const char* name,U watcher,U flag) {
    if (std::strcmp(name,"line") || watcher || !(flag&255)) std::abort();
    out[0]=1;out[1]=0;
    return out;
}
U* __cdecl Icon(U* out,const char* name,U border) {
    if (std::strcmp(name,"node") || border!=1) std::abort();
    out[0]=2;out[1]=0;
    return out;
}
U* __cdecl Font(U* out,const char* name) {
    if (std::strcmp(name,"Andale Mono")) std::abort();
    *out=P(font);
    font[1]=2;
    return out;
}
void __stdcall Select(U,const char* name) { Text(name); }
void __stdcall Sheet(U,U sheet,U control) {
    if (control) std::abort();
    Show(sheet);
}
U* __cdecl Solid(U* out,U color) {
    if (color!=~0u) std::abort();
    out[0]=3;out[1]=0;
    return out;
}
void __stdcall Texture(U* ref) { Show(*ref); }
void __attribute__((regparm(1),stdcall)) Label(const float* point,U face,const char* text,U,U color) {
    if (face!=P(font) || color!=~0u) std::abort();
    Text(text);Show(floats::Bits(point[0]));Show(floats::Bits(point[1]));
}
struct Batch : prim32::Geometry {
    Batch() { Reserve(); }
    ~Batch() { Cleanup(); }
};
void __stdcall Submit(Batch* s) {
    if (!s->vertices.size()) return;
    MatrixBits(s->view);MatrixBits(s->projection);
    DrawResult(s->vertices.size(),s->indices.size(),s->vertices.start,s->indices.start);
    s->Clear();
}
void Install() {
    Word(0x1937314)=1;
    Word(0x18f9760)=P(services);
    services[14]=P(reinterpret_cast<void*>(Resources));
    resources[10]=P(reinterpret_cast<void*>(Line));
    HookJump(0x44e090,reinterpret_cast<void*>(Icon));
    HookJump(0x429430,reinterpret_cast<void*>(Font));
    HookJump(0x43a590,reinterpret_cast<void*>(Select));
    HookJump(0x43ad00,reinterpret_cast<void*>(Sheet));
    HookJump(0x43a9d0,reinterpret_cast<void*>(Texture));
    HookJump(0x44d3d0,reinterpret_cast<void*>(Solid));
    HookJump(0x42a5c0,reinterpret_cast<void*>(Label));
    HookJump(0x43c680,reinterpret_cast<void*>(Submit));
}
} // namespace

struct PassDriver : Original {
    using Original::Original;
    void Draw(const PassPlan& p) {
        auto& a=p.label;
        script32::State ui;
        U owner[16]{};
        owner[12]=view.data[0x28/4]=Word(0x18ca654)=P(ui.wrapper);
        Word(0x18ca5d0)=P(owner);
        if (ui.Run(passScript) || ui.Run(p.Options())) std::abort();
        U tree=view.Address()+0x68;
        Call(0x532a30,{},{tree});
        Call(0x532bf0,{0,256,0,0,tree},{256});
        for (U i=Word(tree+4);i!=Word(tree+8);i+=4)
            if (Word(i)) tree::Original::InitMasks(tree::Ptr(Word(i)));
        U entries[3][2]{};
        for (U i=0;i<3;++i) {
            auto* point=p.plan.units[i].position;
            tree::Box bounds{{point[0],0,point[2]},{point[0]+1,3,point[2]+1}};
            Call(0x532830,{0x100,units[i].Address(),0,0,P(entries[i])},{tree,P(&bounds)});
        }
        Call(0xaa7030,{0,0,0,0,0,commands[0]},{3,units[a.member].Address()});
        U data[0xfe4/4]{},graph=P(data);
        view.data[0x474/4]=a.now;
        view.data[0x524/4]=a.hover;
        view.data[0x51c/4]=a.cursor<3?units[a.cursor].Address()+8:0;
        Word(0x1526804)=floats::Bits(80.f);
        font[0x1c/4]=floats::Bits(a.descent);
        if (Call(0xa23db0,{0,view.Address()},{graph})!=graph) std::abort();
        U head=data[0xf30/4];
        for (U it=Word(head);it!=head;it=Word(it)) Word(it+16+0x44)=a.when;
        U camera[0x580/4]{};
        std::memcpy(camera+0x1c/4,p.projection,64);
        std::memcpy(camera+0x5c/4,p.view,64);
        std::memcpy(camera+0x9c/4,p.matrix,64);
        std::memcpy(camera+0x534/4,p.pixel,16);
        std::memcpy(camera+0x544/4,p.pixel,16);
        std::memcpy(camera+0x554/4,p.viewport,16);
        Batch batch;
        Call(0xa28ea0,{},{graph,P(camera),P(&batch),U(a.tick),floats::Bits(a.fraction)});
        MatrixBits(batch.view);MatrixBits(batch.projection);
        if (batch.vertices.size()) std::abort();
        view.data[0x51c/4]=Word(0x18ca654)=0;
        Call(0xa24120,{},{graph});
        if (ui.Top()) std::abort();
        Text(blueprint32::Result(ui).c_str());
        for (auto& entry:entries) Call(0x5328a0,{P(entry)});
        Call(0x532ae0,{},{tree});
        Word(0x18ca5d0)=0;
    }
};
} // namespace worldselect
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    std::uint32_t originalName[2]{};
    std::memcpy(originalName,reinterpret_cast<void*>(0xefdd2e),sizeof originalName);
    taskcounts32::Prepare();
    bind32::Entities();
    bind32::Install({});
    Call(0x106a160);
    bind32::CategoryBindings();
    for (std::uint32_t start:{0x10863d0,0x10863f0,0x1086410}) Call(start);
    cmd32::RegisterCommand();
    Call(0xb661b0);
    clients::Init();
    Call(0x10671e0);
    Call(0x1065f10);
    worldselect::Install();
    {
        bind32::EntitiesSession catalog(worldselect::queueRecords);
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        Call(0x108a3b0);
        worldselect::PassCases<worldselect::PassDriver>(catalog.rules,argc>1?std::atoi(argv[1]):512);
    }
    cmd32::ReleaseCommand();
    entitytest::Shutdown();
}
