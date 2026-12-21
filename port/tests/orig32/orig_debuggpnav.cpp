#include "army_console.h"
#include "blueprint_types.h"
#include "classic_locale.h"
#include "debug_draw.h"
#include "frustum.h"
#include "height_map.h"
#include "navigation_agent.h"
#include "../debuggpnav_fixture.h"

namespace debuggpnav {
using bvser32::Word;
using nav32::Write;
using nav32::Read;
using nav32::Byte;
struct Camera {
    U pad[0x360/4]{};
    planes32::Frustum world;
    float lod=1;
    gpg::Vector4 width{},scaled{};
};
static_assert(offsetof(Camera,scaled)==0x534);
U Pack(Cell p) { return U(std::uint16_t(p.x))|(U(p.z)<<16); }
struct Original {
    static inline U type;
    U sim[0xb60/4]{},session[0x520/4]{},map[0x1540/4]{};
    U s=P(sim),manager=0,paths=0,groups[2]{},agents[2]{},route=0,state=0;
    U unit[0x85c/4]{},bp[12]{},queue[8]{},table[9]{},nav[2]{},navTable[16]{};
    armyconsole32::Slots slots{s};
    terrain32::Map heights{8,8};
    Camera camera;
    nav32::Grid field;
    U oldCosts=0;
    static U __thiscall Status(U*) { return 2; }
    static U __thiscall Blueprint(U* self) { return self[1]; }
    static void Init() {
        bvser32::Redirect();
        for (U f:{0xb5edb0,0xb5ec70,0x1077050,0x1077070,0x1076f90,0x1076fc0}) Call(f);
        U t=type=bptest::Describe(0x154c230,12);
        Check(Call(0x72ce10)==t);
        bptest::CheckObject(t,bvser32::Lookup(0x154c1bc));
        bptest::Constructors(t);
        U ref[2]{},obj[3]{};
        Check(Call(0x72fcd0,{},{P(ref),0})==P(ref) && !ref[0] && ref[1]==t);
        Call(0x72fcb0,{},{0});
        Call(0x72fcd0,{},{P(ref),P(obj)});
        Check(obj[1]==P(obj+1) && obj[2]==P(obj+1));
        for (U value:{P(obj),0u}) {
            ref[0]=ref[1]=~0u;
            Check(Call(0x730320,{value,0,0,0,P(ref)})==P(ref) && ref[0]==value && ref[1]==t);
        }
        Call(0x72fd20,{},{P(obj)});
        Check(obj[0]==0x131f4a4 && obj[1]==P(obj+1) && obj[2]==P(obj+1));
        auto label=reinterpret_cast<const char*>(Call(0x733520,{t}));
        auto help=reinterpret_cast<const char*>(Call(0x733540,{t}));
        std::printf("%s|%s\n",label,help);
    }
    explicit Original(const Case& c) : field(8,8,c.costs) {
        Write(0x1520584,Bits(1.5f));
        Write(0x1520588,Bits(1));
        Call(0xb428a0,{0,0,0,0,P(&manager)});
        Call(0xb4dae0,{0,0,0,0,P(&paths)});
        Word(s+0x930)=P(&manager);
        Word(s+0x92c)=P(&paths);
        Word(s+0x8d0)=P(map);
        Word(s+0xb20)=P(&camera);
        Word(0x18ca52c)=s;
        Word(0x18ca63c)=P(session);
        std::memcpy(session+0x510/4,&c.cursor,sizeof(Vec));
        c.Terrain(heights);
        camera.scaled={0,0,0,c.depth};
        camera.world.Rebuild();
        map[0]=P(&heights);
        map[0x1534/4]=1;
        map[0x1538/4]=Bits(c.water);
        U vars[]{0x18d697c,0x18dbf90,0x18dbfcc,0x18dc008,0x18dc044,0x18dc080,0x18dc0bc};
        for (U i=0;i<7;++i) {
            slots[i]=c.enabled[i];
            Word(vars[i]+12)=i;
        }
        Word(0x18def0c+12)=7;
        if (c.showUnit) {
            table[8]=P(reinterpret_cast<void*>(Blueprint));
            unit[0]=P(table);
            unit[1]=P(bp);
            stats32::Init(*reinterpret_cast<stats32::Text*>(bp+2),"navunit");
            unit[0x1ac/4]=s;
            unit[0x75c/4]=P(queue);
            navTable[15]=P(reinterpret_cast<void*>(Status));
            nav[0]=P(navTable);
            unit[0x858/4]=P(nav);
            Word(s+0xb58)=P(unit)+8;
        }

        Call(0xb4dbb0,{8,8},{P(&paths),0});
        float goal[]{2.3f,4.75f};
        U h=Call(0xb4d880,{},{paths,P(&paths),0,P(goal),0,0});
        route=Read(h);
        state=Read(Read(Read(route)));
        field.owner[2]=P(c.arrows);
        oldCosts=Read(state+0x60);
        Write(state+0x60,P(field.owner));
        Write(state+0x68,c.flow ? P(field.owner):0);
        Write(state+0x6c,c.published ? P(field.owner):0);
        Write(state+1,Pack(c.requested));
        Write(state+5,Pack(c.goal));
        Byte(state+0x18)=c.n%3==1 ? 0x41:0;
        Byte(state+0x1d)=B(c.n%4);
        Write(state+0x24,c.n*3+1);
        Write(state+0x2c,c.n+8);
        for (U i=0;i<c.Starts();++i) {
            U out[2]{},entry[]{12-i,0x20004+i*0x10001,i%2==0 ? 0xffffu:68u};
            Call(0xb4ec50,{state+0x44},{P(out),P(entry),P(entry+1)});
        }
        float dir[]{0,1};
        for (U i=0;i<2;++i) {
            Call(0xb429d0,{P(&manager),0,0,0,P(groups+i)});
            U g=Read(groups[i]);
            Write(g+0x14,Bits(1.5f+i));Write(g+0x18,Bits(2.25f+i));
            Write(g+0x1c,i || !c.PrevCell() ? 0x20003:~0u);
            Write(g+0x20,c.HasGroupCell() ? 0x40001:~0u);
            Write(g+0x24,Bits(3.f+i));Write(g+0x28,Bits(5.f+i));
            Write(g+0x34,Bits(c.heading));
            Write(g+0x3c,c.hasGoal ? Pack(c.goal):~0u);
            Byte(g+0x4c)=c.placement;
            U a=agents[i]=Call(0xb42950,{P(&manager)},{Bits(c.position.x+i),Bits(c.position.z),P(dir)});
            Write(Read(a+8),Bits(c.Radius(i)));
            if (i || c.grouped) {
                Call(0xb37ac0,{0,0,0,0,a},{P(groups)});
                U slot=Read(Read(groups[0])+0x84)+Read(a+0x48)*64;
                Write(slot+0x14,Bits(i ? 1.f:-1.f));
                Write(slot+0x1c,Bits(2.3f+i));Write(slot+0x20,Bits(1.2f+i));
                Write(slot+0x24,Bits(-4.7f+i));Write(slot+0x28,Bits(6.5f+i));
                Write(slot+0x2c,Bits(.75f+i));
                Byte(slot+0x35)=B((i+c.n)%3!=0);
            }
            if (c.HasGrid()) Call(0xb429a0,{P(&manager),0,0,0,a},{0});
        }
        U a=agents[0],g=Read(groups[0]);
        Write(g+4,c.leader ? a:0);
        Write(g+12,c.hasGroupPath ? route:0);
        Byte(g+0x76)=c.Slots();
        Write(manager+0x60,c.selected ? a:0);
        Byte(Read(a+8)+0x35)=c.tag;
        Write(Read(a+8)+0x10,Bits(c.maxSpeed));
        Write(a+0x3c,Bits(c.speed));
        Byte(a+0x40)=c.ignore;
        Byte(a+0x54)=c.flags;
        Write(a+0x2c,Bits(.33f));Write(a+0x30,Bits(-.47f));
        Write(a+0x58,Bits(.56f));Write(a+0x5c,Bits(.92f));
        Write(a+0x68,c.hasGoal ? Pack(c.goal):~0u);
        Write(a+0x70,Bits(c.distance));
        Write(a+0xac,c.hasCost ? P(field.owner):0);
        if (c.hasAgentPath) Write(a+0x78+4*(c.n%2),route);
        unit[0x768/4]=a;
    }
    ~Original() {
        Word(0x18ca52c)=Word(0x18ca63c)=0;
        if (Word(s+0xb58)) Call(0x4034a0,{0,P(bp+2)});
        armyconsole32::FreeCanvas(s);
        Write(manager+0x60,0);
        Write(Read(groups[0])+4,0);
        Write(Read(groups[0])+12,0);
        Write(agents[0]+0x78,0);Write(agents[0]+0x7c,0);Write(agents[0]+0xac,0);
        Write(state+0x60,oldCosts);Write(state+0x68,0);Write(state+0x6c,0);
        Write(state+0x2c,0);
        for (U group:groups) {
            Call(0xb41c20,{0,0,0,0,0,Read(Read(group))},{manager});
            Call(0xbbc8a0,{},{group});
        }
        Call(0xb42900,{0,0,0,0,0,P(&manager)});
        Call(0xb4db50,{0,0,0,0,0,P(&paths)});
    }
    void Draw() {
        U ref[2]{};
        Call(0x72fc60,{},{P(ref)});
        Call(bvser32::Slot(ref[0],3),{0,ref[0]},{s});
        Call(0x72fcb0,{},{ref[0]});
        auto* q=reinterpret_cast<debugdraw::Queue*>(Word(s+0x9bc));
        Check(q && Word(Word(s+0x9c0)+4)==1);
        for (auto* p=q->screen.begin;p!=q->screen.end;++p)
            Label(p->origin,p->text.c_str(),p->height,p->color);
        for (auto* p=q->labels.begin;p!=q->labels.end;++p)
            Label(p->origin,p->text.c_str(),p->height,p->color);
        Trace(q->lines.begin,q->lines.begin ? U(q->lines.end-q->lines.begin):0,
              q->quads.begin,q->quads.begin ? U(q->quads.end-q->quads.begin):0);
        Call(0x457e00,{0,0,0,0,P(q)});
    }
    static void Finish() {
        U item[0xa8/4]{};
        Call(0x72c2e0,{0,0,P(item)});
        item[0]=Word(type);
        Check(Call(0x72cf40,{0,P(item)},{0})==P(item) && item[0]==0x131f4a4);
        U head=Call(0x733560);
        Check(Word(head)==type+0x68 && Word(head+4)==type+0x68);
        Call(0x10ab890);
        Check(Word(head)==head && Word(head+4)==head);
        Call(0x10ab990);Call(0x10ab930);
    }
};
} // namespace debuggpnav
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return debuggpnav::Run<debuggpnav::Original>(argc,argv);
}
