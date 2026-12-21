#include "height_map.h"
#include "frustum.h"
#include "classic_locale.h"
#include "../mapplacement_fixture.h"

namespace placement {
struct Control {
    U* methods;
    unsigned strong=1,weak=1,released=0,destroyed=0;
    static void __thiscall Release(Control* self) { ++self->released; }
    static void __thiscall Destroy(Control* self) { ++self->destroyed; }
    Control() {
        static U vt[]{0,P(reinterpret_cast<void*>(Release)),P(reinterpret_cast<void*>(Destroy))};
        methods=vt;
    }
};
struct Original {
    terrain32::Map heights{dim,dim};
    U map[0x1578/4]{P(&heights)},unit[0x800/4]{},vt[5]{},resources[5]{};
    unsigned char cells[dim*dim]{};
    Original() {
        vt[4]=0x5a7620;
        unit[0]=P(vt);
        map[0x1428/4]=P(cells);
        map[0x142c/4]=map[0x1430/4]=dim;
        reinterpret_cast<unsigned char*>(map)[0x1434+9]=1;
        Call(0x5e88c0,{},{P(resources)});
        Rect2i mass{5,5,7,7},hydro{9,8,11,10};
        Call(0x5e89d0,{0,P(resources)},{1,P(&mass)});
        Call(0x5e89d0,{0,P(resources)},{2,P(&hydro)});
        Control c;
        U pointer[]{P(map),P(&c)};
        Call(0x626cc0,{P(pointer)});
        Check(!c.strong && !c.weak && c.released==1 && c.destroyed==1);
    }
    ~Original() { Call(0x5e8900,{0,P(resources)}); }
    void Begin(const Sample& s) {
        std::memcpy(heights.Data(),s.heights,sizeof s.heights);
        heights.UpdateRanges({0,0,dim,dim});
        std::memset(cells,0,sizeof cells);
        if (U(s.blockX)<dim && U(s.blockZ)<dim) cells[s.blockX+dim*s.blockZ]=9;
        map[0x1534/4]=s.active;
        map[0x1538/4]=Bits(s.water);
        std::memcpy(unit+0xdc/4,&s.primary,16);
        unit[0x75c/4]=Bits(s.variation);
        std::memcpy(unit+0x784/4,s.skirt,16);
        unit[0x7ac/4]=s.layers;
        unit[0x7b0/4]=s.restriction;
        unit[0x7b4/4]=s.mobile;
        static const char* args[]{"fixture","/NoMaSs"};
        *reinterpret_cast<U*>(0x16875a0)=s.noMass ? 2:1;
        *reinterpret_cast<U*>(0x16875a4)=P(args);
    }
    void SampleAt(const Sample& s) {
        Word(CallSSE(0x624c30,{P(map),U(s.cell.x),0,0,0,U(s.cell.z)}));
        for (auto* fp:{&s.primary,&s.alternate}) {
            Word(Call(0x624c80,{P(map),P(&s.cell)},{P(fp)}));
            Word(Call(0x624f90,{P(map),P(&s.cell)},{P(fp)}));
        }
    }
    void CheckRange(const Sample& s) {
        float a=0,b=0;
        Word(Call(0x625120,{P(&s.bounds)},{P(unit),P(map),P(&a),P(&b)})&255);
        Word(Bits(a)); Word(Bits(b));
        Word(Call(0x625380,{P(map),0,P(&s.bounds)},{P(unit),P(&a),P(&b)})&255);
        Word(Bits(a)); Word(Bits(b));
    }
    void Build(const Sample& s,bool withArea) {
        Site out{};
        Regs r{P(map),P(&s.alternate)};
        U result=withArea ? Call(0x625890,r,{P(unit),P(&s.center),P(&s.overrideArea),P(resources),P(&out),s.allowWater})
                          : Call(0x6254d0,r,{P(unit),P(&s.center),P(resources),P(&out),s.allowWater});
        Word(result&255); Point(out.position); Word(out.layers);
    }
    void Trace(const Sample& s) {
        planes32::Ray ray{s.start,s.direction,0,64};
        Contact c{-3,-2,-1};
        Vector3 hit{};
        for (U p:{P(&c),0u}) {
            Check(Call(0x626c80,{P(map),P(&ray),0,0,0,p},{P(&hit)})==P(&hit));
            Point(hit);
        }
        Word(Bits(c.time)); Word(Bits(c.reserved)); Word(c.kind);
    }
};
} // namespace placement

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    Call(0x10671e0);
    *reinterpret_cast<uint32_t*>(0x193d3cc)=1; // select SSE2 ceil
    return placement::Run<placement::Original>(argc>1?std::atoi(argv[1]):2048);
}
