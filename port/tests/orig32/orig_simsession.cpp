#include "army_create.h"
#include "sim_counted.h"
#include "diskwatch_probe.h"
#include "statvalues.h"
#include "entity_catch.h"
#include "../simsession_fixture.h"
#include "session_assets.h"

namespace simsession {
using bvser32::Word;
static U nav,cleared,heights,swallowed;
static bool skipProps;
extern "C" __attribute__((used)) U __cdecl SimProp(U sim,const char* name,U* pose,U scale,U flag,U other) {
    Require(sim==nav && !other);
    Show(99);Name(name);Show(pose[5]);Show(scale);Show(flag);
    return 0;
}
static __attribute__((naked)) void PropView() {
    asm volatile("pushl 16(%esp)\n\tpushl 16(%esp)\n\tpushl 16(%esp)\n\tpushl 16(%esp)\n\t"
                 "pushl %ecx\n\tpushl %edi\n\tcall _SimProp\n\taddl $24,%esp\n\tret");
}
static U __cdecl Arg(const char* key,U) {
    Require(!std::strcmp(key,"/noprops"));
    return skipProps;
}
static void __cdecl Error(U state) { Require(state);++swallowed; }
static void __cdecl Once(void*,void*) {}
static stats32::Text* __thiscall Resolve(void*,stats32::Text* out,const char*,U flag) {
    Require(!flag);
    stats32::Init(*out,"");
    return out;
}
static void __stdcall Refresh(U map,U x0,U y0,U x1,U y1) {
    Require(map && !x0 && !y0 && x1==0x7fffffff && x1==y1);
    ++heights;
}
static void __stdcall Agents(U p) { Require(p==nav && !cleared);++cleared; }
static void __cdecl Paths() { Require(cleared==1);++cleared; }
static void CheckHandler(U info,U slot,U state,U handler,U resume,U after) {
    U block=Word(info+16)+20*slot;
    Require(Word(info)==0x19930522 && Word(info+12)>slot);
    Require(Word(block)==state && Word(block+12)==1);
    U entry=Word(block+16);
    Require(Word(entry)==8 && Word(entry+4)==(slot ? 0x151cc4cu:0x151cc68u) && Word(entry+12)==handler);
    U frame[144]{};
    frame[143]=state;
    Require(entitycatch32::InvokeCatch(handler,P(frame+144))==resume && frame[143]==after);
}
static void Encode(World& w,U text,const std::string& name) {
    U obj[5]{};
    blueprint32::Get(P(w.vm.wrapper),obj,name.c_str());
    Require(Call(0x509eb0,{},{text,P(obj)})==text);
    blueprint32::Release(obj);
}

static void Test(const Start& d) {
    World w(d);
    U s=w.sim;
    Assets assets(w.rules);
    U fake[4]{},vt=P(fake),disk[24]{};
    fake[3]=P(reinterpret_cast<void*>(Resolve));
    disk[22]=P(&vt);Word(0x18ca488)=P(disk);
    stats32::Init(*reinterpret_cast<stats32::Text*>(P(w.map)+0x154c),"session.scmap");
    nav=s;
    Word(s+0x930)=Word(s+0x92c)=P(&nav);
    Word(s+0x924)=Word(s+0x9cc)=0;
    Word(s+0xb18)=d.focusArmy;
    Word(s+0x93c)=P(w.list+d.count);
    blueprint32::Run(w.vm,d.Code());
    Launch armies[]{Launch(d.mask),Launch(d.mask+1),Launch(d.mask+2),Launch(d.mask+3)};
    U launch[0xb4/4]{},p=P(launch),teams[4][7]{};
    Word(p+0x48)=P(armies);Word(p+0x4c)=P(armies+d.count);Word(p+0x50)=P(armies+4);
    Word(p+0x88)=d.Cheats();Word(p+0x8c)=d.RequestSource();Word(p+0x90)=d.Rounds();
    Word(p+0x94)=d.RequestTarget();Word(p+0x98)=d.Bets();
    Word(p+0xa4)=P(teams);Word(p+0xa8)=P(teams+d.count);Word(p+0xac)=P(teams+4);
    Word(p+0xb0)=d.seed;
    Encode(w,p+0x28,"ScenarioInfo");
    for (U i=0;i<d.count;++i) Encode(w,P(teams[i]),"setup"+std::to_string(i));

    U data[3][16]{},props[]{0,P(data),P(data+d.PropCount()),P(data+3)};
    for (U i=0;i<d.PropCount();++i) {
        auto* prop=data[i];
        stats32::Init(*reinterpret_cast<stats32::Text*>(prop),i ? "terrain/rocks/detail-large":"tree");
        prop[7]=Bits(1);prop[11]=Bits(3);prop[12]=Bits(i*.25f);prop[13]=Bits(2);
        prop[14]=Bits(1+i*.5f);prop[15]=i&1;
    }
    Word(p+0x9c)=P(props);skipProps=d.SkipProps();
    heights=cleared=0;
    Call(0x874c90,{},{s,p});
    Require(heights==1);
    for (U off:{0x8c8,0x8d4,0x8f0,0x8f4,0x924,0x9cc,0x9d0,0x9d4,0x9ec,0xab8})
        Require(Word(s+off));
    Show(*reinterpret_cast<unsigned char*>(s+0x906));Show(Word(s+0x9ac));Show(Word(s+0x9b0));
    Show(Word(s+0x9b4));Show(*reinterpret_cast<unsigned char*>(s+0x9b8));
    Show(taskcounts32::Count(0x4f5660));Show(Word(Word(s+0x924)));
    for (U i=0;i<5;++i) Show(Word(Word(s+0xab8)+4*i));
    Show((Word(s+0x93c)-Word(s+0x938))/4);
    for (U i=0;i<d.count;++i) {
        U a=w.list[i];
        Name(platoon32::Text(a+12));Name(platoon32::Text(a+40));Show(*reinterpret_cast<unsigned char*>(a+68));
        for (U off=0xa0;off<0xdc;off+=4) Show(Word(a+off));
    }
    Call(0x878010,{},{s});
    Require(cleared==2);
    Show(*reinterpret_cast<unsigned char*>(s+0x91c));Show(w.vm.Top());
    Name(blueprint32::Result(w.vm).c_str());
    auto release=[&](U offset,U fn) {
        Call(fn,{s+offset});
        Word(s+offset)=0;
    };
    release(0x9d0,0x880160);
    release(0x9d4,0x8801c0);
    for (U i=0;i<d.count;++i) {
        Call(0x80bff0,{0,w.list[i]},{1});
        w.list[i]=0;
        Call(0x4034a0,{0,P(teams[i])});
    }
    for (U i=0;i<d.PropCount();++i) Call(0x4034a0,{0,P(data[i])});
    Call(0x4034a0,{0,p+0x28});
    Call(0x4034a0,{0,P(w.map)+0x154c});
    for (U off:{0x8e4,0xb60}) if (Word(s+off)) Call(0xbbc8a0,{},{Word(s+off)});
    release(0x9cc,0x880100);
    Call(0xbbc8a0,{},{Word(s+0x924)});
    for (auto [off,fn]:{std::pair<U,U>{0x8f0,0x90b9f0},{0x8f4,0x913f20}}) {
        Call(fn,{},{Word(s+off)});
        Call(0xbbc8a0,{},{Word(s+off)});
    }
    Call(0x74e390,{0,Word(s+0x8c8)},{1});
    release(0x9ec,0x880220);
    release(0xab8,0x880360);
    U resources=Word(s+0x8d8);
    Require(Word(resources+4)==1 && Word(resources+8)==1);
    Require(Word(resources)==0x1381ae4 && Word(resources+12)==Word(s+0x8d4));
    Require(!Call(0x88d610,{0,resources},{0}));
    Call(0x880070,{s+0x8d4});
    Require(!Word(s+0x8d4) && !Word(s+0x8d8));
    Require(!taskcounts32::Count(0x632a40) && !taskcounts32::Count(0x8497c0));
    std::putchar('\n');
}
void Setup() {
    Register();
    vector32::Cleanup(0x88af80,{0x88afee});
    simcount32::CheckNull(0x88d5e0,0x1381ae4,0x88d6c0,0x88d600,0x88d610,0x88d720);
    watch32::Install();
    RegisterAssets();
    HookJump(0x808920,reinterpret_cast<void*>(PropView));
    HookJump(0x41f790,reinterpret_cast<void*>(Arg));
    HookJump(0xed0e50,reinterpret_cast<void*>(Error));
    HookJump(0x47b920,reinterpret_cast<void*>(Once));
    HookJump(0x49eab0,reinterpret_cast<void*>(Refresh));
    HookJump(0xb418c0,reinterpret_cast<void*>(Agents));
    HookJump(0xb4bb30,reinterpret_cast<void*>(Paths));
    CheckHandler(0x14f6418,0,10,0x875258,0x87520b,9);
    CheckHandler(0x14f6418,1,21,0x875be7,0x875a9e,17);
    CheckHandler(0x14f6418,2,38,0x876a23,0x87699a,37);
    CheckHandler(0x14f6418,3,87,0x876c26,0x876b7c,37);
    CheckHandler(0x14bea98,0,1,0x8780bf,0x8780cc,0);
}
} // namespace simsession
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using namespace simsession;
    Setup();
    unsigned n=argc>1 ? unsigned(std::atoi(argv[1])):128;
    for (unsigned i=0;i<n;++i) {
        Test(Start(i));
        Require(!taskcounts32::Count(0x4f5660) && watch32::Empty());
    }
    if (n>=8) Require(swallowed);
    Call(0x109b920);
}
