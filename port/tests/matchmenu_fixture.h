#pragma once
#include "mainmenu_fixture.h"

namespace matchmenu {
using mainmenu::U;
using mainmenu::Check;
constexpr const char* names[]{
    "label_title","g_options","g_matchinfo","g_searchgames","g_mode",
    "rg_mode","rb_mode_asn","rb_mode_sup","rb_mode_any",
    "g_faction","rg_faction","rb_faction_uef","rb_faction_cyb","rb_faction_ill","rb_faction_any",
    "g_maptype","rg_maptype","rb_maptype_any","rb_maptype_1v1","rb_maptype_2v2","rb_maptype_3ffa",
    "rb_maptype_4ffa","matchinfo_label","matchstatus_label","searchgames_tooltip_label",
    "g_players","team1_label","team2_label","g_name_1","g_name_2","g_name_3","g_name_4",
    "p1_selected","p2_selected","p3_selected","p4_selected","matchinfo_a","sel_mode",
    "sel_faction","sel_type","rb_mode_asn_label","prior"
};
constexpr U count=sizeof(names)/sizeof(*names),groups[]{5,10,16},size[]{3,4,5};
constexpr U title=0,status=23,help=24,firstName=28,firstMark=32,prior=count-1;
struct Trial {
    U n;
    bool Controller() const { return n%5!=0; }
    bool Lazy() const { return n&1; }
    bool Ranked() const { return n&2; }
    bool Active() const { return n&4; }
    bool Shown(U i) const { return ((n*67879+i*7789)>>10)&1; }
    int Initial(U i) const { return int((n/4+i)%7)-1; }
    U Index(U i) const { return i>=firstName && i<firstMark?i-firstName+1:i; }
    int Selected(U g) const { return int((n+5*g)%7)-1; }
    bool SelectedFlag(U i) const { return ((n*47933+i*70801)>>10)&1; }
    bool Prior() const { return n&8; }
    bool Forward(U turn) const { return ((n>>turn)&1)!=0; }
};
inline Trial trial;
inline std::string Localize(const char* table,const char* key) {
    Check(!std::strcmp(table,"search_options"));
    std::printf(" text(%s)",key);
    return trial.n%11?"Long translated label for "+std::string(key):"";
}
inline void Frame(bool listen) { std::printf(" frame%d",listen); }
inline bool Event(U id,int event) { std::printf(" e%u/%d",id,event);return true; }
inline void Texture(U id,unsigned slot) { std::printf(" t%u/%u",id,slot); }
inline void Row(int i,U name,U mark,const char* background) {
    Check(name==firstName+unsigned(i) && mark==firstMark+unsigned(i));
    std::printf(" %u/%u{%s}",name,mark,background);
}
inline void Summary(bool initialized,bool active,bool visible,bool pending,bool nav,bool left,
                    int option,int player,int focus,int old) {
    std::printf(" <%d%d%d%d%d%d %d/%d %d/%d>",initialized,active,visible,pending,nav,left,option,player,focus,old);
}
inline void Label(const std::string& value) { std::printf(" [%s]",value.c_str()); }
template<class T> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    for (trial.n=0;trial.n<n;++trial.n) {
        std::printf("%u",trial.n);
        T probe;
        if (!trial.Lazy()) probe.Initialize();
        probe.Start();
        probe.Report();
        if (trial.Controller()) {
            probe.Rows();
            for (int i=0;i<4;++i) {
                probe.Cycle(trial.Forward(i));
                probe.Player(firstName+(trial.n+i*3)%4);
                probe.Report();
            }
            probe.Hide();
            probe.Report();
            if (trial.n%7==2) probe.Start();
        }
        for (U i=0;i<2;++i) for (int event:{2,12,13,14,15,16,21,22})
            std::printf(" %d",int(probe.Input(i,event)));
        probe.Stop();
        probe.Report();
        probe.Shutdown();
        probe.Report();
        std::puts("");
    }
    return 0;
}
} // namespace matchmenu