#include "renviewport.h"
#include "../viewportdevice_fixture.h"

namespace renview {
static U view[0xce8/4],context[0x34/4],heads[2][0x98/4],outputs[2][0x30/4];
static U deviceMethods[15],rendererMethods[14],poolMethods[3],uiMethods[10],worldMethods[58];
static U renderer=P(rendererMethods),pool=P(poolMethods),ui=P(uiMethods);
static U session[0x38/4],world[2],map[1],height[3],sky[0x8c/4];
static Owner owners[32];
static U __thiscall Render(U) { return P(&renderer); }
static U __thiscall Resources(U) { return P(&pool); }
static U __thiscall Width(U,U head) { return SizeOf(head).width; }
static U __thiscall Height(U,U head) { return SizeOf(head).height; }
static U __thiscall Context(U) { return P(context); }
static U __thiscall Output(U,U head) { Check(head<2);return P(outputs[head]); }
static U __thiscall Sky(U) { return P(sky); }
static U __thiscall Decals(U) { return DecalsEnabled()?P(world):0; }
static void __thiscall Frame(U,U head,U w,U h) { FrameSize(head,w,h); }
static void __stdcall Display(U w,U h) { DisplaySize(w,h); }
static U Target(U out,U tag) {
    Word(out)=tag;
    if (tag) {
        Check(tag<32 && !owners[tag].table);
        owners[tag]={P(control),1,1,tag};
    }
    Word(out+4)=tag?P(owners+tag):0;
    return out;
}
static U __thiscall Refraction(U,U out,U w,U h,U format) {
    return Target(out,AllocateTarget('R',w,h,format));
}
static U __thiscall Color(U,U out,U* spec) {
    Check(spec[0]==0x1340200 && (spec[4]&255)==1 && !spec[5] && !spec[6] && !spec[7]);
    return Target(out,AllocateTarget('C',spec[1],spec[2],spec[3]));
}
static U __thiscall Depth(U,U out,U* spec) {
    Check(spec[0]==0x13a6cb4 && !(spec[4]&255) && !spec[5] && !spec[6] && spec[7]==1 && !spec[8]);
    return Target(out,AllocateTarget('Z',spec[1],spec[2],spec[3]));
}
static U __stdcall MakeAtlas(U p) { Word(p)=1;return p; }
static U __stdcall MakeBatch(U p,U atlas) { Check(Word(atlas)==1);Word(p)=2;return p; }
static void __stdcall DropAtlas(U p) { Check(Word(p)==1); }
static void __stdcall DropBatch(U p) { Check(Word(p)==2); }
static U __cdecl Font(U out,const char* face) {
    Check(!std::strcmp(face,"Courier New"));
    Word(out)=0;
    std::printf(" font");
    return out;
}
static void __stdcall Ranges(U p) { Check(p==P(view)+0x1a0);std::printf(" ranges"); }
static void __thiscall Vision(U p) { Check(p==P(view)+0x314);std::printf(" vision"); }
static void __thiscall Post(U head,U p) { Check(p==P(view)+0x3c0+head*0x398);Bloom(head); }
static void __stdcall MakeDecals(U p) { Check(p==P(world));std::printf(" decals"); }
static void __cdecl FreeDecals() { std::printf(" drop"); }
static U __cdecl Mesh() { return 123; }
static void __stdcall Full(U p) { Check(p==123);MeshReset(true); }
static void __stdcall Partial(U p) { Check(p==123);MeshReset(false); }
static void __stdcall LoseBatch(U p) { Check(p==view[0xc88/4]); }
static void Setup() {
    Prepare();
    deviceMethods[1]=Address(Render);
    deviceMethods[6]=Address(Width);
    deviceMethods[7]=Address(Height);
    deviceMethods[14]=Address(Resources);
    rendererMethods[2]=Address(Context);
    rendererMethods[7]=Address(Output);
    rendererMethods[11]=Address(Color);
    rendererMethods[13]=Address(Depth);
    poolMethods[2]=Address(Refraction);
    uiMethods[9]=Address(Frame);
    worldMethods[2]=Address(Sky);
    worldMethods[57]=Address(Decals);
    Flag(0x1937314,0)=1;
    Word(0x18f9760)=P(deviceMethods);
    Hook(0x44e410,MakeAtlas);
    Hook(0x438b50,MakeBatch);
    Hook(0x44e620,DropAtlas);
    Hook(0x43a3d0,DropBatch);
    Hook(0x429430,Font);
    Hook(0x9f0690,Ranges);
    Hook(0xa1cd10,Vision);
    Hook(0x9f7b70,Post);
    Hook(0xb26f50,Display);
    Hook(0xa191c0,MakeDecals);
    Hook(0xa1a580,FreeDecals);
    Hook(0x9e2b20,Mesh);
    Hook(0x9e2a60,Full);
    Hook(0x9e2980,Partial);
    Hook(0x43ae80,LoseBatch);
}
struct Original {
    Original() {
        Size size=SizeOf(0);
        Check(Call(0x9ff320,{},{P(view),P("world"),P(&size),trial&1})==P(view));
        Word(0x18ca588)=P(view);
        Word(0x18ca5c0)=Attached()?P(session):0;
        Word(0x18ca5d0)=UI()?P(&ui):0;
        session[0x34/4]=P(world);
        world[0]=P(worldMethods);
        world[1]=P(map);
        map[0]=P(height);
        height[1]=MapSize().width+1;height[2]=MapSize().height+1;
        context[10]=P(heads);
        context[11]=context[12]=P(heads+2);
        for (U i=0;i<2;++i) {
            heads[i][0x24/4]=Samples(i);
            heads[i][0x28/4]=1;
            heads[i][0x2c/4+6]=15;
            outputs[i][0x20/4]=100+i;
        }
    }
    void State() {
        Check(!Word(0x18ca584) && view[0xaf4/4]==~0u);
        std::printf(" A%d,%d",bool(view[0xc80/4]),bool(view[0xc88/4]));
        for (U i=0;i<2;++i) {
            U p=P(view)+0xc90+8*i;
            Targets(i,Word(p),Word(p+16),Word(p+32),Word(p+48),Word(p+64));
        }
    }
    void CreateDevice(bool initial) {
        Word(0x18ca584)=123;
        view[0xaf4/4]=42;
        Call(0x9ff7c0,{0,P(view)},{U(initial)});
        State();
    }
    void Lose(bool final) {
        sky[0x6c/4]=sky[0x70/4]=123;
        Call(0x9ffef0,{0,P(view)},{U(final)});
        Check(bool(sky[0x6c/4])!=Attached() && bool(sky[0x70/4])!=Attached());
        for (auto& o:owners) Check(!o.table);
        State();
    }
    ~Original() {
        Word(0x18ca588)=Word(0x18ca5c0)=Word(0x18ca5d0)=0;
        Call(0x9ff5e0,{},{P(view)});
    }
};
} // namespace renview
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    renview::Setup();
    return renview::DeviceCases<renview::Original>(argc,argv);
}
