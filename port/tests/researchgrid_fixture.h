#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>

namespace researchgrid {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
constexpr const char* script=R"lua(
function import(path)
    assert(path=="/lua/ui/game/research/research_grid.lua")
    return _G
end
function populate(i)
    function layout(n)
        return {element_width=n,element_height=n+5,grid_unit_width=n+10,
                grid_unit_height=n+15,icon_width=n+20,icon_height=n+25}
    end
    local long="long_research_table_entry_"
    local glyph=i%2==0 and long or "a"
    local colors={"FF123456","8042DF64","FF0044FF","01020304","00000000"}
    local function color(k) return colors[1+(i+k)%5] end
    ResearchDefinitions={tag="definition"..i}
    research_grid={
        pc_researchtree=layout(10+i%40),x360_researchtree=layout(100+i%51),
        level_label_x_offset=i%35-17,level_label_y_offset=i%91-13,
        grid_line_height=i%25,level_label_font=glyph.."font"..i,
        grid_line_texture_active=glyph.."active"..i,grid_line_texture_inactive=glyph.."inactive"..i,
        initial_research={tag=glyph.."initial"..i},
        state_colors={researched=color(0),unresearched=color(1),unavailable=color(2),
                      locked=color(3),disabled=color(4)},
        button_images={pc={over="pc"..i},x360={over="360"..i}},
        sounds={buy=glyph.."buy"..i}
    }
    if i%3==0 then research_grid.sounds.failure=long..i end
    if i%5==1 then research_grid.sounds={} end
    if i%7==6 then research_grid.sounds[long]="done" end
end
)lua";
inline void Emit(int value) { std::printf("%d ",value); }
inline void Emit(const std::string& text) { std::printf("[%s] ",text.c_str()); }
inline void Sounds(const std::map<std::string,std::string>& sounds) {
    Emit(int(sounds.size()));
    for (auto& pair:sounds) { Emit(pair.first);Emit(pair.second); }
}
template<class T> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        T host;
        Emit(int(i));
        host.Load(i,i&1);
        host.Load(i+1,!(i&1));
        host.Release();
        std::puts("");
    }
    return 0;
}
} // namespace researchgrid
