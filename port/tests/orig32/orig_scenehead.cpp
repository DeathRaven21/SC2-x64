#include "orig32.h"
#include "../scenehead_fixture.h"

namespace scenehead {
static U& Word(U a) { return *reinterpret_cast<U*>(a); }
static unsigned char& Byte(U a) { return *reinterpret_cast<unsigned char*>(a); }
template<class T> static U Address(T fn) { return P(reinterpret_cast<void*>(fn)); }
#define SCENE_HOOK(a,fn) HookJump(a,reinterpret_cast<void*>(fn))

struct Original {
    static inline U viewport[0xcf0/4],atlas[16],device[44],rendererTable[56],renderer;
    static inline U ui[21],manager,world[0x120/4],mapTable[58],map[2],session[0x540/4];
    static inline U views[4],methods[12],snapshot[0x568/4];
    static U __thiscall Renderer(U) { return sample->Device()?P(&renderer):0; }
    static void __thiscall Quality(U self) {
        Check(self==P(viewport) && Byte(P(atlas)+0x39));
        viewport[0x19c/4]=Word(0x1527808);
        Levels(Word(0x15277f8),Word(0x1527800),Word(0x1527808));
    }
    static void __thiscall StartUI(U,U h) { Step('u',h); }
    static void __thiscall FinishUI(U,U h,U batch) { Check(batch==42);Step('f',h); }
    static void __thiscall Wireframe(U,U on) { Step('w',on); }
    static void __thiscall Begin(U) { Step('b'); }
    static void __thiscall Clear(U,U head,U clear,U color,float z,U mask) {
        Check(clear==1 && color==0 && z==1 && mask==0);Step('c',head);
    }
    static void __stdcall Ranges(U self,U list) {
        Check(self==P(viewport)+0x1a0 && list==P(session)+0x534);Step('r');
    }
    template<U I> static U __thiscall Field(U self,U to) {
        Check(self==P(&map));
        Step('m',I);
        std::memcpy(reinterpret_cast<void*>(to),sample->environment[I],
                    I==6?24u:((I==1 || I==2 || (I>=16 && I!=20))?16u:12u));
        return to;
    }
    static float __thiscall Light(U) { Step('m',5);return sample->environment[5][0]; }
    static U __thiscall Width(U,U h) { Step('d',h);return sample->width; }
    static U __thiscall Height(U,U h) { Check(h==sample->head);return sample->height; }
    static U __thiscall Projection(U self) {
        Step('p',(self-P(views))/4);
        return P(snapshot);
    }
    static U __stdcall Copy(U out,U from) { Check(from==P(snapshot));
        std::memcpy(reinterpret_cast<void*>(out),snapshot,sizeof snapshot);
        return out; }
    static void __cdecl Tile(int row,int col) {
        Check(row==sample->Row() && col==sample->Col());
        Step('t');
    }
    static void __stdcall Update(U,U,U) { Step('a'); }
    static bool __thiscall Suppress(U self) { U i=(self-P(views))/4;Step('q',i);return sample->Suppress(i); }
    static void __cdecl Release() {}
    static void __cdecl Hud() { Step('h',viewport[0x190/4]); }
    static void __thiscall End(U) { Step('e'); }
    static void __thiscall Reset(U,U a,U b) {
        if (!a && !b) Step('z'); else Step('m',a+b*256);
    }
    static void __cdecl Dump(U target) { Check(target==P(refraction));Step('g'); }
    #include "scene_world.inc"
    Original();
    void Apply(const Sample& t) {
        for (U i=0;i<6;++i) Word(0x15277f8+4*i)=t.levels[i];
        Byte(0x18ca566)=t.Nothing();
        Byte(0x18ca567)=t.Oblivion();
        Byte(0x1526872)=t.UI();
        Byte(0x18ca56c)=t.Flag(5);
        Byte(0x15268b1)=t.Range();
        Byte(0x18ca57c)=t.Flag(6);
        Byte(0x18ca573)=t.Flag(7);
        Byte(0x18ca583)=t.Snap();
        Word(0x18ca574)=t.color;
        Word(0x18ca5d0)=t.Flag(8)?P(&manager):0;
        Word(0x18ca63c)=t.Session()?P(session):0;
        Word(0x18ca5c0)=t.World()?P(world):0;
        std::memcpy(world+0xe8/4,t.environment[8],12);
        std::memcpy(world+0xf4/4,t.environment[9],12);
        U entries[12]{};
        for (U i=0;i<t.count;++i) {
            entries[i*3]=P(views+i);
            entries[i*3+1]=t.Target(i);
        }
        U list[]{0,P(entries),P(entries+t.count*3),P(entries+12)};
        Byte(P(atlas)+0x39)=0;
        WorldCase(t);
        // The original calls the final renderer slot unconditionally.
        // Only the render-nothing path may have no active renderer.
        Call(0xa01d30,{},{P(viewport),t.head,P(list),U(t.Row()),U(t.Col())});
        Check(Byte(P(atlas)+0x39)==1);
        State(viewport[0x190/4],viewport[0x188/4],viewport[0x18c/4]);
    }
};
extern "C" void __fastcall V2(const float* v,U,U key) asm("_SceneHeadV2");
extern "C" void __fastcall V3(const float* v,U,U key) asm("_SceneHeadV3");
extern "C" void __fastcall V4(U key,U,const float* v) asm("_SceneHeadV4");
extern "C" void __fastcall V2(const float* v,U,U key) { Set((key-0x1527b28)/8,v,2); }
extern "C" void __fastcall V3(const float* v,U,U key) { Set((key-0x1527b28)/8,v,3); }
extern "C" void __fastcall V4(U key,U,const float* v) { Set((key-0x1527b28)/8,v,4); }
__attribute__((naked)) void Two() { asm volatile("mov %eax,%ecx; jmp _SceneHeadV2"); }
__attribute__((naked)) void Three() { asm volatile("mov %eax,%ecx; jmp _SceneHeadV3"); }
__attribute__((naked)) void Four() { asm volatile("mov %eax,%ecx; jmp _SceneHeadV4"); }
Original::Original() {
    Byte(0x1937314)=1;
    Word(0x18f9760)=P(device);
    device[1]=Address(Renderer);
    device[6]=Address(Width);
    device[7]=Address(Height);
    device[36]=Address(Begin);
    device[38]=Address(Clear);
    device[39]=Address(End);
    renderer=P(rendererTable);
    rendererTable[52]=Address(Wireframe);
    rendererTable[55]=Address(Reset);
    viewport[0xc80/4]=P(atlas);
    viewport[0xc88/4]=42;
    manager=P(ui);
    ui[17]=Address(StartUI);
    ui[18]=Address(FinishUI);
    world[13]=P(&map);
    map[0]=P(mapTable);
    mapTable[0x30/4]=Address(Field<0>);
    mapTable[0x40/4]=Address(Field<1>);
    mapTable[0x38/4]=Address(Field<2>);
    mapTable[0xb8/4]=Address(Field<3>);
    mapTable[0xbc/4]=Address(Field<4>);
    mapTable[0xc0/4]=Address(Light);
    mapTable[0x24/4]=Address(Field<6>);
    mapTable[0xc4/4]=Address(Field<7>);
    for (auto& v:views) v=P(methods);
    methods[5]=Address(Projection);
    methods[10]=0xc1d040;
    methods[11]=Address(Suppress);
    SetupScene();
    SCENE_HOOK(0xa01b80,Quality);
    SCENE_HOOK(0x9f17e0,Ranges);
    SCENE_HOOK(0x45f570,Two);
    SCENE_HOOK(0x45f660,Three);
    SCENE_HOOK(0x45f760,Four);
    SCENE_HOOK(0x870b20,Copy);
    SCENE_HOOK(0x9fec90,Tile);
    SCENE_HOOK(0x48da50,Update);
    SCENE_HOOK(0x48fe80,Release);
    SCENE_HOOK(0xa019a0,Hud);
    SCENE_HOOK(0x9fd750,Dump);
}
#undef SCENE_HOOK
} // namespace scenehead
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return scenehead::Run<scenehead::Original>(argc,argv);
}
