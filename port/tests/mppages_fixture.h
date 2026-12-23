#pragma once
#include "mainmenu_fixture.h"
#include "float_fixture.h"
#include <map>
#include <vector>

namespace mppages {
using mainmenu::Check;
using mainmenu::U;
constexpr const char* tabs[]{"rb_summary","rb_units","rb_resources","rb_research"};
constexpr const char* sections[]{"_","_un_","_re_","_ra_"};
constexpr const char* groups[]{"g_summary","g_units","g_resources","g_research"};
constexpr const char* keys[]{"Build_Orders","Counters stored on the heap","Units_Defeated","Wins"};
inline U colors;
inline unsigned Color(const char* key) { Check(!std::strcmp(key,"top_score_color"));return 0xffa05020+(++colors); }
inline std::string Localize(const char* table,const char* key) {
    Check(!std::strcmp(table,"Summary_Menu"));
    std::printf(" L%s",key);
    return std::string("summary ")+key;
}
struct Trial {
    U i;
    bool overview=false;
    bool Ended() const { return i%3==1; }
    bool Scored(U j) const { return (i+j)%6!=0; }
    float Points(U j) const { return .375f*float(int((i*23+j*17)%89)-22); }
    int Page() const { return int(i%3)+1; }
    int Tab() const { return int((i>>3)%4); }
    bool Pad() const { return i%2; }
    U Count() const { return i/2%(Pad()?5:9); }
    U Current() const { return (i>>4)&3; }
    U Stat() const { return (i>>5)&3; }
    bool Session() const { return (i&4)!=0; }
    bool HasSlot(U j) const { return (i+j)%5!=0; }
    bool Won(U j) const { return (overview && !j) || (((i+691u)>>j)&1); }
    U Slot(U j) const { return j*27+i+43; }
    U Faction(U j) const { auto v=(i+j)%5;return v==4?255:v; }
    int Team(U j) const { return int((i+j)%5)-1; }
    std::string Name(U j) const { return "User "+std::string((i+j)%17,char('A'+j)); }
    std::string Flag(U j) const { return "/flags/longname_"+std::to_string(j); }
    std::string Icon(U j) const { return "/icon_"+std::to_string(j); }
    bool HasStat(U j,U k) const { return Pad() || (i+j+k)%7!=0; }
    float Value(U j,U k,U page) const {
        return float(int((j*17+i*51+k*7+page*3)%27)-11)*.25f;
    }
    bool Shown(unsigned j) const { return ((j+(i>>2))&1)!=0; }
    std::vector<std::string> Names() const {
        std::vector<std::string> result{"label_stat_title"};
        for (auto* key:groups) result.emplace_back(key);
        if (overview) for (auto* key:{"label_l_score","label_r_score","victory","defeat"})
            result.emplace_back(key);
        for (auto* key:tabs) result.emplace_back(key);
        std::string section=Pad() || overview?"_":sections[Page()];
        for (int j=1;j<=4;++j) {
            auto num=std::to_string(j);
            result.push_back("label"+section+num);
            result.push_back("p"+num+"_selected");
            result.push_back("p"+num+"_score");
            result.push_back("p"+num+"_stat1");
        }
        for (int j=1;j<=(Pad()?4:overview?14:8);++j) {
            auto num=std::to_string(j);
            result.push_back("g"+section+"player"+num);
            if (overview) {
                if (j>4) result.push_back("p"+num+"_score");
                result.push_back("p"+num+"_score_val");
            }
            for (auto* key:{"name","team","teamcolor","faction","mic","micmuted","mic_muted",
                           "medal","avatar","1","2","3","4"})
                result.push_back("p"+num+section+key);
        }
        return result;
    }
};
inline constexpr U defaultColor=0xff68acbd;
inline void Emit(U id,bool changed,U color,const std::string& text,const std::string& texture) {
    if (changed || color!=defaultColor || !text.empty() || !texture.empty())
        std::printf(" %u:%d/%08x/%s/%s",id,changed,color,text.c_str(),texture.c_str());
}
template<class Platform>
int Run(int argc,char** argv) {
    U trials=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<trials;++i) {
        colors=0;
        Trial t{i/2,i%2!=0};
        std::printf("%u",i);
        Platform p(t);
        p.Show();
        p.Dump();
        if (t.Pad() && !t.overview) {
            std::printf(" >");
            p.Scroll();
            p.Dump();
        }
        std::puts("");
    }
    return 0;
}
} // namespace mppages
