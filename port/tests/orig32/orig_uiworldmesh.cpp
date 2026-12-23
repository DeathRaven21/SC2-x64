#include "maui_control.h"
#include "scm_factory.h"
#include "spatialtree.h"
#include "../uiworldmesh_fixture.h"

namespace uiworld {
using scm32::Word;
using Text=stats32::Text;
static scm32::Resource model;
static U service[16]{},factory[12]{},*resources=factory,shaders;
static U manager=0x19349e8;
static U session[0x480/4]{},unit[0x470/4]{},prop[0x200/4]{},bp[48]{},level[14]{};
static U rules[24]{},table=P(rules);
static U __thiscall FindUnit(U,Text* id) {
    Check(!std::strcmp(id->c_str(),"testbp"));
    return P(unit);
}
static U __thiscall FindProp(U,Text* id) {
    Check(!std::strcmp(id->c_str(),"testbp"));
    return P(prop);
}
static U __thiscall FindMesh(U,Text* id) {
    Check(!std::strcmp(id->c_str(),"testmesh"));
    return P(bp);
}
static U __thiscall Resources(U) { return P(&resources); }
static U __thiscall Library(U) { return P(&shaders); }
static U __thiscall Device(void*) { static U caps[16]{}; return P(caps); }
static bool __stdcall Blending(U) { return false; }
static bool __stdcall Testing(U,Text*) { return false; }
static U* __thiscall Request(U,U* out,const char*,U,U) {
    out[0]=out[1]=0;
    return out;
}
extern "C" __attribute__((used)) U __cdecl LookupModel(U out,const char* name,U,U) {
    Check(!std::strcmp(name,"/a.scm"));
    Word(out)=model.mesh;
    Word(out+4)=P(model.handle.control);
    ++model.handle.control->strong;
    return out;
}
static __attribute__((naked)) void Asset() {
    asm volatile("pushl 12(%esp); pushl 12(%esp); pushl 12(%esp); pushl %esi;"
                 "call _LookupModel; addl $16,%esp; ret");
}

void Setup() {
    taskcounts32::Prepare();
    stats32::PrepareValues(true);
    scm32::Prepare();
    Call(0x10647a0);
    for (U fn:{0xb5ec70u,0xb5edb0u,0x1066240u,0x10662a0u,0x10662b0u,0x1065f10u,0x1066630u}) Call(fn);
    for (U fn:{0x108caa0u,0x108cac0u}) Call(fn);
    for (U fn=0x108cae0;fn<=0x108cbf0;fn+=16) Call(fn);
    Call(0xb5d550);
    Call(0xb661b0);
    HookJump(0x4d86c0,reinterpret_cast<void*>(Asset));
    HookJump(0x461650,reinterpret_cast<void*>(Blending));
    HookJump(0x461740,reinterpret_cast<void*>(Testing));
    static U device=P(service);
    service[2]=P(reinterpret_cast<void*>(Device));
    service[14]=P(reinterpret_cast<void*>(Resources));
    service[15]=P(reinterpret_cast<void*>(Library));
    factory[10]=factory[11]=P(reinterpret_cast<void*>(Request));
    Word(0x1937314)=1;
    Word(0x18f9760)=P(service);
    Word(0x18f3238)=P(&device);
    Word(0x193560c)=1;
    Call(0x9e13f0);
    Call(0x1097ec0);
    Call(0x1098220);
    Call(0x1098340);
    Call(0x106af80);
    Call(0x106af60);
    U db=manager+0xfc;
    Call(0x532bf0,{0,128,0,0,db},{128});
    for (U p=Word(db+4);p!=Word(db+8);p+=4)
        if (Word(p)) tree::Original::InitMasks(tree::Ptr(Word(p)));
    rules[15]=P(reinterpret_cast<void*>(FindUnit));
    rules[16]=P(reinterpret_cast<void*>(FindProp));
    rules[17]=P(reinterpret_cast<void*>(FindMesh));
    unit[0x440/4]=Bits(1.5f);
    prop[0x1b4/4]=Bits(.75f);
    for (U id:{P(unit)+0x444,P(prop)+0x198})
        stats32::Init(*reinterpret_cast<Text*>(id),"testmesh");
    stats32::Init(*reinterpret_cast<Text*>(level),"/a.scm");
    level[7]=Bits(250.f);
    bp[0x64/4]=P(level);
    bp[0x68/4]=bp[0x6c/4]=P(level+14);
    session[0x30/4]=P(&table);
    Word(0x18ca63c)=P(session);
    Word(0x1526944)=Bits(20.f);
}
struct Original final : maui32::State {
    U item=0,actor=0;
    Original() {
        Call(bvser32::Slot(0x18cde58,0),{0,0x18cde58},{P(vm.wrapper)});
        for (U form=Word(0x1528298);form;form=Word(form+16)) {
            auto str=[&](U i) { return reinterpret_cast<const char*>(Word(form+i)); };
            Form(str(4),str(8),str(12));
        }
        Bind();
    }
    void Script(const std::string& code) { Run(code.c_str()); }
    void Begin() {
        session[0x474/4]=Word(0x18ca560)=trial+123;
        Check(model.Load("/a.scm"));
    }
    void NoMesh() {
        U obj[5]{};
        Global(obj,"item");
        item=Call(0xa6d000,{0,0,0,0,0,P(obj)},{P(vm.wrapper)});
        Release(obj);
        Check(item && Word(item)==0x139c404 && !Word(item+0x34));
        Check(Call(0xa69fa0)==0x18f0068 && Call(0xa6ce50)==0x18f0068);
        U ref[2]{};
        Call(0xa69fe0,{0,item},{P(ref)});
        Check(ref[0]==item && ref[1]==0x18f0068 && Word(ref[1]+8)==0x38);
    }
    void Created() {
        actor=Word(item+0x34);
        Check(actor && Word(actor+0x34)==trial+123);
        U mesh=Word(actor+0x20),lod=Word(Word(mesh+0x30));
        std::printf("%08x %08x %u ",Word(actor+0x28),Word(lod+8),Word(actor+0x9c)&255);
        Words(reinterpret_cast<void*>(actor+0x38),12);
        Values(Word(actor+0x28),Word(actor+0x2c),reinterpret_cast<void*>(actor+0x38),
               Call(0xa6a090,{item})&255,Word(actor+0x54),Word(actor+0x58),Word(actor+0x5c),Word(actor+0x60));
    }
    void Sample() {
        U p=actor;
        Values(Word(p+0x28),Word(p+0x2c),reinterpret_cast<void*>(p+0x38),Word(p+0x9c)&255,
               Word(p+0x54),Word(p+0x58),Word(p+0x5c),Word(p+0x60));
        Word(0x18ca560)=trial+124;
        Word(0x18ca55c)=Bits(.375f);
        Call(0x9e0e30,{0,0,0,0,0,p});
        Words(reinterpret_cast<void*>(p+0xa0),28);
    }
    void Methods() {
        U xyz[3]{},sphere[4]{},aabb[6]{},box[15]{},scroll[4]{};
        Call(0xa6a140,{P(xyz),item});
        Call(0xa6a190,{P(sphere),item});
        Call(0xa6a1c0,{item,0,0,0,P(aabb)});
        Call(0xa6a200,{item,0,0,0,P(box)});
        Call(0xa6a220,{item,trial&1},{P(scroll)});
        Words(xyz,12);
        Words(sphere,16);
        Words(aabb,24);
        Words(box,60);
        for (U i=0;i<4;++i)
            Check(Call(0xa6cea0,{0,P(scroll)},{i})==P(scroll+i));
        Words(scroll,16);
        Call(0xa6a080,{item,trial&1});
        Call(0xa6a0b0,{item,0,0,0,0,0,Bits(3.25f)});
        Call(0xa6a0c0,{item,0,0,0,0,0,Bits(-8.f)});
        Call(0xa6a0d0,{item,0,0,0,0,0,Bits(.5f)});
        Call(0xa6a0e0,{item,0,0,0,0,0,Bits(7.f)});
        Call(0xa6a0f0,{item,0x23456789});
        Call(0xa6a110,{item},{Bits(3.f),Bits(4.f),Bits(5.f)});
        Call(0xa6a000,{item},{Bits(15.f),Bits(6.f),Bits(7.f),Bits(1.f),0,0,0});
        Values(Word(actor+0x28),Word(actor+0x2c),reinterpret_cast<void*>(actor+0x38),
               Call(0xa6a090,{item})&255,Word(actor+0x54),Word(actor+0x58),Word(actor+0x5c),Word(actor+0x60));
        Word(0x18ca560)=trial+125;
        Word(0x18ca55c)=Bits(.5f);
        Call(0x9e0e30,{0,0,0,0,0,actor});
        Words(reinterpret_cast<void*>(actor+0xa0),28);
    }
    void RenderStance(U frame,float expected) {
        Word(0x18ca560)=trial+frame;
        Word(0x18ca55c)=Bits(.5f);
        Call(0x9e0e30,{0,0,0,0,0,actor});
        Words(reinterpret_cast<void*>(actor+0xa0),28);
        U xyz[3]{};
        Call(0xa6a140,{P(xyz),item});
        Check(xyz[0]==Bits(expected));
    }
    void End() {
        Check(Word(manager+0x80)==manager+0x80);
        model.Drop();
    }
};
} // namespace uiworld
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    uiworld::Setup();
    int status=uiworld::Run<uiworld::Original>(argc,argv);
    for (auto fn:{0x10baa30u,0x10bdb30u,0x109b920u,0x109bca0u,0x109bc40u,0x109bbb0u}) Call(fn);
    return status;
}
