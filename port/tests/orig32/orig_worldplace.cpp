#include "world_view.h"
#include "../worldplace_fixture.h"

namespace worldselect {
struct Gesture : Original {
    using Original::Original;
    static inline U sound[8]{};
    static void __thiscall Play(void*,U* name) { Text(reinterpret_cast<const char*>(name[1])); }
    static inline U clearView=0;
    static void __cdecl Observe(U vec) {
        U clear,order;
        asm volatile("" : "=c"(clear),"=d"(order));
        if (clearView) Call(0xa8cd90,{0,0,0,0,clearView});
        Show(0xc01);Show(Word(order+0xc));Show(clear&255);
        for (U i=Word(vec);i<Word(vec+4);i+=4) Show(Word(Word(i)+0x1a8));
    }
    static U __thiscall Pick(U self,U out,U,U) {
        std::memcpy(reinterpret_cast<void*>(out),reinterpret_cast<void*>(Word(self+4)),12);
        return out;
    }
    static void __cdecl Done() { Show(0x1234); }
    static void __thiscall Query(Gesture* self,U,const float*,U* list) {
        Word(list[1])=self->units[2].Address();
        list[1]+=4;
    }
    static inline U displaySlots[7]{},display[2]{},displayWidth;
    static U __cdecl Display() { return P(display); }
    static U __thiscall Width(U,U) { return displayWidth; }
    static const char* __thiscall Name(U) { return "WorldCamera"; }
    static U __thiscall Camera(U self) { return self; }
    static float* __thiscall Project(U,float* out,const float* point) {
        out[0]=point[0];out[1]=point[2];
        return out;
    }
    static void Register() {
        displaySlots[6]=P(reinterpret_cast<void*>(Width));
        display[0]=P(displaySlots);
        HookJump(0x4332a0,reinterpret_cast<void*>(Display));
        HookJump(0xa3d350,reinterpret_cast<void*>(Observe));
        HookJump(0x5349b0,reinterpret_cast<void*>(Query));
        sound[7]=P(reinterpret_cast<void*>(Play));
        Word(0x18f0c20)=P(sound);
        Word(0x18cebbc)=0x7fc00000;
    }
    void Place(const PlacePlan& e,const std::uint16_t* samples,const unsigned char* water) {
        Word(0x15264cc)=floats::Bits(e.SearchRadius());
        Word(0x15264d0)=floats::Bits(e.SnapFactor());
        script32::State ui;
        U owner[16]{};
        owner[0x30/4]=P(ui.wrapper);
        Word(0x18ca5d0)=P(owner);
        if (ui.Run(e.Script().c_str())) std::abort();
        U surface[4]{side|(side<<16),area,0,P(water)};
        U grids[5]{0,P(cost),0,0,P(surface)};
        U holders[5]{0,P(grids+1),0,0,P(grids+4)};
        catalog[3]=P(holders);catalog[4]=P(holders+5);
        *reinterpret_cast<unsigned char*>(0x18ca50d)=e.waterChecks;
        *reinterpret_cast<unsigned char*>(0x18ca544)=e.append;
        U field[]{P(samples),side+1,side+1};
        U terrain[0x1540/4]{P(field),0,0,0,side,side};
        terrain[0x1534/4]=e.water;
        terrain[0x1538/4]=0x41000000;
        view.inner[1]=P(terrain);
        U resources[5]{};
        Call(0x5e88c0,{},{P(resources)});
        if (e.deposit) for (auto& d:e.deposits) {
            int box[]{d.x,d.z,d.x+2,d.z+2};
            Call(0x5e89d0,{0,P(resources)},{d.type,P(box)});
        }
        view.data[0x440/4]=P(resources);
        view.army[0x18c/4]=e.allowWater?0x100:0;
        U node=P(this);
        view.data[0x6c/4]=P(&node);view.data[0x70/4]=P(&node)+4;
        U bp=Word(commands[2]+0xcc);
        auto footprint=[&](U b) {
            Word(b+0xdc)=0xf0202;
            Word(b+0xe4)=0xc2480000;
            Word(b+0xe8)=0x42480000;
            std::memset(reinterpret_cast<void*>(b+0x784),0,16);
            std::memcpy(reinterpret_cast<void*>(b+0x528),&e.limit,4);
        };
        for (auto& u:units) footprint(u.data[0x1ac/4]);
        footprint(bp);
        Word(bp+0xdc)=0xf0000|e.sizeX|(e.sizeZ<<8);
        float skirt[]{float(e.sizeX),float(e.sizeZ)};
        std::memcpy(reinterpret_cast<void*>(bp+0x78c),skirt,8);
        Word(bp+0x7ac)=e.layers;Word(bp+0x7b0)=e.type;
        *reinterpret_cast<unsigned char*>(bp+0x7c3)=e.overrideWater;
        units[2].data[0x698/4]=e.flags;
        units[2].data[0x15c/4]=e.underway;
        view.data[0x530/4]=e.enable?0x100:0;
        view.data[0x50c/4]=1;
        view.data[0x524/4]=~0u;
        clearView=(e.index&2)?view.Address():0;
        U entries=view.Address()+0x118;
        Word(entries-16)=Word(entries-4)=entries;
        Word(entries-8)=entries+0x2c0;
        Word(entries-12)=entries+0x2c*e.entries;
        for (U i=0;i<e.entries;++i) {
            auto p=e.GetEntry(i);
            U target=entries+i*0x2c;
            std::memcpy(reinterpret_cast<void*>(target),&p,16);
            std::memcpy(reinterpret_cast<void*>(target+0x14),p.name,std::strlen(p.name)+1);
            Word(target+0x24)=std::strlen(p.name);
            Word(target+0x28)=15;
        }
        std::memcpy(view.data+0x3d8/4,&e.width,4);
        std::memcpy(view.data+0x3dc/4,&e.height,4);
        U builders=view.Address()+0x4d8;
        Call(0x9c5d40,{0,0,0,0,builders});
        if (e.subset) {
            U result[3]{};
            Call(0x9c5d70,{0,0,0,0,P(result)},{builders,units[1].Address()});
        }
        U cameraSlots[8]{},camera[0x600/4]{P(cameraSlots),P(e.final)};
        displayWidth=e.displayWidth;
        cameraSlots[1]=P(reinterpret_cast<void*>(Name));
        cameraSlots[2]=P(reinterpret_cast<void*>(Camera));
        cameraSlots[5]=P(reinterpret_cast<void*>(Project));
        U worldCamera=P(camera);
        Word(0x1934b78)|=1;
        Word(0x193477c)=P(&worldCamera);
        Word(0x1934780)=Word(0x1934784)=P(&worldCamera)+4;
        if (e.type) {
            U event[3]{2,0,bp};
            float out[3]{};
            Show(Call(0xab9330,{},{view.Address(),P(event),P(e.final),P(out)})&255);
            Point(out);
        }
        cameraSlots[7]=P(reinterpret_cast<void*>(Pick));
        float point[2]{e.point[0],e.point[2]},out[3]{};
        Show(Call(0xab90f0,{P(point),0,view.Address()},{e.index%5-2,e.index%7-3,bp,P(out)})&255);
        Point(out);
        std::int16_t cell[]{e.CellX(),e.CellZ()};
        U direct[4]{},search[4]{};
        Show(Call(0xab8ba0,{P(cell),bp},{view.Address(),P(direct)})&255);
        for (auto v:direct) Show(v);
        Show(Call(0xab9080,{bp,P(cell)},{view.Address(),P(search)})&255);
        // With no visited site the x86 failure path copies uninitialized scratch.
        if (e.SearchRadius()>0) for (auto v:search) Show(v);
        U event[16]{e.pad?16u:7u};event[0x20/4]=e.keys;
        auto capture=[&](U key) {
            event[6]=key;
            Call(0xa22ff0,{},{view.Address(),P(event),P(camera),P(formation),
                               P(reinterpret_cast<void*>(Done))});
            U drag=Call(0x98d560);
            if (!drag || Call(0x98d570)!=key) std::abort();
            Show(key);
            return drag;
        };
        if (e.index%3==0) capture(11);
        capture(9);
        Call(0x98d580,{},{0});
        if (Call(0x98d560) || Call(0x98d570)) std::abort();
        U drag=capture(e.pad?4:1);
        Point(reinterpret_cast<const float*>(formation+0x38/4));
        Point(reinterpret_cast<const float*>(formation+0x44/4));
        if (e.index&1) Call(0xa22d50,{0,drag},{P(event)});
        else Call(0xa22d60,{0,drag},{22,18});
        Point(reinterpret_cast<const float*>(formation+0x44/4));
        Call(0xa22da0,{0,drag},{P(event)});
        if (Call(0x98d560)) std::abort();
        if (!e.pad) {
            Point(reinterpret_cast<const float*>(formation+0x38/4));
            Point(reinterpret_cast<const float*>(formation+0x44/4));
            Show(Word(builders+8));
        }
        Show(view.flag);
        for (auto& queue:q) {
            U v=queue.Commands();
            Show((Word(v+4)-Word(v))/8);
        }
        Text(blueprint32::Result(ui).c_str());
        Word(0x18ca5d0)=0;
        Word(0x193477c)=Word(0x1934780)=Word(0x1934784)=0;
        Call(0x9c2560,{builders});
        Call(0x5e8900,{0,P(resources)});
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
    Call(0xb661b0);
    clients::Init();
    Call(0x10671e0);
    {
        auto data=worldselect::PlaceCatalog();
        bind32::EntitiesSession catalog(data.c_str());
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        worldselect::Gesture::Register();
        worldselect::PlaceCases<worldselect::Gesture>(catalog.rules,argc>1?std::atoi(argv[1]):512);
    }
    entitytest::Shutdown();
}
