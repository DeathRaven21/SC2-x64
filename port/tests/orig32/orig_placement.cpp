#include "world_view.h"
#include "shape_batch.h"
#include "../placement_fixture.h"

namespace worldselect {
struct Preview : Original {
    using Original::Original;
    static void __stdcall Select(U,const char* name) { Text(name); }
    static U* Solid(U* out,U color) {
        if (color!=~0u) std::abort();
        out[0]=out[1]=0;
        return out;
    }
    static void __stdcall Bind(U) { std::putchar('w'); }
    static U __thiscall Visible(U self) { return self+0x180; }
    static void __thiscall Query(Preview* self,U mask,const float*,U* list) {
        if (mask==0x100) {
            Word(list[1])=self->units[2].Address();
            list[1]+=4;
        }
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
    static inline U* current;
    static inline bool shift;
    static void __stdcall NoGraph(U,U* out,U) { out[0]=out[1]=0; }
    static bool __cdecl Shift(U key) {
        if (key!=0x132) std::abort();
        return shift;
    }
    static void __cdecl Snapshot(U* out,U cursor,U modifiers) {
        if (cursor!=Word(0x18ca63c)+0x50c || modifiers) std::abort();
        std::memcpy(out,current,0x60);
    }
    static void Register() {
        // The unwind at 0x1036600 owns the ten inline prop-query slots of
        // 0xa53a70. Check both release branches outside the exception path.
        U slots[10]{},base=P(slots);
        slots[0]=base+40;
        for (U p:{base,Call(0xefe00e,{},{64})}) {
            U list[]{p,p+20,p==base?base+40:p+64,base};
            Call(0xa55080,{0,0,0,0,P(list)});
            if (list[0]!=base || list[1]!=base || list[2]!=base+40) std::abort();
        }
        HookJump(0xa8c070,reinterpret_cast<void*>(NoGraph));
        HookJump(0xa1f730,reinterpret_cast<void*>(Snapshot));
        HookJump(0x9a5820,reinterpret_cast<void*>(Shift));
        displaySlots[6]=P(reinterpret_cast<void*>(Width));
        display[0]=P(displaySlots);
        HookJump(0x4332a0,reinterpret_cast<void*>(Display));
        HookJump(0x5349b0,reinterpret_cast<void*>(Query));
        shapes::InitShapes();
        HookJump(0x43a590,reinterpret_cast<void*>(Select));
        HookJump(0x44d3d0,reinterpret_cast<void*>(Solid));
        HookJump(0x43a9d0,reinterpret_cast<void*>(Bind));
        Word(0x1526730)=0x40000000;
    }
    void Place(const PlacePlan& e,const std::uint16_t* samples,const unsigned char* water) {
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
        U builders=view.Address()+0x4d8;
        Call(0x9c5d40,{0,0,0,0,builders});
        if (e.subset) {
            U result[3]{};
            Call(0x9c5d70,{0,0,0,0,P(result)},{builders,units[1].Address()});
        }
        U cameraSlots[48]{},camera[0x600/4]{P(cameraSlots),P(e.final)};
        displayWidth=e.displayWidth;
        cameraSlots[1]=P(reinterpret_cast<void*>(Name));
        cameraSlots[2]=P(reinterpret_cast<void*>(Camera));
        cameraSlots[5]=P(reinterpret_cast<void*>(Project));
        U worldCamera=P(camera);
        Word(0x1934b78)|=1;
        Word(0x193477c)=P(&worldCamera);
        Word(0x1934780)=Word(0x1934784)=P(&worldCamera)+4;
        cameraSlots[0xb4/4]=P(reinterpret_cast<void*>(Visible));
        PreviewPlan v(e.index);
        std::memcpy(view.army+0x98/4,v.available,8);
        std::memcpy(reinterpret_cast<void*>(bp+0x520),v.price,8);
        for (int j=0;j<2;++j) std::memcpy(units[j].data+0x644/4,v.multiplier[j],8);
        U preview[32]{view.Address()},event[32]{e.kind==3?3u:2u,0,bp};
        float p[3];
        PreviewPoint(e,p);
        U transform[7]{0x3f800000},color=0;
        Call(0xa53a70,{0,P(p)},{P(preview),P(event),P(&v.number),P(transform),P(&color)});
        Show(color);Show(preview[0x54/4]);Point(reinterpret_cast<float*>(transform+4));
        U model[0x1a0/4]{},models[2]{P(model)};
        model[0xc4/4]=Word(0x18ca55c);
        model[0x28/4]=model[0x2c/4]=color;
        std::memcpy(model+0xb0/4,transform+4,12);
        U mesh[0x100/4]{},table[1]{bp};
        mesh[0x70/4]=0x42c80000;
        preview[1]=P(mesh);
        preview[3]=P(models);
        preview[4]=P(models)+8;
        preview[7]=P(table);preview[8]=P(table)+4;
        U visible[]{units[2].Address()+8,0,0,0};
        camera[0x180/4]=P(visible);camera[0x184/4]=P(visible)+(v.nearby?16:0);
        camera[0x550/4]=0x3d000000;
        shapes::Session batch;
        current=event;
        shift=(e.index&1)!=0;
        view.data[0x50c/4]=1;
        Call(0xa53450,{0,P(camera),P(preview)},{P(&batch)});
        current=nullptr;
        Call(0xa540d0,{P(p),0,0,0,P(preview),P(&color)},{bp,P(transform)});
        Show(color);Show(preview[0x54/4]);Point(reinterpret_cast<float*>(transform+4));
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
        worldselect::Preview::Register();
        worldselect::PlaceCases<worldselect::Preview>(catalog.rules,argc>1?std::atoi(argv[1]):512);
    }
    entitytest::Shutdown();
}
