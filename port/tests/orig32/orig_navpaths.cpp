#include "navigation_agent.h"
#include "path_obstacles.h"
#include "../navpaths_fixture.h"

namespace navpaths {
using namespace nav32;
struct Original {
    U manager=0,kept[6]{},n=0;
    Original() { Call(0xb4dae0,{0,0,0,0,P(&manager)}); }
    ~Original() {
        for (U i=0;i<n;++i) Call(0x6646a0,{0,0,0,0,0,kept[i]});
        Call(0xb4db50,{0,0,0,0,0,P(&manager)});
    }
    static U GridBytes(U h) { return Read(Read(Read(h))+12); }
    void ReleaseGrids(U w,U h) {
        pathstamp32::Layer costs{},regions{};
        Call(0xb4a5b0,{0,0,0,0,0,h},{P(&costs),w,0});
        Call(0xb4a650,{0,0,0,0,0,h},{P(&regions),w,0});
        for (auto* grid:{&costs,&regions}) {
            Out(grid->width);Out(grid->height);Out(grid->data!=nullptr);
        }
        for (int i=0;i<2;++i) {
            for (auto* grid:{&costs,&regions}) {
                Call(0x794e10,{0,0,0,0,P(grid)});
                Out(grid->data!=nullptr);
                if (grid->width || grid->height || grid->unused!=w*h || grid->origin) std::abort();
            }
        }
    }
    void Setup(const Case& d) {
        ReleaseGrids(3+d.seed%31,3+d.seed%27);
        U bytes=0;
        for (auto type:{0u,1u}) {
            bytes=GridBytes(Call(0xb4dbb0,{height,width},{P(&manager),type}));
            std::memcpy(reinterpret_cast<void*>(bytes),d.costs,sizeof(d.costs));
            if (d.region) {
                auto regions=GridBytes(Call(0xb4dc70,{height,width},{P(&manager),type}));
                std::memcpy(reinterpret_cast<void*>(regions),d.regions,sizeof(d.regions));
            }
        }
        Out(GridBytes(Call(0xb4dbb0,{8,5},{P(&manager),1}))==bytes);
        Out((Read(manager+16)-Read(manager+12))/4);Out((Read(manager+8)-Read(manager+4))/4);
    }
    void RequestRoute(const Request& r,bool explicitId,bool hold) {
        float goal[]{r.x,r.z};
        U h=explicitId?Call(0xb4d880,{},{manager,P(&manager),r.type,P(goal),Bits(r.delay),r.id}):
            Call(0xb4dcd0,{P(&manager),r.type},{P(goal),Pack(r.start),Bits(r.delay)});
        U owner=Read(h);
        Out(owner!=0);
        if (hold && owner) {
            Write(owner+4,Read(owner+4)+1);
            kept[n++]=owner;
        }
    }
    void Sweep(U tick) { Call(0xb4d9c0,{},{manager,tick}); }
    void Dump() {
        auto table=Read(manager+0x30);
        for (U i=Read(table+4);i;i=Read(table+12*i+4)) {
            auto h=Read(Read(table+12*i)),r=Read(Read(h));
            Out(i);Out(Read(h+4));Out(Byte(r));
            Out(Read(r+1));Out(Read(r+5));Out(Byte(r+9));Out(Read(r+12));Out(Read(r+16));
            Out(Byte(r+0x18));Out(Byte(r+0x28));Out(Read(r+0x34));Out(Read(r+0x38));
            Out(Read(r+0x5c)!=0);Out(Read(r+0x60)==Read(r+0x64));Out(Read(r+0x78)==P(&manager));
        }
        Out(0);
    }
    void Block(Cell p) {
        U keys[]{Pack({1,2}),Pack({6,7})};
        Out(Call(0xb4bef0,{},{manager,keys[1],3,3,0,0})&255);
        U table=Read(manager+0x30),slot=table+12*Read(table+8);
        U r=Read(Read(Read(Read(slot))));
        Write(r+0x70,P(keys));Write(r+0x74,P(keys+2));Byte(r+0x18)&=~0x40;
        Call(0xb4e210,{},{r,Pack(p)});
        Out(Byte(r+0x18));Out((Read(r+0x74)-P(keys))/4);
        Write(r+0x70,0);Write(r+0x74,0);
    }
    void Clear() {
        Call(0xb4dba0,{P(&manager)});
        for (U i=0;i<n;++i) {
            auto r=Read(Read(Read(kept[i])));
            Out(Read(r+0x78)==0);
            Out(Byte(GridBytes(r+0x64)+width*2+2));
        }
    }
};
} // namespace navpaths
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    nav32::Redirect();pathstamp32::Prepare();
    HookJump(0xbbb800,reinterpret_cast<void*>(std::realloc));
    return navpaths::Run<navpaths::Original>(argc,argv);
}
