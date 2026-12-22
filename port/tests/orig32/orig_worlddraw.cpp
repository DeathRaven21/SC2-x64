#include "batchtex.h"
#include "bvser.h"
#include "console.h"
#include "prim_batch.h"
#include "../worlddraw_fixture.h"

namespace dragdraw {
using U=std::uint32_t;
using bvser32::Word;
struct Solid {
    U vt;
    batch32::Node links;
    U width,height,border;
    batch32::Shared<void> sheet;
    U color;
};
static prim32::Geometry* batch;
static void __stdcall SetTexture(batch32::Shared<Solid>* texture) {
    std::printf("%08x@%u ",texture->ptr->color,batch->vertices.size());
}
static void Render(const Stroke& s) {
    prim32::Geometry b;
    batch=&b;
    U drag[15]{0x13adffc};
    float dx=s.x0-s.x1,dy=s.y0-s.y1;
    drag[4]=floats::Bits(s.x0);drag[5]=floats::Bits(s.y0);
    drag[9]=dx*dx+dy*dy>16;
    drag[10]=floats::Bits(s.x1);drag[11]=floats::Bits(s.y1);
    U view[0x920/4]{};
    Call(0xc2b170,{P(view)+0x8ac,P(drag)});
    Call(0xc20980,{0,P(view)+0x28},{P(&b),123});
    Call(0xc2b170,{P(view)+0x8ac,0});
    Call(0xc20980,{0,P(view)+0x28},{P(&b),123});
    b.Trace();
    b.Cleanup();
    batch=nullptr;
}
} // namespace dragdraw

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    console32::SetupCommands();
    Call(0x1063ec0);
    Call(0x1063f00);
    Call(0x1091ad0);
    auto* command=console32::FindCommand("ui_DragSelectColor");
    if (!command) return 3;
    std::printf("%s %s %08x\n",command->name,command->help,bvser32::Word(0x151def0));
    HookJump(0x43a9d0,reinterpret_cast<void*>(dragdraw::SetTexture));
    dragdraw::Run(argc>1?std::atoi(argv[1]):1024,console32::ExecuteCommand,dragdraw::Render);
    Call(0x10c0100);
    if (console32::FindCommand("ui_DragSelectColor")) return 4;
    Call(0x1099ce0);
    Call(0x1099ca0);
    Call(0x1099c60);
    console32::FinishCommands();
    return 0;
}
