#pragma once
#include "mainmenu_fixture.h"
#include <vector>

namespace exclusions {
using mainmenu::Check;
using mainmenu::U;
enum Item { Defaults,Group,Title,Faction,Color,Right,Tooltip,Prior,
            Selection,Key=Selection+9,Checkmark=Key+9,Value=Checkmark+9,
            ArrowL=Value+9,ArrowR=ArrowL+9,Box=ArrowR+9,Count=Box+17 };
enum ActionId { Press,Accept,Cancel,Analog,Button };
inline std::string Name(int i) {
    constexpr const char* staticNames[]{"g_defaults","g_selection_group","label_title",
        "faction02","color03","value02_right","label_tooltip","before"};
    if (i<Selection) return staticNames[i];
    if (i>=Box) return "exc_"+std::to_string(i-Box+1)+"_check";
    auto suffix="0"+std::to_string((i-Selection)%9+1);
    if (i>=ArrowL) return "sel"+suffix+(i>=ArrowR?"_arrow_r":"_arrow_l");
    constexpr const char* rows[]{"selection","key","check","value"};
    return rows[(i-Selection)/9]+suffix;
}
inline int Parent(int j) {
    if (j>=Selection && j<Key) return Group;
    if (j>=Key && j<Box) return Selection+(j-Key)%9;
    return -1;
}
inline std::string Rule(U i) {
    return std::string(i%3?"unit":"long_name_for_a_unit_")+std::to_string(i);
}
struct Case {
    U i=0;
    bool Controller() const { return i&1; }
    bool Host() const { return i%7!=3; }
    bool MP() const { return i&2; }
    bool Active() const { return i&4; }
    bool Shown() const { return i&8; }
    bool Has(int j) const { return j<Box || (i+U(j))%10!=0; }
    bool Visible(int j) const { return ((i*2654435769u)>>(j%32))&1; }
    bool Checked(int j) const { return ((i*747796405u)>>(j%32))&1; }
    int Index(int j) const { return j<Selection || j>=Key?0:(j-Selection+int(i%4==3))%9; }
    U Id() const { return i+592; }
    U Size() const { return (7*i+i/9)%18; }
    bool Include(U j,bool latest) const { return ((i+3*j+(latest?1:0))%5)<2; }
    std::string Script() const {
        std::string table="rules={}";
        for (U j=0;j<Size();++j) {
            auto title=j%8==6?"":j%4==1?"shared":"unit "+std::to_string(j);
            table+=" rules['"+Rule(j)+"']={name='"+title+"',ui_index="+std::to_string(Size()-j)+"}";
        }
        return table;
    }
};
inline Case trial{};
constexpr char setup[]=R"lua(
function import(path)
    assert(path=='/lua/ui/lobby/restrictedUnitsData.lua')
    return {restrictedUnits=rules}
end
function LOC(text) return '['..text..']' end
)lua";
struct Input {
    U type=1,axis=0,button=14;
    int x=0,y=0,sampleX=0,sampleY=0;
};
inline void Focus(int j) { std::printf(" focus%d",j); }
inline void Refresh(int j,bool checked) { std::printf(" r%d=%d",j,int(checked)); }
inline void Help(int row) { std::printf(" help%d",row); }
inline std::string Lookup(const char* group,const char* key) { return std::string(group)+"."+key; }
inline void Announce(const std::string& title,const std::string& line) {
    std::printf(" say(%s,%s)",title.c_str(),line.c_str());
}
inline void Submit(U index,const char* title,bool ready) {
    std::printf(" submit(%u,%s,%d)",index,title,int(ready));
}
inline void Options() { std::printf(" options"); }
inline void Flags(bool showing,bool active,bool initialized,int focus,int previous,int selected,
                  int offset,int count) {
    std::printf(" %d%d%d:%d/%d/%d/%d/%d",int(showing),int(active),int(initialized),focus,previous,selected,offset,count);
}
template<class Probe> void Dump(Probe& s) {
    s.Flags();
    for (int j=0;j<Count;++j) std::printf("%c",char('0'+s.Visible(j)+2*s.Checked(j)));
    std::printf("(%s)",s.Label(Title));
    for (int j=Key;j<Checkmark;++j) std::printf("(%s)",s.Label(j));
    s.Rules();
}
template<class Probe> int Run(int argc,char** argv) {
    int count=argc>1?std::atoi(argv[1]):1024;
    Probe s;
    for (int i=0;i<count;++i) {
        trial.i=U(i);
        s.Start();
        if (i%3==2) s.Activate(false);
        s.Activate(true);
        if (i%11==4) s.Activate(true);
        Dump(s);
        auto send=[&](int id,Input e={},std::string arg="ignored long argument") {
            std::printf(" %d",int(s.Dispatch(id,e,arg.c_str())));
        };
        send(Press,{},"missing_key");
        send(Press,{},Rule(i%4));
        send(Press,{},Rule(i%5));
        send(Button,{13,0,2});
        send(Button,{16,0,5});
        if (trial.Controller()) {
            send(Analog,{12,2,0,0,30000,0,-22000});
            send(Analog,{12,1,0,7849,-7849,0,20000});
            send(Analog,{12,1,0,-7850,7849,0,20000});
            int moves=i%5==1?14:i%7;
            for (int n=0;n<moves;++n) send(Analog,{12,1,0,29000,-7850,0,-22000});
            send(Analog,{12,1,0,32767,0,0,0});
            Dump(s);
            for (int n=0;n<moves/2;++n) send(Analog,{12,1,0,0,9500,0,20000});
            send(Analog,{12,1,0,-32768,0,0,0});
        }
        if (trial.Host() && i%3==0) s.Update(true);
        if (i%13==0) send(Cancel);
        else if (i%13==2) send(Button,{16,0,3});
        else if (i%3==1) send(Button,{16,0,2});
        else send(Accept);
        Dump(s);
        if (i%6==3) { s.Activate(true);send(Cancel);Dump(s); }
        s.Stop();
        std::puts("");
    }
    return 0;
}
} // namespace exclusions
