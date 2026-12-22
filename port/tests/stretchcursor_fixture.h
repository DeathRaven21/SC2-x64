#pragma once
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace stretchcursor {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) {
        std::fprintf(stderr,"stretchcursor failure at line %d\n",line);
        std::abort();
    }
}
inline U Bits(float f) {
    U result;
    std::memcpy(&result,&f,4);
    return result;
}
inline constexpr const char* names[]{"stretch_cursor","button_a","button_x","button_y","button_y_float",
    "icon_mode","reticle_noselection","reticle_selection","reticle_attack","overlay_button_a",
    "overlay_button_x","overlay_button_y","overlay_modal","stretch_connector",
    "pointer_default","pointer_ally","pointer_enemy","pointer_neutral"};
inline constexpr unsigned count=unsigned(std::size(names));
inline constexpr unsigned offsets[]{8,16,20,24,28,48,52,56,60,64,68,72,76,208,32,36,40,44};
inline std::string events;
inline void Load(const char* alias,const char* file) {
    Check(!std::strcmp(alias,"cursor") && !std::strcmp(file,"cursor"));
    events+='L';
}
inline void Remove(const char* alias) {
    Check(!std::strcmp(alias,"cursor"));
    events+='R';
}
inline constexpr const char* prepare=R"(
function setup(i,pad,empty)
  step=pad and 0 or 2
  local function mod(a,b) return a-math.floor(a/b)*b end
  local q=mod(i,17)
  local palette={'ff00ff00','ff0000','Red','00f3c5ae','invalid','f9e6ce'}
  function import(path)
    step=step+1
    if step==1 then
      assert(path=='/lua/ui/game/reticlesettings.lua')
      return {reticle_settings={float_y_offset=(q-9)*0.25,
              disable_alpha=0.5+q/8,up_alpha=0.75,down_alpha=q}}
    elseif step==2 then
      assert(path=='/lua/ui/game/Commands/orderstable.lua')
      return {UIOrdersTable={stamp=i}}
    end
    assert(step==3 and path=='/lua/ui/paintsettings.lua')
    if empty then return {} end
    return {paint_settings={select_color=palette[1+mod(i,6)],
         attack_color=palette[1+mod(q+4,6)],
         paint_select_min_radius=(q-1)*0.5,paint_select_max_radius=q+20,
         paint_select_min_zoom=10,paint_select_max_zoom=400+q,
         paint_select_delay=112.75+q}}
  end
end
)";
struct Trial {
    U i;
    bool Pad() const { return i&1; }
    bool Visible() const { return i&2; }
    bool Active() const { return i&4; }
    bool Hidden() const { return i&8; }
    bool Show() const { return i&16; }
    std::string Init() const {
        return "setup("+std::to_string(i)+","+(Pad()?"true":"false")+","+(i%7?"false)":"true)");
    }
};
inline void PrintSettings(U select,U attack,const std::array<U,9>& floats) {
    std::printf("%08x %08x",select,attack);
    for (auto f:floats) std::printf(" %08x",f);
}
inline void State(bool enabled,bool visible,bool shown) {
    std::printf(" %d%d%d",enabled,visible,shown);
}
template<class T> int Run(int argc,char** argv) {
    unsigned n=argc>1?unsigned(std::atoi(argv[1])):4096;
    T test;
    for (unsigned i=0;i<n;++i) {
        events.clear();
        test.CheckTrial(Trial{i});
        std::printf(" %s\n",events.c_str());
    }
    return 0;
}
} // namespace stretchcursor
