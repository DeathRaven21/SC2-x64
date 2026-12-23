#pragma once
#include "mainmenu_fixture.h"

namespace saveloadmenu {
using mainmenu::Check;
using mainmenu::U;
using mainmenu::Trial;
enum Widget { Title,Primary,Delete,Back,Edit,List,Tooltip,Erase,First,Group,Context,Old,Count };
constexpr const char* controls[]{"label_title","label_b01","label_b02","label_b03","edit_name","lb_manager",
                                "label_tooltip","x_delete","selection01","g_selection_group","label_y_context","old"};
inline std::string Local(const char* group,const char* key) { return std::string(group)+"."+key; }
inline void Action(const char* key,const std::string& value) { std::printf(" %s(%s)",key,value.c_str()); }
inline void Focus(int id) { std::printf(" focus(%d)",id); }
inline void State(bool ready,bool active,bool visible,bool navigation,int mode,bool campaign,int first,
                  int total,int selection,U flags) {
    std::printf(" %d%d%d%d:%d.%d/%d/%d/%d/%x",ready,active,visible,navigation,mode,campaign,first,total,
                selection,flags);
}
inline void Populate() { std::printf(" populate"); }
inline void Raised() { std::printf(" raise"); }

template<class Probe> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        Trial t{i};
        std::printf("%u",i);
        Probe menu(t);
        menu.Show(true); // ignored until initialized
        menu.Initialize();
        menu.SetFirst(int(i%12)-3);
        menu.Dump();
        if (t.i&16) menu.Reset();
        menu.Show(false);
        menu.Open(i%3!=0,t.i&32);
        if (i%7==0) menu.Show(true);
        menu.Dump();
        if (i%5==0) menu.ResetList();
        menu.Show(false);
        if (i%3==0) menu.Show(false);
        menu.Dump();
        menu.Open(i%3==0,!(t.i&32));
        menu.Show(false);
        menu.Shutdown();
        menu.Show(true);
        std::puts("");
    }
    return 0;
}
} // namespace saveloadmenu
