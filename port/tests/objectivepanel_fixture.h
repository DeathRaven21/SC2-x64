#pragma once
#include "mainmenu_fixture.h"
#include <array>

namespace objectivepanel {
using mainmenu::U;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"objective panel %d\n",line);std::abort(); }
}
enum Item {
    Popup,Labels,Arrow,Close,Button,Image=Button+4,Title=Image+4,Research=Title+4,Text,
    Row,CheckMark=Row+3,Icon=CheckMark+3,Name=Icon+3,TitleText=Name+3,Progress,Description,
    Target,Zoom=Target+4,Status,Count
};
inline constexpr const char* names[]{
    "g_objective_popup","g_labels","b_minmax_arrow","btn_close",
    "b_obj_icon_1","b_obj_icon_2","b_obj_icon_3","b_obj_icon_4",
    "obj_icon1","obj_icon2","obj_icon3","obj_icon4",
    "label_obj_text1","label_obj_text2","label_obj_text3","label_obj_text4",
    "g_obj_researches","g_obj_text","obj_res_01","obj_res_02","obj_res_03",
    "obj_res_01_check","obj_res_02_check","obj_res_03_check",
    "obj_res_01_icon","obj_res_02_icon","obj_res_03_icon",
    "obj_res_01_title","obj_res_02_title","obj_res_03_title",
    "label_objective_name","label_objective_status","label_obj_text",
    "obj_1_at","obj_2_at","obj_3_at","obj_4_at","btn_zoomto","label_objcomplete"
};
static_assert(sizeof names/sizeof *names==Count);
inline constexpr const char* tips[]{"ttip_large","ttip_large_label","g_x_button","ttip_simple",
                                    "ttip_bg","ttip_build_simple"};
inline void Tooltip(U mask,U flags,U primary,U secondary,const U* layout) {
    std::printf(" tooltip %x/%u/%u/%u",mask,flags,primary,secondary);
    for (int i=0;i<7;++i) std::printf(".%x",layout[i]);
}
constexpr const char setup[]=R"lua(
function LOC(t) return '['..t..']' end
function import(path)
    assert(path=='/lua/ui/game/research/research_layout.lua')
    return {research_layout={example=5}}
end
)lua";
inline std::string Key(int k) { return "task_"+std::to_string(k); }
inline std::string Add(int k,U i) {
    auto key=Key(k);
    auto title=(i+k)%5?"title "+std::to_string(k):"";
    auto image=(i+k)%3?"'/"+key+".dds'":"''";
    auto complete=(i+k)%6?"'incomplete'":"'complete'";
    return "SetObjectives({"+key+"={type='Primary',title='"+title+
           "',description='detail',actionImage="+image+",progress='1',complete="+complete+"}})";
}
inline std::string Change(int k,const char* field,const char* value) {
    return "SetObjectivesUpdate({{tag='"+Key(k)+"',updateField='"+field+"',updateData='"+value+"'}})";
}
inline std::string Localize(const char* table,const char* key) {
    std::printf(" %s.%s",table,key);
    return std::string(key)+" caption";
}
inline void Label(int k,const std::string& value) { std::printf(" L%d=%s",k,value.c_str()); }
inline void Texture(int k,const char* value) { std::printf(" T%d=%s",k,value); }
inline void Slot(bool visible,U color,int index) {
    std::printf(" %u.%08x.%d",U(visible),color,index);
}
inline void Time(float seconds) {
    U bits;
    std::memcpy(&bits,&seconds,sizeof bits);
    std::printf(".%x",bits);
}
inline void Controls(const std::array<U,2>& mask,bool expanded) {
    std::printf(" %08x%02x/%u",mask[0],mask[1],expanded);
}
inline float Duration(U i) { return i%4?2.f:.25f; }
inline float Delay(U i) { return i%3?.5f:0.f; }
inline float Blink(U i) { return i%5?1.5f:0.f; }
inline void State(bool visible,bool active,bool status,U count,U queue,bool added,int selected,
                  float remaining,float gap,float flash) {
    std::printf(" %u%u%u/%u/%u/%u/%d",visible,active,status,count,queue,added,selected);
    Time(remaining);Time(gap);Time(flash);
}
template<class Probe> int Run(int argc,char** argv) {
    U trials=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<trials;++i) {
        std::printf("%u",i);
        Probe p(i);
        if (i&1) p.Run(Add(0,i));
        p.Initialize();
        p.Dump();
        for (int k=i&1;k<int(i%8+1);++k) p.Run(Add(k,i));
        p.Dump();
        constexpr float dt[]{0,.125f,.5f,1,1.5f,2,2.25f,.01f};
        for (U j=0;j<12;++j) {
            if (j==3) p.Run(Change(0,"complete","complete"));
            if (j==6) p.Run(Change(int(i%8),"title","new title"));
            if (j==8) p.Run(Change(int(i%8),"complete","failed"));
            p.Tick(dt[(i+j*3)%8],(i+j)%7==1,(3*i+j)%9==2);
            p.Dump();
        }
        p.Toggle();
        p.Dump();
        p.Toggle();
        p.Dump();
        p.Hide();
        p.Dump();
        p.Stop();
        std::puts("");
    }
    return 0;
}
} // namespace objectivepanel