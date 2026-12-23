#pragma once
#include "mainmenu_fixture.h"

namespace replaymenu {
using mainmenu::Check;
using mainmenu::U;
using mainmenu::Trial;
constexpr const char* controls[]{"label_title","label_b01","label_b02","label_b03","edit_name","lb_manager"};
constexpr const char* rows[]{"First","Long campaign replay name","Third"};
inline std::string Local(const char* group,const char* key) {
    return std::string(group)+"."+key;
}
inline void Action(const char* role,const std::string& value) {
    std::printf(" %s(%s)",role,value.c_str());
}
inline void State(bool initialized,bool visible,bool edit,int mode,const std::string& text,U first,U cursor) {
    std::printf(" %d%d%d.%d[%s]%u/%u",initialized,visible,edit,mode,text.c_str(),first,cursor);
}

template<class Probe> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        Trial t{i};
        std::printf("%u",i);
        Probe menu(t);
        if (i%3==2) menu.Initialize();
        menu.Open(i%4==1?2:int((i/5)%2));
        menu.Dump();
        if (!t.Controller()) {
            menu.Pick(int(i%6)-2);
            menu.Send(0,(i/6)%3);
            menu.Send(1,(i/8)%3);
            menu.Send(3,(i/4)%4);
            menu.Dump();
            menu.Send(0,1);
            menu.Send(1,1);
            menu.Send(2,(i/9)%3);
            menu.Dump();
        }
        menu.Request(i%7<3);
        menu.Dump();
        menu.Close();
        menu.Dump();
        menu.Shutdown();
        std::puts("");
    }
    return 0;
}
} // namespace replaymenu
