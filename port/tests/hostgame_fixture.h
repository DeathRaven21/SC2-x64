#pragma once
#include "mainmenu_fixture.h"

namespace hostgame {
using mainmenu::U;
using mainmenu::Check;
using mainmenu::Service;
enum Item { Group,Submit,Back,Title,Key,Description,Lock,LockMark,PrivateGroup,Private,PrivateMark,Count };
constexpr const char* names[]{"g_btm_buttons","b_host","b_cancel","host_1_edit","host_2_edit","host_3_edit",
                              "host_2_checkbox","host_2_check","g_host_4","host_4_checkbox","host_4_check"};
enum Action { Request,Cancel,Edit,Toggle,Focus,Char };
struct Trial {
    U i;
    bool Controller() const { return i%47==3; }
    bool Active() const { return i&2; }
    bool Visible() const { return i&4; }
    bool Ready() const { return i&8; }
    bool DLC() const { return i&16; }
    bool Open() const { return i%5!=3; }
    bool Marked() const { return i/5&1; }
    bool Enabled() const { return i%8!=4; }
    bool Precheck() const { return i%5!=2; }
    bool ToggleTwice() const { return i%11==2; }
    U Result() const { return i/17%5; }
    U KeyCode() const {
        constexpr U keys[]{8,127,65,240};
        return keys[(i/9)%4];
    }
    U Select() const { return i%6==2?2:1; }
    U Modifiers() const { return i/57%4; }
    Item Target() const { return i%3==1?Private:Description; }
    const char* User() const { return i%3?"name":"A long synthetic display name"; }
    const char* Name() const {
        constexpr const char* values[]{""," ","\t\t ","!", "some name", "non-ASCII \xc3\xbc", " a title exceeding 15 bytes  "};
        return values[i%7];
    }
    const char* Value() const {
        constexpr const char* values[]{"","k","zz","opaque fixture value","\xc3\xbc"};
        return values[i/11%5];
    }
    const char* About() const { return i&32?"Fixture map and players description":""; }
    const char* Arg() const { return i&128?"a test argument longer than the small buffer":""; }
};
inline Trial trial{};
inline std::string Lookup(const char* table,const char* key) {
    auto r=std::string(table?table:"global")+"."+key;
    std::printf(" get(%s)",r.c_str());
    return r;
}
inline void Prompt(const char* text,const char* button,bool callback) {
    std::printf(" dialog(%s,%s,%d)",text,button,int(callback));
}
inline void Keyboard(const char* op,const char* name) { std::printf(" %s(%s)",op,name); }
inline void CheckEvent(const char* name,bool checked,int event) {
    Check(event==(checked?21:23));
    std::printf(" %s#%d",name,event);
}
inline void Args(const char* label,const char* title,const char* value,const char* text,unsigned mask) {
    std::printf(" %s(%s,%s,%s,%u)",label,title,value,text,mask);
}
inline void Status(bool ready,bool show,bool pending,bool visible,unsigned mask,int result) {
    std::printf(" |%d%d%d%d/%u/%d",int(ready),int(show),int(pending),int(visible),mask,result);
}
template<class Probe> int Run(int argc,char** argv) {
    const int count=argc>1?std::atoi(argv[1]):2048;
    Probe p;
    for (int i=0;i<count;++i) {
        trial.i=i;
        p.Start();
        p.Activate(true);
        p.Activate(true);
        p.Update();
        p.Dump();
        if (!trial.Controller()) {
            p.EditValues();
            auto run=[&](Action action,Item source,U key) {
                std::printf(" >%d",int(p.Dispatch(action,source,key)));
            };
            run(Focus,trial.Target(),0);
            run(Char,Title,9);
            run(Edit,Key,trial.KeyCode());
            run(Toggle,Private,trial.Select());
            if (trial.ToggleTwice()) run(Toggle,Private,1);
            if (trial.Precheck()) p.Update();
            p.Dump();
            switch (i%4) {
            case 0:run(Char,Title,13);break;
            case 1:run(Request,Submit,trial.Select());break;
            case 2:run(Cancel,Back,trial.Select());break;
            case 3:run(Char,Key,27);p.Request();break;
            }
            p.Dump();
            p.Update();
            p.Dump();
            p.Update();
            p.Activate(false);
            run(Char,Description,9);
            p.Activate(true);
            p.Activate(false);
        }
        p.Stop();
        std::puts("");
    }
    return 0;
}
} // namespace hostgame
