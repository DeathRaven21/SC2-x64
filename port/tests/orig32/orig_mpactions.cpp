#include "frontend_scene.h"
#include "gsm_game.h"
#include "../mpactions_fixture.h"

namespace mpactions {
using frontend32::Word;
using frontend32::Byte;
using frontend32::Control;
constexpr U handlers[]{0xcabeb0,0xcabf30,0xcabf90,0xcac020,0xcac090,0xcac190,0xcac2c0,0xcac110};
static void __stdcall Close(U visible) { Activate(visible); }
static void __thiscall RequestExit(U,U reason,U immediate) { Request(int(reason),immediate); }
static void __thiscall Save(U self,U visible) { Check(self==0x18f7344);Replay(int(Word(self+4)),visible); }
static void __cdecl Summary() { Draw(0); }
static void __cdecl UnitsPage() { Draw(1); }
static void __cdecl ResourcesPage() { Draw(2); }
static void __cdecl ResearchPage() { Draw(3); }
static void __stdcall Profile(std::uint64_t id) { Show(id); }
static U __fastcall Event(U,U,U*) { return 0; }
static void __stdcall Texture(U) {}
static U __thiscall Snapshot(U,U game) {
    Read();
    for (int j=0;j<8;++j) {
        U slot=Slot(j);
        if (!Found(slot)) continue;
        gsmgame::PlayerPair entry{U(j/2),{}};
        U data=P(&entry.data);
        Word(data)=U(Id(slot));
        Word(data+4)=U(Id(slot)>>32);
        Word(data+0x10)=slot;
        Byte(data+0x2a)=Remote(slot);
        U result[2]{};
        Check(Call(0xadd560,{game+0x18,0,0,0,P(result)},{P(&entry)})==P(result));
    }
    return 1;
}
static void Prepare() {
    frontend32::Prepare();
    HookJump(0xca5f60,reinterpret_cast<void*>(Close));
    HookJump(0xaf0080,reinterpret_cast<void*>(RequestExit));
    HookJump(0xc89e70,reinterpret_cast<void*>(Save));
    HookJump(0xa89bf0,reinterpret_cast<void*>(Pause));
    HookJump(0xcab970,reinterpret_cast<void*>(Chat));
    HookJump(0xcaa130,reinterpret_cast<void*>(Summary));
    HookJump(0xcab250,reinterpret_cast<void*>(UnitsPage));
    HookJump(0xcab2d0,reinterpret_cast<void*>(ResourcesPage));
    HookJump(0xcab350,reinterpret_cast<void*>(ResearchPage));
    HookJump(0xca9cf0,reinterpret_cast<void*>(Page));
    HookJump(0xad82d0,reinterpret_cast<void*>(Snapshot));
    HookJump(0xb03e80,reinterpret_cast<void*>(Profile));
    HookJump(0xb11c10,reinterpret_cast<void*>(Event));
    HookJump(0xb11cf0,reinterpret_cast<void*>(Event));
    HookJump(0xb1f380,reinterpret_cast<void*>(Texture));
}
struct Original {
    frontend32::Scene scene;
    Control group,players,tab[4],row[4],mark[4],prompt,source;
    U defs[10][39]{},buttons[4]{},children[4]{},world[0x568/4]{};
    U data[8][0x94/4]{},rows[8]{};
    Original() {
        scene.Reset(true,true);
        group.Init("rg_navbtns");
        scene.Add(group);
        Word(0x18f77bc)=scene.Address();
        Byte(0x18f77c4)=Open();
        Byte(0x18f253c)=0;
        Word(0x18f7348)=1;
        Word(0x18ca63c)=HasWorld()?P(world):0;
        world[0x564/4]=P(world);
        Byte(P(world)+0x4be)=Paused();
        for (U field:{0x18f7814,0x18f7818,0x18f781c,0x18f7820,0x18f7824}) Word(field)=0;
        Word(0x18f7820)=i%4;
        for (int j=0;j<8;++j) {
            data[j][0]=Slot(j);
            rows[j]=P(data[j]);
        }
        for (int j=0;j<3;++j) data[0][(0x78+j*12)/4]=CountFor(j);
        Word(0x18f77b0)=Word(0x18f7790)=P(rows);
        Word(0x18f77a0)=P(rows+4);
        Word(0x18f7794)=P(rows+Rows());
        Word(0x18f77a4)=P(rows+4+Rows());
        Word(0x18f78e0)=prompt.Address();
        group.data[21]=5;
        group.data[0x28/4]=P(buttons);
        group.data[0x2c/4]=P(buttons+4);
        group.data[0x80/4]=~0u;
        group.data[0x48/4]=group.data[0x7c/4]=P(defs[4]);
        players.data[10]=players.data[11]=P(children);
        players.data[12]=P(children+4);
        source.data[0x48/4]=P(defs[9]);
        Call(0xc81b00,{},{0x18f78d4});
        for (U j=0;j<4;++j) {
            auto& e=tab[j];
            buttons[j]=Word(0x18f7828+4*j)=e.Address();
            e.data[21]=9;
            e.data[0x40/4]=group.Address();
            e.data[0x48/4]=e.data[0x7c/4]=P(defs[j]);
            defs[j][23]=j;
            for (U k=0;k<8;++k) defs[j][28+k]=0x100+k;
            e.Flag(0x95)=Toggle(j);
            e.Flag(0x9d)=1;
            auto& r=row[j];
            Word(0x18f7848+4*j)=r.Address();
            r.data[21]=14;
            r.data[0x48/4]=P(defs[5+j]);
            defs[5+j][23]=j+1;
            r.data[2]=0;r.data[3]=100;r.data[4]=j*25;r.data[5]=j*25+20;
            r.Flag(0x78)=1;
            Call(0xb121f0,{0,0,0,0,0,r.Address()},{players.Address()});
            Word(0x18f7838+4*j)=mark[j].Address();
            mark[j].Flag(0x78)=Mark(j);
            Byte(Call(0xc81b60,{0x18f78d4,P(&j)}))=Present(j);
        }
    }
    ~Original() {
        Call(0xc6db00,{},{0x18f78d4});
        Word(0x18f77bc)=Word(0x18ca63c)=0;
    }
    void Send(const Input& e) {
        U event[20]{};
        event[0]=e.type;event[6]=e.key;event[10]=e.axis;event[14]=e.button;
        event[11]=(U(e.x)&65535u)|(U(e.y)<<16);
        event[12]=(U(e.sampleX)&65535u)|(U(e.sampleY)<<16);
        defs[9][23]=U(e.source);
        auto& from=e.action==3?tab[e.source]:source;
        Check(frontend32::Dispatch(handlers[e.action],from,event,"summary input test with heap string"));
    }
    void Dump() {
        U flags=prompt.Flag(0x78);
        for (int j=0;j<4;++j) flags|=(U(tab[j].Flag(0x95))<<j | U(mark[j].Flag(0x78))<<(j+4))<<1;
        Status(Word(0x18f7824),int(Word(0x18f7814)),int(Word(0x18f7818)),int(Word(0x18f781c)),
               Word(0x18f7820),Byte(0x18f253c),flags,int(group.data[0x80/4]));
    }
};
} // namespace mpactions
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    mpactions::Prepare();
    return mpactions::Run<mpactions::Original>(argc,argv);
}
