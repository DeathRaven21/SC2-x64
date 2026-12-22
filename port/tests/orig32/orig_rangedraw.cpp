#include "range_renderer.h"
#include "../rangedraw_fixture.h"

namespace rangedraw {
using range32::Word;
template<class F> U Fn(F f) { return P(reinterpret_cast<void*>(f)); }
struct Ref { U token,control; };
static U services[34],slots[57],*renderer=slots;
static U targets[2][2],targetTable[3],depthTable[3],*head=depthTable,depth;
static U streams[33][2],streamTable[4],layout,indices,quad,library,sampler;
static U __thiscall Library(U) { return P(&library); }
static void __thiscall Textures(U) { Event("textures"); }
static Ref* __thiscall Default(U,Ref* out) { *out={P(&head),0};return out; }
static Ref* __thiscall Depth(U,Ref* out) { Event("depth");*out={P(&depth),0};return out; }
static void __thiscall Output(U,U* t) {
    Check(!t[6] && t[8]==P(&depth) && t[10]==~0u && t[11]==~0u);
    Event("target",Word(t[4]+4));
}
static void __thiscall Clear(U,U color,U z,U stencil,U argb,float d,U mask) {
    Check(color && !z && !stencil && !argb && d==1 && !mask);
    Event("clear");
}
static void __stdcall GlobalColor(const Color* v) { Print(*v); }
static U __thiscall Layout(U,U token,U c) { Check(token==P(&layout) && !c);Event("layout");return 1; }
static void __thiscall Index(U,U token,U c) { Check(token==P(&indices) && !c);Event("indices"); }
static void __stdcall Program(U lib,U id) { Check(lib==P(&library));Event("program",id); }
static void* __thiscall Lock(U* self,U off,U size,U flags) {
    return current->Lock(self[1],off,size,flags);
}
static void __thiscall Unlock(U* self) { current->Unlock(self[1]); }
static void __thiscall Stream(U,U stream,U token,U c,U frequency,U offset) {
    Check(!c);
    Event("stream",stream,Word(token+4),frequency,offset);
}
static void __thiscall Indexed(U,U* args) {
    Check(!args[2] && !args[5] && !args[6]);
    Event("indexed",args[1],args[3],args[4]);
}
static void __thiscall Bind(U* self,U stage) { Event("bind",self[1],stage); }
static void __stdcall Sampler(U stage,U states) { Check(states==P(&sampler));Event("sampler",stage); }
static void __thiscall Submit(U,U* v,U* prim) {
    Check(v[0]==P(&quad));
    Event("quad",v[1],v[2],v[3],*prim);
}

struct Original {
    U storage[0x174/4]{};
    U address=P(storage);
    Original() {
        HookJump(0x45f800,(void*)GlobalColor);
        HookJump(0x4612a0,(void*)Program);
        HookJump(0x4613e0,(void*)Sampler);
        Word(0x1937314)=1;
        Word(0x18f9760)=P(services);
        Word(0x18f3238)=P(&renderer);
        services[15]=Fn(Library);services[20]=Fn(Submit);services[33]=Fn(Default);
        slots[40]=Fn(Output);slots[42]=Fn(Clear);slots[43]=Fn(Textures);
        slots[46]=Fn(Layout);slots[47]=Fn(Stream);slots[48]=Fn(Index);slots[56]=Fn(Indexed);
        targetTable[2]=Fn(Bind);depthTable[2]=Fn(Depth);
        streamTable[2]=Fn(Lock);streamTable[3]=Fn(Unlock);
        for (U i=0;i<2;++i) {
            targets[i][0]=P(targetTable);targets[i][1]=i;
            Word(address+0x148+i*8)=P(targets[i]);
        }
        for (U i=0;i<33;++i) {
            streams[i][0]=P(streamTable);streams[i][1]=i;
            if (i<32) Word(address+0x48+i*8)=P(streams[i]);
        }
        Word(address+0x2c)=P(&layout);
        Word(address+0x34)=P(streams[32]);
        Word(address+0x3c)=P(&indices);
        Word(address+0x158)=P(&quad);
        Word(address+0x170)=P(&sampler);
    }
    void Draw(Trial& t) {
        Word(address+0x20)=t.indices;Word(address+0x24)=t.vertices;
        Word(address+0x28)=t.pass;Word(address+0x44)=t.stream;
        Word(address+0x160)=t.featherOut;Word(address+0x164)=t.featherIn;
        Word(address+0x168)=t.blend;
        U start=P(t.stages.data()),end=start+4*t.stages.size();
        U stages[]{0,start,end,end};
        Word(address+0x16c)=P(stages);
        start=P(t.rings.data());end=start+16*t.rings.size();
        U rings[]{0,start,end,end};
        Call(0x9f25c0,{0,0,0,0,address},{P(&t.color),P(rings),U(t.cutout)});
        t.Finish(Word(address+0x28),Word(address+0x44));
    }
};
} // namespace rangedraw
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return rangedraw::Run<rangedraw::Original>(argc,argv);
}