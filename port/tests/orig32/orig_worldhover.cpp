#include "world_view.h"
#include "camera.h"
#include <windows.h>
#include "../worldhover_fixture.h"

namespace worldselect {
struct HoverDriver : Original {
    using Original::Original;
    static inline U displayV[8]{},display[2]{},cameraV[9]{},camera[2]{};
    static inline U precise,nearby;
    static inline const HoverPlan* sample;
    static void __cdecl Profile() {}
    static void __stdcall ProfileEnd(U) {}
    static U __cdecl Display() { return P(display); }
    static U __thiscall Width(U,U) { return 800; }
    static U __thiscall Height(U,U) { return 600; }
    static U __thiscall GetCamera(U self) { return Word(self+4); }
    static float* __thiscall Terrain(U,float* result,const float*,U flag) {
        if (flag!=1) std::abort();
        std::memcpy(result,sample->point,12);
        return result;
    }
    static float* __thiscall Project(U,float* result,const float* v) {
        result[0]=v[0];result[1]=v[2];return result;
    }
    static U __stdcall Pick(U,const float* point,float radius) {
        Show(floats::Bits(point[0]));Show(floats::Bits(point[1]));Show(floats::Bits(radius));
        return radius==4?precise:nearby;
    }
    static U __stdcall PadTarget(U ptr) {
        Show(ptr?Word(ptr+0x1a8):~0u);
        return sample->accept;
    }
    static void __stdcall UpdateDisplay(U,U hit) { Show(0xfed);Show(Byte(hit)); }
    static void Register() {
        display[0]=P(displayV);camera[0]=P(cameraV);
        displayV[6]=P(reinterpret_cast<void*>(Width));
        displayV[7]=P(reinterpret_cast<void*>(Height));
        cameraV[2]=P(reinterpret_cast<void*>(GetCamera));
        cameraV[7]=P(reinterpret_cast<void*>(Terrain));
        cameraV[8]=P(reinterpret_cast<void*>(Project));
        HookJump(0x4332a0,reinterpret_cast<void*>(Display));
        HookJump(0x5190e0,reinterpret_cast<void*>(Profile));
        HookJump(0x5191a0,reinterpret_cast<void*>(ProfileEnd));
        HookJump(0xc21830,reinterpret_cast<void*>(Pick));
        HookJump(0xc06cb0,reinterpret_cast<void*>(PadTarget));
        HookJump(0xc209c0,reinterpret_cast<void*>(UpdateDisplay));
        Call(0x108a3b0);
    }
    static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
    void Hover(const HoverPlan& p) {
        sample=&p;
        script32::State ui;
        U owner[16]{};
        owner[12]=view.data[0x28/4]=P(ui.wrapper);
        Word(0x18ca5d0)=P(owner);
        if (ui.Run(hoverScript) || ui.Run(p.CommandMode())) std::abort();
        camera32::Camera cam;
        camera[1]=P(&cam);
        cam.SetViewport({0,0},{800,600});
        cam.SetOrthographic(80,60,1,256);
        cam.SetLookAt({13.5f,60,15},{13.5f,0,15},{0,0,-1});
        controller[0x15c/4]=P(camera);
        Byte(P(controller)+0x855)=p.active;
        Byte(P(controller)+0x860)=p.padFocus;
        Byte(P(controller)+0x8b4)=p.targets;
        Byte(P(controller)+0x170)=!p.graph;
        Byte(0x18ca540)=p.pad;
        Byte(0x18f4588)=p.blocked;
        Byte(0x151de0e)=p.padSnap;
        Word(0x151de48)=floats::Bits(p.Range());
        Word(0x151de50)=floats::Bits(p.MobileRange());
        Word(0x151de54)=floats::Bits(p.AirRange());
        Word(0x151de30)=floats::Bits(p.Tolerance());
        Word(0x151de34)=floats::Bits(p.MinPixels());
        Word(0x151de38)=floats::Bits(p.MaxPixels());
        view.data[0x50c/4]=1;
        view.data[0x524/4]=~0u;
        view.data[0x47c/4]=floats::Bits(1.f);
        U graph[0xfe4/4]{},dummy=0;
        graph[0xf1c/4]=view.Address();
        graph[0xf20/4]=view.data[0x414/4];
        U table=P(graph)+0xf28;
        Call(0xa2a590,{},{table,P(&dummy)});
        controller[0x7d4/4]=P(graph);
        auto cmd=commands[2];
        U node=Call(0xa29c90,{0,P(&cmd),table});
        Word(node)=44;Word(node+4)=cmd;Word(node+8)=Word(cmd);Word(cmd)=node+4;
        std::memcpy(reinterpret_cast<void*>(node+12),p.plan.units[1].position,12);
        Word(node+24)=floats::Bits(1);
        U hovered=units[1].data[0x1ac/4];
        Word(hovered+0xdc)=0xf0502;
        Word(hovered+0x7b4)=p.motion;
        Byte(hovered+0x2d6)=p.motion==2;
        std::vector<std::uint16_t> heights((side+1)*(side+1),256);
        U field[]{P(heights.data()),side+1,side+1};
        U terrain[0x1540/4]{P(field),0,0,0,side,side};
        view.inner[1]=P(terrain);
        U resources[5]{};
        Call(0x5e88c0,{},{P(resources)});
        int box[]{13,14,15,16};
        Call(0x5e89d0,{0,P(resources)},{p.deposit,P(box)});
        view.data[0x440/4]=P(resources);
        U entries=view.Address()+0x118;
        Word(entries-16)=Word(entries-4)=entries;
        Word(entries-8)=entries+0x2c0;
        Word(entries-12)=entries+(p.buildTemplate?0x2c:0);
        std::memcpy(reinterpret_cast<void*>(entries+0x14),"factory",8);
        Word(entries+0x24)=7;Word(entries+0x28)=15;
        U bp=Word(commands[2]+0xcc);
        Word(bp+0xdc)=0xf0202;
        Word(bp+0x7b0)=p.restriction;
        auto entity=[](U ptr) { return ptr?Word(ptr-8+0x1a8):~0u; };
        U cursor=view.Address()+0x50c;
        for (U phase=0;phase<2;++phase) {
            precise=p.Hit(phase)?units[0].Address():0;
            nearby=p.Near(phase)?units[1].Address():0;
            Call(0xc20e40,{0,0,P(p.screen)},{P(controller)});
            Show(Byte(cursor));Point(reinterpret_cast<float*>(cursor+4));
            Show(entity(Word(cursor+16)));Show(Word(cursor+24));Show(Word(cursor+28));Show(Word(cursor+32));
            Show(entity(controller[0x7c0/4]));Show(entity(controller[0x7c8/4]));
            Show(Byte(P(controller)+0x7bd));
        }
        if (ui.Top()) std::abort();
        Call(0x5e8900,{0,P(resources)});
        Call(0xa29d80,{0,0,0,0,table});
        for (U ptr:{cursor+16,P(controller)+0x7c0,P(controller)+0x7c8})
            Call(0xab4ff0,{ptr,0});
        Byte(0x18ca540)=Byte(0x18f4588)=0;
        Word(0x18ca5d0)=0;
    }
};
} // namespace worldselect
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    auto dll=LoadLibraryExW(L"d3dx9_42.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    auto multiply=dll?GetProcAddress(dll,"D3DXMatrixMultiply"):nullptr;
    auto inverse=dll?GetProcAddress(dll,"D3DXMatrixInverse"):nullptr;
    if (!multiply || !inverse) return 3;
    SetImport(0x10c5a64,reinterpret_cast<void*>(multiply));
    SetImport(0x10c5a78,reinterpret_cast<void*>(inverse));
    camera32::Camera::defaultLOD=1;
    camera32::Camera::fpsFov=75;
    script32::Runtime runtime;
    std::uint32_t originalName[2]{};
    std::memcpy(originalName,reinterpret_cast<void*>(0xefdd2e),sizeof originalName);
    taskcounts32::Prepare();
    bind32::Entities();
    bind32::Install({});
    Call(0x106a160);
    bind32::CategoryBindings();
    for (std::uint32_t start:{0x10863d0,0x10863f0,0x1086410}) Call(start);
    Call(0xb661b0);
    clients::Init();
    Call(0x10671e0);
    {
        bind32::EntitiesSession catalog(worldselect::dispatchRecords);
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        worldselect::HoverDriver::Register();
        worldselect::HoverCases<worldselect::HoverDriver>(catalog.rules,argc>1?std::atoi(argv[1]):512);
    }
    entitytest::Shutdown();
    FreeLibrary(dll);
}
