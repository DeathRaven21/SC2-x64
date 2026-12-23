#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <map>

namespace strategicscene {
using U=std::uint32_t;
inline U trial=0;
inline std::string events;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) {
        std::fprintf(stderr,"strategicscene failure %u, line %d\n",trial,line);
        std::abort();
    }
}
inline U Bits(float f) { U result;std::memcpy(&result,&f,4);return result; }
inline bool Front(const char* name) {
    if (!std::strcmp(name,"strategic_view")) return true;
    Check(!std::strcmp(name,"strategic_bg"));
    return false;
}
inline bool Load(const char* alias,const char* path) {
    bool front=Front(alias);
    Check(!std::strcmp(path,front?"/ui/scenes/strategic_view/strategic_view.bdf":
                                  "/ui/scenes/strategic_bg/strategic_bg.bdf"));
    events+=front?'F':'B';
    return front;
}
inline void Close(const char* alias) { events+=Front(alias)?'f':'b'; }
inline constexpr const char* setup=R"(
function setup(i,mode)
  imports=0
  function import(path)
    imports=imports+1
    assert(path=='/lua/ui/game/strategicsettings.lua')
    if mode==0 then return {} end
    local value={sounds={}}
    if mode>=2 then value.sounds.rollover='research_sfx_'..i end
    if mode>=3 then value.sounds['long_channel_alias_'..i]='dispatch' end
    return {strategic_settings=value}
  end
end
)";
struct Trial {
    U i;
    unsigned Army() const { return i%3==2?~0u:i%3; }
    bool Animate() const { return i&1; }
    bool Active(bool front) const { return i&(front?2:4); }
    bool Visible(bool front) const { return i&(front?8:16); }
    bool Requested() const { return i&32; }
    float Bound() const { return 7.f*float(i%175); }
    std::string Init() const {
        return "setup("+std::to_string(i)+","+std::to_string((i>>6)&3)+")";
    }
};
struct Frame {
    bool world=true,hidden=false,blocked=false,clumping=true,camera=true;
    float delta=0;
    unsigned army=0;
};
inline void Settings(const std::map<std::string,std::string>& items) {
    for (auto& e:items) std::printf(" %s/%s",e.first.c_str(),e.second.c_str());
}
inline void State(bool active,bool requested,bool fading,bool front,bool back,bool shown,
                  U army,U mode,int current,float elapsed,bool callback) {
    std::printf(" %u.%u.%u.%d.%08x.%u",active+2*requested+4*fading+8*front+16*back+32*shown,
                army+1,mode,current,Bits(elapsed),callback);
}
template<class Driver> int Run(Driver& driver,int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (trial=0;trial<count;++trial) {
        Trial t{trial};
        events.clear();
        std::printf("%u",trial);
        driver.Begin(t);
        driver.Dump();
        driver.Fade(true);
        driver.Dump();
        driver.Fade(false);
        driver.Step(.25f);
        driver.Dump();
        driver.FrameUpdate({true,false,false,true,true,0,t.Army()});
        driver.Dump();
        driver.Enable(true);
        const U bits=(trial>>5)^(trial*1879);
        driver.FrameUpdate({true,bool(bits&1),bool(bits&2),bool(bits&4),bool(bits&8),
                            float(int((trial>>8)%3)-1),t.Army()});
        driver.Dump();
        driver.FrameUpdate({});
        driver.Dump();
        driver.FrameUpdate({true,false,false,true,true,1,1});
        driver.Dump();
        driver.FrameUpdate({true,false,false,true,true,-.25f,0});
        driver.Dump();
        driver.Step(2);
        driver.Dump();
        driver.FrameUpdate({true,false,false,true,true,0,~0u});
        driver.Dump();
        driver.FrameUpdate({true,false,false,false,true,0,0});
        driver.Dump();
        driver.FrameUpdate({});
        driver.Dump();
        driver.FrameUpdate({false});
        driver.Dump();
        driver.End();
        std::printf(" %s\n",events.c_str());
    }
    return 0;
}
} // namespace strategicscene
