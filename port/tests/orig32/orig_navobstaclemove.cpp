#include "nav_route.h"
#include "path_obstacles.h"
#include "../navobstaclemove_fixture.h"

namespace navobstaclemove {
using namespace nav32;
struct Original {
    U manager=0,groups=0,agents[Trial::agents]{},handles[Trial::routes]{},paths[Trial::routes]{};
    DirectionGrid dirs;
    explicit Original(const Trial& d)
      : dirs(d.published==2?1:width,height,d.cost,0) {
        Call(0xb4dae0,{0,0,0,0,P(&manager)});
        Call(0xb428a0,{0,0,0,0,P(&groups)});
        U grid=Read(Call(0xb4dbb0,{height,width},{P(&manager),0}));
        std::memcpy(reinterpret_cast<void*>(Read(Read(grid)+12)),d.cost,sizeof(d.cost));
        for (U j=0;j<Trial::routes;++j) {
            float goal[]{float(d.goals[j].x),float(d.goals[j].z)};
            auto h=Call(0xb4d880,{},{manager,P(&manager),0,P(goal),Bits(3.5f+j),j+1});
            handles[j]=Read(h);
            auto r=paths[j]=Read(Read(Read(handles[j])));
            Byte(r+0x18)=d.flags[j];
            Byte(r+0x1d)=B((d.seed>>j)%3);
            Write(r+0x20,d.seed+j);Write(r+0x24,d.seed-j);
            Write(r+0x3c,Pack(d.low));Write(r+0x40,Pack(d.high));
        }
        if (d.published) Write(paths[1]+0x6c,P(dirs.owner));
        for (U j=0;j<Trial::agents;++j) {
            float dir[]{1,0};
            auto a=agents[j]=Call(0xb42950,{P(&groups)},
                {Bits(float(d.points[j].x)),Bits(float(d.points[j].z)),P(dir)});
            Call(0xb429a0,{P(&groups),0,0,0,a},{j%3});
            Write(a+0xac,grid);Write(grid+4,Read(grid+4)+1);
            Byte(a+0x18)=0;
            if (d.handles&(1u<<j)) {
                U k=j%2?2:0,off=(d.slotMask&(1u<<j))?0x78:0x7c;
                Write(a+off,handles[k]);Write(handles[k]+4,Read(handles[k]+4)+1);
                Call(0xb4ad90,{paths[k]},{Read(a),Pack(d.sources[j]),0});
            }
        }
    }
    ~Original() {
        Write(paths[1]+0x6c,0);
        Call(0xb42900,{0,0,0,0,0,P(&groups)});
        Call(0xb4db50,{0,0,0,0,0,P(&manager)});
    }
    void Stamp(const Trial& d) {
        Out(Call(0xb4bef0,{},{manager,Pack(d.low),d.dx,d.dz,
            d.stamp.empty()?0:P(d.stamp.data()),d.group?P(&groups):0})&255);
    }
    static void Entries(U r) {
        auto begin=Read(r+0x70),end=Read(r+0x74);
        Out((end-begin)/4);Out(begin?(Read(begin-4)-begin)/4:0);
        for (U p=begin;p<end;p+=4) Out(Read(p));
    }
    void Output() {
        for (U a:agents) {
            Out(Read(a));Out(Byte(a+0x18)&3);
            for (U off:{0x0c,0x10,0x19,0x1d,0x28}) Out(Read(a+off));
            Out(Read(a+0x78)!=0);Out(Read(a+0x7c)!=0);
        }
        for (U j=0;j<Trial::routes;++j) {
            auto h=Read(handles[j]),r=paths[j];
            Out(Byte(r+0x18));Out(Call(0xb4a710,{r})&255);
            for (U off:{1,5,12,16,0x34,0x38}) Out(Read(r+off));
            Out(Call(0xb4e800,{h})&255);
            Out(Call(0xb4e810,{h}));Out(Call(0xb4e820,{h}));Out(CallSSE(0xb4e830,{h}));
            U cell=0;
            Call(0xb4e840,{P(&cell),h});Out(cell);
            Call(0xb4e850,{P(&cell),h});Out(cell);
            for (U a:agents) {
                Call(0xb4b560,{P(&cell),0,0,0,r,Read(a)});
                Out(cell);
            }
            Entries(r);
        }
    }
    void Grow(const Trial& d) {
        auto h=Read(handles[1]),r=paths[1];
        for (U j=0;j<1+d.seed%53;++j) {
            U v=Pack(d.points[j%Trial::agents]);
            if (j%3==0) Call(0xb4e860,{0,0,h},{v});
            if (j%3==1) Call(0xb4a730,{},{r,v});
            if (j%3==2) Call(0xb4ee80,{r+0x70},{P(&v)});
        }
        Entries(r);
    }
};
} // namespace navobstaclemove

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    nav32::Redirect();pathstamp32::Prepare();
    HookJump(0xbbb800,reinterpret_cast<void*>(std::realloc));
    return navobstaclemove::Run<navobstaclemove::Original>(argc,argv);
}
