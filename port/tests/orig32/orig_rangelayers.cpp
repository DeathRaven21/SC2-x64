#include "world_view.h"
#include "range_renderer.h"
#include "../rangelayers_fixture.h"

namespace worldselect {
static const Layers* sample;
static U renderer,entities[2],desc[3],first,second;

static void __stdcall Draw(const void* c,const U* rings,U cutout) {
    Verify(Word(renderer+0x148)==first && Word(renderer+0x150)==second);
    auto n=(rings[2]-rings[1])/16;
    Show(Word(renderer+0x28));
    LayerWords(c,4);
    Show(cutout&255);
    Show(n);
    LayerWords(reinterpret_cast<const void*>(rings[1]),4*n);
    if (n) ++Word(renderer+0x28);
}
extern "C" void __cdecl RangePair(const void* pair,U slot) {
    Verify(slot==0x1527b90);
    LayerWords(pair,2);
}
static void __attribute__((naked)) Pair() {
    __asm__("pushl 4(%esp); pushl %eax; call _RangePair; addl $8,%esp; retl $4");
}
extern "C" void __cdecl SceneQuery(U* vector,U scene,U flags) {
    Verify(flags==0x100 && scene==Word(0x18ca63c)+0x68 && vector[0]==vector[1]);
    for (auto p:entities) { Word(vector[1])=p; vector[1]+=4; }
}
static void __attribute__((naked)) Query() {
    __asm__("pushl 8(%esp); pushl 8(%esp); pushl %eax; call _SceneQuery; addl $12,%esp; retl $8");
}
static U __thiscall Describe(void*) { return P(desc); }
static U __thiscall Width(void*,U h) { return sample->Width(h); }
static U __thiscall Height(void*,U h) { return sample->Height(h); }
static float __thiscall Distance(void*) { return sample->zoom; }
template<class F> U Fn(F f) { return P(reinterpret_cast<void*>(f)); }

struct LayerHost : Original {
    using Original::Original;
    void RenderLayers(const Layers& s) {
        sample=&s;
        script32::State ui;
        U owner[16]{};
        owner[0x30/4]=P(ui.wrapper);
        Word(0x18ca5d0)=P(owner);
        Verify(!ui.Run(s.Script().c_str()));
        Word(0x1526904)=s.selected|(U(s.highlighted)<<8)|(U(s.build)<<16);
        Word(0x15268c4)=WordOf(s.feather);
        Word(0x18c98b0)=WordOf(s.fraction);
        range32::Renderer range;
        renderer=range.address;
        range.Select(s.Setup([&](const std::string& name,U mask,U a,U b,U c,bool cutout) {
            stats32::Text text{};
            range.Init(text,name);
            U words[]={mask},p=P(words),category[]={0,0,0,0,p,p+4,p+4,p},point[2]{};
            Call(0x9f1420,{0,P(point),P(category)},{renderer,P(&text),a,b,c,P(point),U(cutout)});
            Call(0x4034a0,{0,P(&text)});
        }));

        U army[2][0x220/4]{},armies[2]{P(army[0]),P(army[1])};
        view.data[0x408/4]=P(armies);
        view.data[0x4c0/4]=s.focus;
        view.data[0x4f4/4]=s.area;
        view.data[0x4f8/4]=WordOf(s.radius);
        std::memcpy(view.data+0x4fc/4,s.color,16);
        U* cursor=view.data+0x50c/4;
        cursor[0]=s.valid;
        std::memcpy(cursor+1,s.position,12);
        cursor[6]=~0u;
        for (U j=0;j<2;++j) {
            U* fields=army[j]+0x1e4/4;
            fields[0]=WordOf(2.5f); fields[1]=WordOf(3.5f);
            fields[2]=s.i%4-1; fields[3]=WordOf(s.radius);
            fields[4]=WordOf(float(j)); fields[5]=WordOf(-2);
            U bp=Call(0x5b6f60,{0,view.data[0x30/4]},{j});
            Word(bp+0x6ec)=s.Sensor(j,0);
            Word(bp+0x6f4)=s.Sensor(j,1);
            Word(bp+0x6f0)=s.Sensor(j,2);
            Word(bp+0x41c)=WordOf(float(s.Sensor(j,3)));
            U actor=entities[j]=units[j].Address();
            Word(actor+0x1ac)=bp;
            Word(actor+0x180)=armies[j];
            Word(actor+0x1a8)=12+j+(j<<20);
            Word(actor+0x15c)=s.Built(j)|(U(s.Dead(j))<<8);
            Word(actor+0x70)=Word(actor+0x8c)=WordOf(1);
            Word(actor+0x80)=WordOf(51.f+j);
            Word(actor+0x84)=WordOf(8);
            Word(actor+0x88)=WordOf(6);
            Word(actor+0x9c)=WordOf(12.f+j);
            Word(actor+0xa0)=WordOf(8);
            Word(actor+0xa4)=WordOf(4);
            Word(actor+0xa8)=WordOf(1);
            Word(actor+0x1a0)=WordOf(-1);
            for (U k=0;k<8;++k) Word(actor+0x130+4*k)=s.Sensor(j,k+5);
            if (s.Chosen(j)) {
                U out[3]{};
                Call(0x9c5d70,{0,0,0,0,P(out)},{Selection(),actor});
            }
            if (s.Target()==j) {
                cursor[4]=actor+8; cursor[5]=Word(actor+8);
                Word(actor+8)=P(cursor+4);
            }
        }
        U slots[]={0,Fn(Describe)},texture=P(slots),other=P(slots);
        U refs[2][2]={{P(&texture),0},{P(&other),0}};
        first=refs[0][0]; second=refs[1][0];
        desc[1]=s.width;desc[2]=s.height;
        U methods[21]{},camera=P(methods);
        methods[20]=Fn(Distance);
        U services[8]{};
        services[6]=Fn(Width); services[7]=Fn(Height);
        Word(0x1937314)=1;
        Word(0x18f9760)=P(services);
        Word(renderer+0x28)=97;
        Call(0x9f1860,{0,renderer},{view.Address(),s.head,P(&camera),P(refs[0]),P(refs[1])});
        Verify(!Word(renderer+0x148) && !Word(renderer+0x150));
        Show(Word(renderer+0x28));
        Verify(!ui.Top());
        Call(0x659980,{0,P(cursor+3)});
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
    cmd32::RegisterCommand();
    orders32::RegisterUserUnit(true);
    Call(0x106b7b0);Call(0x106b7d0);
    Call(0x1066630);
    Call(0xb661b0);
    clients::Init();
    Call(0x1088aa0);
    Call(0x108e540);
    Call(0x108e520);
    Call(0x10671e0);
    range32::Prepare();
    Call(0x9efa60);
    HookJump(0x45f570,reinterpret_cast<void*>(worldselect::Pair));
    HookJump(0x534de0,reinterpret_cast<void*>(worldselect::Query));
    HookJump(0x9f25c0,reinterpret_cast<void*>(worldselect::Draw));
    {
        auto data=worldselect::RangeCatalog();
        bind32::EntitiesSession catalog(data.c_str());
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        worldselect::RunLayers<worldselect::LayerHost>(catalog.rules,argc>1?std::atoi(argv[1]):512);
    }
    Call(0x9f0060);
    Call(0x10a3aa0);Call(0x10a3a90);
    entitytest::Shutdown();
    cmd32::ReleaseCommand();
    Call(0x10be800);
}
