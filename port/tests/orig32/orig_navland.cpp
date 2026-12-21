#include "navcontrol.h"
#include "nav_route.h"
#include "../navland_fixture.h"

namespace navland {
using namespace nav32;
U responseHandle=0;
U __fastcall Request(U type,U,U point,U cell,U amount) {
    Log(0xb4dcd0);Log(type&255);Log(cell);Log(Read(point));Log(Read(point+4));Log(amount);
    return P(&responseHandle);
}
extern "C" void __cdecl Layer(U i) { Log(0xb41a00);Log(i); }
static __attribute__((naked)) void SwitchLayer() {
    asm volatile("pushl %eax\n\tcall _Layer\n\taddl $4,%esp\n\tret $4");
}
struct Driver : Original {
    Grid costs,regions;
    DirectionGrid dirs;
    Route r;
    U path=P(r.path),ref=P(r.owner),handles[12]{},database[5]{},manager=P(database);
    U planner=1;
    Driver(OriginalEngine& e,const Data& d):Original(e,d),costs(dim,dim,d.costs),
        regions(dim,dim,d.regions),dirs(dim,dim,d.dirs,0) {
        auto* personality=d.Personality();
        auto size=std::strlen(personality);
        auto base=P(e.army)+0x178;
        if (size>=16) Word(base)=P(personality);
        else std::memcpy(reinterpret_cast<void*>(base),personality,size+1);
        Word(base+16)=size;Word(base+20)=size>=16 ? 31:15;
        for (U i=0;i<6;++i) { handles[i]=P(regions.owner);handles[i+6]=P(costs.owner); }
        database[1]=P(handles);database[2]=database[3]=P(handles+6);database[4]=P(handles+12);
        Word(e.s+0x92c)=P(&manager);Word(e.s+0x930)=P(&planner);
        Word(0x18ca514)=5;Byte(0x18ca50d)=1;
        Word(u+0x358)=d.movement;Word(u+0x35c)=d.type;
        command[0x98/4]=d.command;
        Word(n+0x7c)=d.lastMovement;
        Set(0,d.id);Set(0x19,d.agentCell);
        if (d.local) Set(0xc2,1);
        Byte(desc+0x35)=d.requestType;
        if (d.hasGrid) Set(0xb0,P(regions.owner));
        if (d.first) Set(0x78,ref);
        if (d.second) Set(0x7c,ref);
        Flag(0x40)=d.alt;Flag(0x21)=d.mu;
        group[0x88/4]=P(slots+1);group[0x3c/4]=d.oldCell ? Word(n+0x78):~0u;
        Byte(g+8)=d.requestType;
        if (d.groupRoute) group[3]=ref;
        r.owner[2]=100;
        Byte(path)=d.requestType;Byte(path+9)=1;Byte(path+0x18)=4|(d.apply ? 0x40:0);
        Write(path+1,0x80002);Write(path+5,0x80002);Write(path+12,Bits(2.25f));Write(path+16,Bits(8.5f));
        if (d.hasGrid) Write(path+0x5c,P(regions.owner));
        Write(path+0x60,P(costs.owner));Write(path+0x64,P(costs.owner));
        Write(path+0x68,P(dirs.owner));if (d.direct) Write(path+0x6c,P(dirs.owner));
        if (d.first || d.second) r.Add(d.id,d.agentCell);
        responseHandle=d.response?ref:0;
    }
    void Start(OriginalEngine& e,const Data& d) {
        Log(Call(0x80e440,{0,P(e.army)})&255);Log(Call(0x798dd0,{u}));
        float xz[]{d.point.x,d.point.z};
        U changed=0;
        Log(Call(0x660c20,{P(&changed),P(xz)},{n,U(d.force)})&255);Log(changed);Raw(xz,2);
    }
    void Issue(const Data& d) {
        float xz[]{d.point.x,d.point.z};
        switch(d.op) {
        case 0:case 1:case 2:Log(Invoke(8,{P(xz),U(d.force)}));break;
        case 3:case 4:Log(Invoke(12,{P(&d.point),U(d.force)}));break;
        case 5:case 6:Log(Invoke(16,{P(area),U(d.force)}));break;
        case 7:case 8:Log(Invoke(20,{P(&d.point)}));break;
        case 9:Invoke(24,{tgt});break;
        case 10:Invoke(24,{0});break;
        case 11:Word(u+0x768)=0;break;
        default:break;
        }
    }
    void TickNavigator() { Log(Call(0x6612b0,{0,n+12})); }
    void Show() {
        Snapshot();Log(Word(n+0x78));Log(Word(n+0x7c));
        Log(Get(0x19));Log(Flag(0xa0));Log(Get(0x78)==ref);Log(Get(0x7c)==ref);
        Log(group[3]==ref);Log(group[0x3c/4]);Log(r.Size());
        Log(Read(path+1));Log(Read(path+5));Log(Byte(path+0x18));
    }
};
} // namespace navland
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    navcontrol::Prepare();
    HookJump(0xb4dcd0,reinterpret_cast<void*>(&navland::Request));
    HookJump(0xb41a00,reinterpret_cast<void*>(navland::SwitchLayer));
    HookJump(0xf05a6b,reinterpret_cast<void*>(&_stricmp));
    return navland::Run<navcontrol::OriginalEngine,navland::Driver>(argc,argv);
}
