#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace hudtop {
using U=std::uint32_t;
enum Item { Cap,Backdrop,Info,Selection,Idle,Objective,Paused,Tracking,Voice,Map,Large,Small,Count };
constexpr const char* names[]{"label_unitcap_val","info_bg","label_info","g_unitselection",
    "i_idle","i_objective","paused_bg","tracking_bg","voicechat_bg","map_image","bg_maximized","bg_minimized"};
constexpr const char* actions[]{"HudOpenMenu","HudOpenResearch","MiniMapToggle"};
constexpr const char* paths[]{"no_ext","short.map","/maps/stock/OP_UEF_01/OP_UEF_01.scmap",
    "/maps/a.b/c.d.scmap",".scmap","/maps/alpha.seed.map",""};
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Mark(char kind,unsigned value) { std::printf("%c%u ",kind,value); }
struct Trial {
    U n;
    bool Pad() const { return n%5==3; }
    bool Mini() const { return n%7!=1; }
    bool MapReady() const { return !Pad() && Mini(); }
    bool Visible() const { return n%2; }
    bool Active() const { return n%3!=0; }
    bool Replay() const { return n%11==7; }
    bool Hidden() const { return n%8==6; }
    bool Added() const { return n%13>4; }
    bool Config() const { return n%4!=2; }
    bool HasMap() const { return n%8<5; }
    bool Maximized() const { return n%3==2; }
    bool InitiallySmall() const { return n%9>4; }
    int Profile() const { return int(n%39)-4; }
    const char* Path() const { return paths[(n/3)%7]; }
    bool Present(U i) const {
        if (i==Info || i==Backdrop || i==Map) return true;
        return (n+17*i)%11!=2;
    }
    int Edge(int index,bool resize) const {
        int origin=int(17*n%2501)-420+int(resize)*91;
        return origin+index*20+index%2*174;
    }
};
inline void Result(bool visible,bool requested,bool added,bool ortho,bool hidden,U flags,bool draw,
                   const int edges[],const std::string& image,const std::vector<std::string>& queued) {
    std::printf("[%u%u%u%u%u %x %u %d %d %d %d <%s>",U(visible),U(requested),U(added),U(ortho),
                U(hidden),flags,U(draw),edges[0],edges[1],edges[2],edges[3],image.c_str());
    for (const auto& name:queued) std::printf(" <%s>",name.c_str());
    std::puts("]");
}
template<class T> int Run(int argc,char** argv) {
    T state;
    int n=argc>1?std::atoi(argv[1]):1024;
    for (int i=0;i<n;++i) {
        Trial trial{U(i)};
        std::printf("%u ",trial.n);
        state.Begin(trial);
        state.Inspect();
        state.Resize();
        for (U j=0;j<3;++j) {
            Mark('K',state.Press(j,trial.n%5));
            Mark('K',state.Press(j,1));
        }
        state.Inspect();
        state.End();
    }
    return 0;
}
} // namespace hudtop
