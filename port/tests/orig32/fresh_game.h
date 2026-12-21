#pragma once
#include "bdf.h"
#include "army_create.h"
#include "diskwatch_probe.h"
#include "navwave_driver.h"
#include "statvalues.h"
#include "../freshgame_fixture.h"

namespace freshgame {
using bvser32::Word;
static U attached;
static bool skipProps=true;
static const Request* request;
static U __cdecl Arg(const char* option,U) {
    if (!std::strcmp(option,"/noprops")) return skipProps;
    if (!std::strcmp(option,"/spewbp")) return 0;
    Require(!std::strcmp(option,"/synclog") || !std::strcmp(option,"/navdesync"));
    return 0;
}
static void* __stdcall Scope(void* p,const stats32::Text*) { return p; }
static void __stdcall End(void*) {}
static int __cdecl Format(char* dst,std::size_t n,const char* fmt,va_list args) {
    return _vsnprintf(dst,n,fmt,args);
}
[[noreturn]] static int __stdcall NoFile(const char*,void*) { std::abort(); }
[[noreturn]] static int __cdecl NoOpen(const char*,const char*) { std::abort(); }
static void __cdecl Once(void*,void*) {}
static stats32::Text* __thiscall Resolve(void*,stats32::Text* out,const char* name,U flag) {
    Require(!flag);
    stats32::Init(*out,ResolvePath(name).c_str());
    return out;
}
static U State(U wrapper) { return Word(wrapper+0x1c); }

static void Run(const std::string& code) {
    U L=State(attached);
    if (!script32::Run(L,code.c_str(),"@freshgame")) return;
    std::fprintf(stderr,"session: %s\n",reinterpret_cast<char*>(Call(0x41b060,{},{L,U(-1)})));
    std::abort();
}
static int __cdecl IgnoreExit(void*) { return 0; }
static U __cdecl Load(const char* path,U environment) {
    Require(attached && !environment);
    Run(request->Script(path));
    return 1;
}
static void __thiscall TerrainTypes(U wrapper,U) { Require(wrapper==attached); }
static void Encode(World& w,U text,const std::string& name) {
    U obj[5]{};
    blueprint32::Get(P(w.vm.wrapper),obj,name.c_str());
    Require(Call(0x509eb0,{},{text,P(obj)})==text);
    blueprint32::Release(obj);
}

static void Trace() {
    U vm=State(attached);
    Call(0x46f8c0,{},{vm,P("result")});
    Name(reinterpret_cast<char*>(Call(0x41b060,{},{vm,U(-1)})));
    Call(0x426690,{},{vm,1});
}
template<class Play>
static void RunGame(World& w,const Request& d,U rules,U fileInfo,bool player,Play play,
                    U initialProps=0,void (*retired)(U,const Request&)=nullptr) {
    request=&d;
    U previous=Word(0x18ca488),previousIO=Word(0x1527ca0);
    U vm[6]{},vt=P(vm),disk[24]{};
    mapbdf::Reader input;
    vm[3]=P(reinterpret_cast<void*>(Resolve));
    vm[5]=fileInfo;
    disk[0x58/4]=P(&vt);
    Word(0x18ca488)=P(disk);
    Word(0x1527ca0)=Word(P(&input));

    U map=Call(0xefe00e,{},{0x1578});
    Require(map && Call(0x626fb0,{0,0,0,0,d.map.h},{map,d.map.w})==map);
    U field=Word(map);
    Require(field && Word(field+4)==d.map.w+1 && Word(field+8)==d.map.h+1);
    Require(d.map.heights.size()==(d.map.w+1)*(d.map.h+1));
    std::memcpy(reinterpret_cast<void*>(Word(field)),d.map.heights.data(),2*d.map.heights.size());
    if (d.map.hasWater) {
        Word(map+0x1534)=1;
        Word(map+0x1538)=mapcosts::Bits(d.map.elevation);
    }
    stats32::Init(*reinterpret_cast<stats32::Text*>(map+0x154c),mapcosts::source);
    U methods[]={0,0x5e4b30,0x5e4b20};
    U launch[0xb4/4]{P(methods),rules,map},p=P(launch),teams[4][7]{};
    Word(p+0x9c)=initialProps;
    skipProps=!initialProps;
    Word(p+0x68)=d.focusArmy;
    Word(p+0x8c)=Word(p+0x94)=255;Word(p+0x90)=1;
    stats32::Init(*reinterpret_cast<stats32::Text*>(p+0x6c),"en");
    blueprint32::Run(w.vm,d.Setup());
    Launch armies[]{Launch(d.mask),Launch(d.mask+1),Launch(d.mask+2),Launch(d.mask+3)};
    Word(p+0x48)=P(armies);Word(p+0x4c)=P(armies+d.count);Word(p+0x50)=P(armies+4);
    Word(p+0xa4)=P(teams);Word(p+0xa8)=P(teams+d.count);Word(p+0xac)=P(teams+4);
    Word(p+0xb0)=d.seed;
    Encode(w,p+0x28,"ScenarioInfo");
    for (U i=0;i<d.count;++i) Encode(w,P(teams[i]),"setup"+std::to_string(i));

    U playerInfo[9]{};
    if (player) {
        stats32::Init(*reinterpret_cast<stats32::Text*>(playerInfo+1),"host");
        Word(p+0x58)=P(playerInfo);
        Word(p+0x5c)=Word(p+0x60)=P(playerInfo+9);
    }
    U s=Call(0x873980,{0,0,0,0,0,P(&p)});
    Require(s && Word(0x18ca52c)==s && !launch[2] && Word(s+0x8d0)==map && attached);
    Require(Word(Word(State(attached))+0x22c)==s);
    Run(Check());
    play(s,d);
    Run("assert(finalized==1 and kept)");
    Call(0x878010,{},{s});
    if (retired) retired(s,d);
    Trace();
    Call(0x878260,{},{s});
    Call(0xbbc8a0,{},{s});
    Word(0x18ca52c)=0;
    if (rules==P(&w.rules)) Require(!attached);
    attached=0;
    for (U i=0;i<d.count;++i) Call(0x4034a0,{0,P(teams[i])});
    if (player) Call(0x4034a0,{0,P(playerInfo+1)});
    Word(0x18ca488)=previous;Word(0x1527ca0)=previousIO;
    Call(0x4034a0,{0,p+0x28});Call(0x4034a0,{0,p+0x6c});
    std::putchar('\n');
}

static void StartServices(bool loadTerrain=false) {
    HookJump(0xefdfec,reinterpret_cast<void*>(IgnoreExit));
    for (U fn:{0x106c5c0,0x106c640,0x106c6c0,0x106c740,0x106c7c0,0x106c840,
               0x106c8c0,0x106c940,0x106c9c0,0x107fd00,0x107dea0}) Call(fn);
    navwave::Setup();
    SetImport(0x10c5464,reinterpret_cast<void*>(Counter));
    SetImport(0x10c5468,reinterpret_cast<void*>(Frequency));
    SetImport(0x10c54ac,reinterpret_cast<void*>(NoFile));
    SetImport(0x10c54a8,reinterpret_cast<void*>(NoFile));
    HookJump(0xf0124c,reinterpret_cast<void*>(NoOpen));
    HookJump(0x47b920,reinterpret_cast<void*>(Once));
    HookJump(0x503090,reinterpret_cast<void*>(Load));
    if (!loadTerrain) HookJump(0x627840,reinterpret_cast<void*>(TerrainTypes));
    HookJump(0x41f790,reinterpret_cast<void*>(Arg));
    HookJump(0x4062e0,reinterpret_cast<void*>(Scope));
    HookJump(0x406340,reinterpret_cast<void*>(End));
    HookJump(0xf21edc,reinterpret_cast<void*>(Format));
}
static void FinishServices() {
    for (U fn:{0x10aff00,0x10b1c50,0x10a4e30,0x10a4dc0,0x10a4d50,0x10a4ce0,
               0x10a4c70,0x10a4c00,0x10a4b90,0x10a4b20,0x10a4ab0}) Call(fn);
}
} // namespace freshgame
