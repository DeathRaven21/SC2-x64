#pragma once
#include "mainmenu_fixture.h"

namespace mainmulti {
using mainmenu::Check;
using mainmenu::Service;
using mainmenu::U;
enum Item { Group,Avatar,Label,Count };
constexpr const char* names[]{"g_steam_username","avatar","label_gamertag"};
constexpr U ids[]{5,6,7,8,9,11,12,13,20};
struct Trial {
    U i;
    bool Controller() const { return i&1; }
    bool Ready() const { return i&2; }
    bool Allow() const { return i&4; }
    bool DLC() const { return i&8; }
    bool Select() const { return i&16; }
    bool HasGroup() const { return i%13!=4; }
    bool HaveAvatar() const { return i&32; }
    bool HasIdentity() const { return i&64; }
    bool Dialog() const { return i&128; }
    bool Cancel() const { return i&256; }
    bool Success() const { return i/3%2; }
    bool Missing() const { return i%11==8; }
    bool Current() const { return i/7%2; }
    bool Valid() const { return i/19%2; }
    bool Hosting() const { return i/17%2; }
    bool Captured() const { return i/13%2; }
    bool HasController() const { return i%5!=0; }
    U Error() const {
        constexpr U errors[]{0,0x200,0x2000,0x4000,0x4200,~0u};
        return errors[(i/13)%6];
    }
    int Status() const { return int(i/23%8)-2; }
    U Ticks() const { return i*0xb10ab585u; }
    const char* Name() const { return i%3?"name":"Synthetic display name exceeds 16 bytes"; }
    const char* Map() const { return i%3?"arena_1":"arena_2"; }
    const char* Argument() const { return i%2?"":"a longer generated argument"; }
};
inline Trial trial{};
inline void Browse(int mode,bool show) { std::printf(" browse%d.%d",mode,int(show)); }
inline void Skirmish(int mode,bool extra) { std::printf(" skirmish%d.%d",mode,int(extra)); }
inline void Mode(int mode) { std::printf(" mode%d",mode); }
inline void Overlay(const char* panel) { std::printf(" overlay(%s)",panel); }
inline void Exit(int reason,bool now) { std::printf(" exit%d.%d",reason,int(now)); }
inline std::string Lookup(const char* table,const char* key) {
    auto label=std::string(table?table:"global")+"."+key;
    std::printf(" loc(%s)",label.c_str());
    return label;
}
inline void Prompt(const char* msg,const char* label,bool cb) {
    std::printf(" prompt(%s,%s,%d)",msg,label,int(cb));
}
inline void Game(const char* id,const char* path,const char* name,U ticks) {
    std::printf(" game(%s,%s,%s,%u)",id,path,name,ticks);
}
inline void Dump(bool active,bool dialog,bool refreshMap,bool refreshSlots,int session,bool group,const char* user) {
    std::printf(" |%d%d%d%d%d%d[%s]",int(active),int(dialog),int(refreshMap),int(refreshSlots),session,
                int(group),user);
}
template<class Probe> int Run(int argc,char** argv) {
    int count=argc>1?std::atoi(argv[1]):2048;
    Probe p;
    for (int i=0;i<count;++i) {
        trial.i=U(i);
        p.Start();
        p.Refresh();
        p.State();
        for (U id:ids) {
            p.Reopen();
            Check(p.Dispatch(id));
            if (trial.Cancel()) p.CancelDialog();
        }
        p.Reopen();
        p.JoinStarted();
        if (!trial.Cancel()) p.CancelDialog();
        p.JoinResult();
        if (i%4==0) p.QuickResult();
        p.State();
        p.Update();
        p.State();
        p.Reopen();
        p.QuickResult();
        p.Update();
        p.Update();
        p.State();
        p.Stop();
        std::puts("");
    }
    return 0;
}
} // namespace mainmulti
